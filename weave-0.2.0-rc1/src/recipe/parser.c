#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <yaml.h>
#include "weave/recipe/parser.h"
#include "weave/models.h"

typedef enum {
    S_START, S_KEY, S_VALUE
} ParserState;

typedef enum {
    M_ROOT, M_SOURCE, M_DEPS, M_BUILD, M_INSTALL
} MapState;

typedef enum {
    Q_NONE, Q_DEPS_BUILD, Q_DEPS_RUNTIME, Q_BUILD_STEPS, Q_INSTALL_STEPS
} SequenceState;

typedef struct {
    Recipe *recipe;
    ParserState state;
    char *current_key;
    int map_level;
    MapState map_states[8];
    SequenceState seq_states[8];
} ParserContext;

static void handle_scalar(ParserContext *ctx, yaml_event_t *event) {
    if (ctx->state == S_START) return;

    char *value = (char *)event->data.scalar.value;
    MapState current_map = ctx->map_states[ctx->map_level > 0 ? ctx->map_level - 1 : 0];
    SequenceState current_seq = ctx->seq_states[ctx->map_level > 0 ? ctx->map_level - 1 : 0];
    
    if (ctx->state == S_KEY) {
        free(ctx->current_key);
        ctx->current_key = strdup(value);
        ctx->state = S_VALUE;
    } else if (ctx->state == S_VALUE) {
        if (!ctx->current_key) return;
        if (current_map == M_ROOT) {
            if (strcmp(ctx->current_key, "name") == 0) ctx->recipe->info.name = strdup(value);
            else if (strcmp(ctx->current_key, "version") == 0) ctx->recipe->info.version = strdup(value);
            else if (strcmp(ctx->current_key, "description") == 0) ctx->recipe->info.description = strdup(value);
        } else if (current_map == M_SOURCE) {
            if (strcmp(ctx->current_key, "url") == 0) ctx->recipe->source.url = strdup(value);
            else if (strcmp(ctx->current_key, "sha256") == 0) ctx->recipe->source.sha256 = strdup(value);
            else if (strcmp(ctx->current_key, "format") == 0) ctx->recipe->source.format = strdup(value);
        } else if (current_map == M_BUILD) {
            if (strcmp(ctx->current_key, "out_of_source") == 0)
                ctx->recipe->build.out_of_source = (strcmp(value, "true") == 0);
        }
        ctx->state = S_KEY;
    }

    if (current_seq == Q_DEPS_BUILD || current_seq == Q_DEPS_RUNTIME) {
        char ***list = (current_seq == Q_DEPS_BUILD) ? &ctx->recipe->dependencies.build : &ctx->recipe->dependencies.runtime;
        int *count = (current_seq == Q_DEPS_BUILD) ? &ctx->recipe->dependencies.build_count : &ctx->recipe->dependencies.runtime_count;
        *list = realloc(*list, (*count + 1) * sizeof(char *));
        (*list)[*count] = strdup(value);
        (*count)++;
    } else if (current_seq == Q_BUILD_STEPS || current_seq == Q_INSTALL_STEPS) {
        BuildInfo *build_info = (current_seq == Q_BUILD_STEPS) ? &ctx->recipe->build : NULL;
        InstallInfo *install_info = (current_seq == Q_INSTALL_STEPS) ? &ctx->recipe->install : NULL;
        Step **steps = (build_info) ? &build_info->steps : &install_info->steps;
        int *count = (build_info) ? &build_info->step_count : &install_info->step_count;
        *steps = realloc(*steps, (*count + 1) * sizeof(Step));
        (*steps)[*count].command = strdup(value);
        (*count)++;
    }
}

static void update_map_state(ParserContext *ctx, bool entering) {
    if (entering) {
        ctx->map_level++;
        ctx->state = S_KEY;
        ctx->seq_states[ctx->map_level - 1] = Q_NONE;
        MapState parent_map = (ctx->map_level > 1) ? ctx->map_states[ctx->map_level - 2] : M_ROOT;
        MapState *current_map = &ctx->map_states[ctx->map_level - 1];
        if (parent_map == M_ROOT && ctx->current_key) {
            if (strcmp(ctx->current_key, "source") == 0) *current_map = M_SOURCE;
            else if (strcmp(ctx->current_key, "dependencies") == 0) *current_map = M_DEPS;
            else if (strcmp(ctx->current_key, "build") == 0) *current_map = M_BUILD;
            else if (strcmp(ctx->current_key, "install") == 0) *current_map = M_INSTALL;
            else *current_map = M_ROOT;
        } else {
            *current_map = M_ROOT;
        }
    } else {
        if (ctx->map_level > 0) ctx->map_level--;
        ctx->state = S_KEY;
    }
}

static void update_sequence_state(ParserContext *ctx, bool entering) {
    if (ctx->map_level == 0) return;
    SequenceState *current_seq = &ctx->seq_states[ctx->map_level - 1];
    if (entering) {
        MapState current_map = ctx->map_states[ctx->map_level - 1];
        if (!ctx->current_key) return;
        if (current_map == M_DEPS) {
            if (strcmp(ctx->current_key, "build") == 0) *current_seq = Q_DEPS_BUILD;
            else if (strcmp(ctx->current_key, "runtime") == 0) *current_seq = Q_DEPS_RUNTIME;
        } else if (current_map == M_BUILD && strcmp(ctx->current_key, "steps") == 0) {
            *current_seq = Q_BUILD_STEPS;
        } else if (current_map == M_INSTALL && strcmp(ctx->current_key, "steps") == 0) {
            *current_seq = Q_INSTALL_STEPS;
        }
    } else {
        *current_seq = Q_NONE;
    }
}

Recipe* recipe_parse_file(const char *filepath) {
    FILE *fh = fopen(filepath, "r");
    if (!fh) return NULL;
    
    yaml_parser_t parser;
    yaml_event_t event;
    Recipe *recipe = calloc(1, sizeof(Recipe));
    if (!recipe) { fclose(fh); return NULL; }

    ParserContext ctx = { .recipe = recipe, .map_states[0] = M_ROOT };
    yaml_parser_initialize(&parser);
    yaml_parser_set_input_file(&parser, fh);
    
    int done = 0;
    while (!done) {
        if (!yaml_parser_parse(&parser, &event)) { free_recipe(recipe); recipe = NULL; break; }
        switch (event.type) {
            case YAML_STREAM_END_EVENT: done = 1; break;
            case YAML_MAPPING_START_EVENT: update_map_state(&ctx, true); break;
            case YAML_MAPPING_END_EVENT: update_map_state(&ctx, false); break;
            case YAML_SEQUENCE_START_EVENT: update_sequence_state(&ctx, true); break;
            case YAML_SEQUENCE_END_EVENT: update_sequence_state(&ctx, false); break;
            case YAML_SCALAR_EVENT: handle_scalar(&ctx, &event); break;
            default: break;
        }
        yaml_event_delete(&event);
    }

    free(ctx.current_key);
    yaml_parser_delete(&parser);
    fclose(fh);
    return recipe;
}

void free_recipe(Recipe *recipe) {
    if (!recipe) return;
    free(recipe->info.name); free(recipe->info.version); free(recipe->info.description);
    free(recipe->source.url); free(recipe->source.sha256); free(recipe->source.format);
    for (int i = 0; i < recipe->dependencies.build_count; i++) free(recipe->dependencies.build[i]);
    free(recipe->dependencies.build);
    for (int i = 0; i < recipe->dependencies.runtime_count; i++) free(recipe->dependencies.runtime[i]);
    free(recipe->dependencies.runtime);
    for (int i = 0; i < recipe->build.step_count; i++) free(recipe->build.steps[i].command);
    free(recipe->build.steps);
    for (int i = 0; i < recipe->install.step_count; i++) free(recipe->install.steps[i].command);
    free(recipe->install.steps);
    free(recipe);
}

void free_package(Package *package) {
    if (!package) return;
    free(package->name); free(package->version);
    for (int i = 0; i < package->file_count; i++) free(package->files[i]);
    free(package->files);
    free(package);
}
