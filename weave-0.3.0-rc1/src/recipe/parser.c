#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <yaml.h>
#include "weave/recipe/parser.h"
#include "weave/models.h"

typedef enum { S_KEY, S_VALUE } ParserState;
typedef enum { M_ROOT, M_SOURCE, M_DEPS, M_BUILD, M_INSTALL } MapState;
typedef enum { Q_NONE, Q_DEPS_BUILD, Q_DEPS_RUNTIME, Q_BUILD_STEPS, Q_INSTALL_STEPS } SeqState;

typedef struct {
    Recipe *recipe;
    ParserState state;
    char *key;
    int map_level;
    MapState map[8];
    SeqState seq[8];
} ParserContext;

static void handle_scalar(ParserContext *ctx, const char *val) {
    if (ctx->state == S_KEY) {
        free(ctx->key);
        ctx->key = strdup(val);
        ctx->state = S_VALUE;
        return;
    }
    
    MapState map = ctx->map[ctx->map_level > 0 ? ctx->map_level - 1 : 0];
    SeqState seq = ctx->seq[ctx->map_level > 0 ? ctx->map_level - 1 : 0];

    if (ctx->state == S_VALUE && ctx->key) {
        if (map == M_ROOT) {
            if (strcmp(ctx->key, "name") == 0) ctx->recipe->info.name = strdup(val);
            else if (strcmp(ctx->key, "version") == 0) ctx->recipe->info.version = strdup(val);
            else if (strcmp(ctx->key, "description") == 0) ctx->recipe->info.description = strdup(val);
        } else if (map == M_SOURCE) {
            if (strcmp(ctx->key, "url") == 0) ctx->recipe->source.url = strdup(val);
            else if (strcmp(ctx->key, "sha256") == 0) ctx->recipe->source.sha256 = strdup(val);
            else if (strcmp(ctx->key, "format") == 0) ctx->recipe->source.format = strdup(val);
        } else if (map == M_BUILD) {
            if (strcmp(ctx->key, "out_of_source") == 0) ctx->recipe->build.out_of_source = (strcmp(val, "true") == 0);
        }
    }

    if (seq == Q_DEPS_BUILD || seq == Q_DEPS_RUNTIME) {
        char ***list = (seq == Q_DEPS_BUILD) ? &ctx->recipe->dependencies.build : &ctx->recipe->dependencies.runtime;
        int *count = (seq == Q_DEPS_BUILD) ? &ctx->recipe->dependencies.build_count : &ctx->recipe->dependencies.runtime_count;
        *list = realloc(*list, (*count + 1) * sizeof(char *));
        (*list)[*count] = strdup(val); (*count)++;
    } else if (seq == Q_BUILD_STEPS || seq == Q_INSTALL_STEPS) {
        Step **steps = (seq == Q_BUILD_STEPS) ? &ctx->recipe->build.steps : &ctx->recipe->install.steps;
        int *count = (seq == Q_BUILD_STEPS) ? &ctx->recipe->build.step_count : &ctx->recipe->install.step_count;
        *steps = realloc(*steps, (*count + 1) * sizeof(Step));
        (*steps)[*count].command = strdup(val); (*count)++;
    }
    ctx->state = S_KEY;
}

static void update_map(ParserContext *ctx, bool enter) {
    ctx->state = S_KEY;
    if (enter) {
        ctx->map_level++;
        ctx->seq[ctx->map_level - 1] = Q_NONE;
        MapState parent = (ctx->map_level > 1) ? ctx->map[ctx->map_level - 2] : M_ROOT;
        MapState *curr = &ctx->map[ctx->map_level - 1];
        if (parent == M_ROOT && ctx->key) {
            if (strcmp(ctx->key, "source") == 0) *curr = M_SOURCE;
            else if (strcmp(ctx->key, "dependencies") == 0) *curr = M_DEPS;
            else if (strcmp(ctx->key, "build") == 0) *curr = M_BUILD;
            else if (strcmp(ctx->key, "install") == 0) *curr = M_INSTALL;
            else *curr = M_ROOT;
        } else { *curr = M_ROOT; }
    } else { if (ctx->map_level > 0) ctx->map_level--; }
}

static void update_seq(ParserContext *ctx, bool enter) {
    if (ctx->map_level == 0) return;
    SeqState *curr = &ctx->seq[ctx->map_level - 1];
    if (enter && ctx->key) {
        MapState map = ctx->map[ctx->map_level - 1];
        if (map == M_DEPS) {
            if (strcmp(ctx->key, "build") == 0) *curr = Q_DEPS_BUILD;
            else if (strcmp(ctx->key, "runtime") == 0) *curr = Q_DEPS_RUNTIME;
        } else if (map == M_BUILD && strcmp(ctx->key, "steps") == 0) *curr = Q_BUILD_STEPS;
        else if (map == M_INSTALL && strcmp(ctx->key, "steps") == 0) *curr = Q_INSTALL_STEPS;
    } else { *curr = Q_NONE; }
}

Recipe* recipe_parse_from_file(const char *filepath) {
    FILE *fh = fopen(filepath, "r");
    if (!fh) { fprintf(stderr, "Error: Cannot open recipe file: %s\n", filepath); return NULL; }
    
    yaml_parser_t parser;
    yaml_event_t event;
    Recipe *recipe = calloc(1, sizeof(Recipe));
    if (!recipe) { fclose(fh); return NULL; }

    ParserContext ctx = { .recipe = recipe, .map[0] = M_ROOT, .state = S_KEY };
    yaml_parser_initialize(&parser);
    yaml_parser_set_input_file(&parser, fh);
    
    int done = 0;
    while (!done) {
        if (!yaml_parser_parse(&parser, &event)) { free_recipe(recipe); recipe = NULL; break; }
        switch (event.type) {
            case YAML_STREAM_END_EVENT: done = 1; break;
            case YAML_MAPPING_START_EVENT: update_map(&ctx, true); break;
            case YAML_MAPPING_END_EVENT: update_map(&ctx, false); break;
            case YAML_SEQUENCE_START_EVENT: update_seq(&ctx, true); break;
            case YAML_SEQUENCE_END_EVENT: update_seq(&ctx, false); break;
            case YAML_SCALAR_EVENT: handle_scalar(&ctx, (const char*)event.data.scalar.value); break;
            default: break;
        }
        yaml_event_delete(&event);
    }

    free(ctx.key);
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
