#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <yaml.h>
#include "weave/recipe/parser.h"

#define PARSER_STATE_START 0
#define PARSER_STATE_KEY 1
#define PARSER_STATE_VALUE 2

#define MAP_STATE_ROOT 0
#define MAP_STATE_SOURCE 1
#define MAP_STATE_DEPS 2
#define MAP_STATE_BUILD 3

#define SEQ_STATE_NONE 0
#define SEQ_STATE_DEPS_BUILD 1
#define SEQ_STATE_DEPS_RUNTIME 2
#define SEQ_STATE_BUILD_STEPS 3

typedef struct {
    Recipe *recipe;
    int state;
    char *current_key;
    int map_level;
    int map_states[8];
    int seq_states[8];
} ParserContext;

static void init_recipe(Recipe *recipe) {
    memset(recipe, 0, sizeof(Recipe));
}

static void handle_scalar(ParserContext *ctx, yaml_event_t *event) {
    if (ctx->state == PARSER_STATE_START) return;

    char *value = (char *)event->data.scalar.value;
    int current_map_state = ctx->map_states[ctx->map_level -1];
    int current_seq_state = ctx->seq_states[ctx->map_level -1];

    if (ctx->state == PARSER_STATE_KEY) {
        free(ctx->current_key);
        ctx->current_key = strdup(value);
        ctx->state = PARSER_STATE_VALUE;
    } else if (ctx->state == PARSER_STATE_VALUE) {
        if (current_map_state == MAP_STATE_ROOT) {
            if (strcmp(ctx->current_key, "name") == 0) ctx->recipe->info.name = strdup(value);
            else if (strcmp(ctx->current_key, "version") == 0) ctx->recipe->info.version = strdup(value);
            else if (strcmp(ctx->current_key, "description") == 0) ctx->recipe->info.description = strdup(value);
        } else if (current_map_state == MAP_STATE_SOURCE) {
            if (strcmp(ctx->current_key, "url") == 0) ctx->recipe->source.url = strdup(value);
            else if (strcmp(ctx->current_key, "sha256") == 0) ctx->recipe->source.sha256 = strdup(value);
            else if (strcmp(ctx->current_key, "format") == 0) ctx->recipe->source.format = strdup(value);
        } else if (current_map_state == MAP_STATE_BUILD) {
            if (strcmp(ctx->current_key, "out_of_source") == 0) {
                if (strcmp(value, "true") == 0) ctx->recipe->build.out_of_source = true;
            }
        }
        ctx->state = PARSER_STATE_KEY;
    }

    if (current_seq_state != SEQ_STATE_NONE) {
        char ***list = NULL;
        int *count = NULL;

        if (current_seq_state == SEQ_STATE_DEPS_BUILD) {
            list = &ctx->recipe->dependencies.build;
            count = &ctx->recipe->dependencies.build_count;
        } else if (current_seq_state == SEQ_STATE_DEPS_RUNTIME) {
            list = &ctx->recipe->dependencies.runtime;
            count = &ctx->recipe->dependencies.runtime_count;
        }
        
        if (list && count) {
            (*count)++;
            *list = realloc(*list, (*count) * sizeof(char *));
            (*list)[(*count) - 1] = strdup(value);
        }
    }
    
    if (current_seq_state == SEQ_STATE_BUILD_STEPS) {
        ctx->recipe->build.step_count++;
        ctx->recipe->build.steps = realloc(ctx->recipe->build.steps, ctx->recipe->build.step_count * sizeof(BuildStep));
        ctx->recipe->build.steps[ctx->recipe->build.step_count - 1].command = strdup(value);
    }
}

static void start_mapping(ParserContext *ctx) {
    ctx->map_level++;
    ctx->state = PARSER_STATE_KEY;
    ctx->seq_states[ctx->map_level -1] = SEQ_STATE_NONE;
    int prev_map_state = (ctx->map_level > 1) ? ctx->map_states[ctx->map_level - 2] : MAP_STATE_ROOT;

    if (prev_map_state == MAP_STATE_ROOT && ctx->current_key) {
        if (strcmp(ctx->current_key, "source") == 0) ctx->map_states[ctx->map_level-1] = MAP_STATE_SOURCE;
        else if (strcmp(ctx->current_key, "dependencies") == 0) ctx->map_states[ctx->map_level-1] = MAP_STATE_DEPS;
        else if (strcmp(ctx->current_key, "build") == 0) ctx->map_states[ctx->map_level-1] = MAP_STATE_BUILD;
    } else {
        ctx->map_states[ctx->map_level-1] = MAP_STATE_ROOT;
    }
}

static void end_mapping(ParserContext *ctx) {
    if (ctx->map_level > 0) {
        ctx->map_level--;
    }
    ctx->state = PARSER_STATE_KEY;
}

static void start_sequence(ParserContext *ctx) {
    if (ctx->map_level == 0) return;
    int current_map_state = ctx->map_states[ctx->map_level - 1];

    if (current_map_state == MAP_STATE_DEPS) {
        if (strcmp(ctx->current_key, "build") == 0) ctx->seq_states[ctx->map_level-1] = SEQ_STATE_DEPS_BUILD;
        else if (strcmp(ctx->current_key, "runtime") == 0) ctx->seq_states[ctx->map_level-1] = SEQ_STATE_DEPS_RUNTIME;
    } else if (current_map_state == MAP_STATE_BUILD) {
        if (strcmp(ctx->current_key, "steps") == 0) ctx->seq_states[ctx->map_level-1] = SEQ_STATE_BUILD_STEPS;
    }
}

static void end_sequence(ParserContext *ctx) {
    if (ctx->map_level > 0) {
        ctx->seq_states[ctx->map_level - 1] = SEQ_STATE_NONE;
    }
}

Recipe* recipe_parse_file(const char *filepath) {
    FILE *fh = fopen(filepath, "r");
    if (!fh) return NULL;

    yaml_parser_t parser;
    yaml_event_t event;
    yaml_parser_initialize(&parser);
    yaml_parser_set_input_file(&parser, fh);

    ParserContext ctx = {0};
    ctx.recipe = malloc(sizeof(Recipe));
    if (!ctx.recipe) {
        fclose(fh);
        yaml_parser_delete(&parser);
        return NULL;
    }
    init_recipe(ctx.recipe);
    ctx.map_states[0] = MAP_STATE_ROOT;
    
    int done = 0;
    while (!done) {
        if (!yaml_parser_parse(&parser, &event)) {
            free_recipe(ctx.recipe);
            ctx.recipe = NULL;
            break;
        }

        switch (event.type) {
            case YAML_STREAM_START_EVENT: ctx.state = PARSER_STATE_START; break;
            case YAML_STREAM_END_EVENT: done = 1; break;
            case YAML_MAPPING_START_EVENT: start_mapping(&ctx); break;
            case YAML_MAPPING_END_EVENT: end_mapping(&ctx); break;
            case YAML_SEQUENCE_START_EVENT: start_sequence(&ctx); break;
            case YAML_SEQUENCE_END_EVENT: end_sequence(&ctx); break;
            case YAML_SCALAR_EVENT: handle_scalar(&ctx, &event); break;
            default: break;
        }

        yaml_event_delete(&event);
    }
    
    free(ctx.current_key);
    yaml_parser_delete(&parser);
    fclose(fh);
    return ctx.recipe;
}

void free_recipe(Recipe *recipe) {
    if (!recipe) return;
    free(recipe->info.name);
    free(recipe->info.version);
    free(recipe->info.description);
    free(recipe->source.url);
    free(recipe->source.sha256);
    free(recipe->source.format);

    for (int i = 0; i < recipe->dependencies.build_count; i++) free(recipe->dependencies.build[i]);
    free(recipe->dependencies.build);
    for (int i = 0; i < recipe->dependencies.runtime_count; i++) free(recipe->dependencies.runtime[i]);
    free(recipe->dependencies.runtime);

    for (int i = 0; i < recipe->build.step_count; i++) free(recipe->build.steps[i].command);
    
    // --- THIS IS THE CORRECTED LINE ---
    free(recipe->build.steps);
    // ------------------------------------

    free(recipe);
}

void free_package(Package *package) {
    if (!package) return;
    free(package->name);
    free(package->version);
    for (int i = 0; i < package->file_count; i++) free(package->files[i]);
    free(package->files);
    free(package);
}
