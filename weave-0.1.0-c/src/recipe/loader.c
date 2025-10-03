#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include "weave/recipe/loader.h"
#include "weave/recipe/parser.h"

struct RecipeLoader {
    const char *base_path;
};

RecipeLoader* recipe_loader_new(RecipeRepository *repo) {
    if (!repo) {
        return NULL;
    }
    
    RecipeLoader *loader = malloc(sizeof(RecipeLoader));
    if (!loader) {
        return NULL;
    }
    
    loader->base_path = recipe_repository_get_path(repo);
    return loader;
}

static char* find_recipe_file(const char *base_path, const char *package_name) {
    char path_buffer[1024];
    struct stat st;

    snprintf(path_buffer, sizeof(path_buffer), "%s/%s/recipe.yaml", base_path, package_name);
    if (stat(path_buffer, &st) == 0 && S_ISREG(st.st_mode)) {
        return strdup(path_buffer);
    }
    
    snprintf(path_buffer, sizeof(path_buffer), "%s/%s/recipe.yml", base_path, package_name);
    if (stat(path_buffer, &st) == 0 && S_ISREG(st.st_mode)) {
        return strdup(path_buffer);
    }

    return NULL;
}

Recipe* recipe_loader_load(RecipeLoader *loader, const char *package_name) {
    if (!loader || !package_name) {
        return NULL;
    }

    printf("Loading recipe for '%s'...\n", package_name);
    
    char *recipe_file = find_recipe_file(loader->base_path, package_name);
    if (!recipe_file) {
        fprintf(stderr, "Error: Recipe for package '%s' not found.\n", package_name);
        return NULL;
    }
    
    printf("Found recipe file: %s\n", recipe_file);
    Recipe *recipe = recipe_parse_file(recipe_file);
    free(recipe_file);

    if (!recipe) {
        fprintf(stderr, "Error: Failed to parse recipe for '%s'.\n", package_name);
        return NULL;
    }

    if (!recipe->info.name || !recipe->info.version || !recipe->source.url) {
        fprintf(stderr, "Error: Recipe is missing required fields (name, version, or source.url).\n");
        free_recipe(recipe);
        return NULL;
    }
    
    printf("Successfully loaded and parsed recipe for %s version %s.\n", recipe->info.name, recipe->info.version);
    return recipe;
}

void recipe_loader_free(RecipeLoader *loader) {
    free(loader);
}
