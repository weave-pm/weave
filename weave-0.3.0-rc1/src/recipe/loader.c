#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include "weave/recipe/loader.h"
#include "weave/recipe/parser.h"

struct RecipeLoader {
    const char *recipes_path;
};

RecipeLoader* recipe_loader_new(const RecipeRepository *repo) {
    RecipeLoader *loader = malloc(sizeof(RecipeLoader));
    if (!loader) return NULL;
    loader->recipes_path = recipe_repo_get_path(repo);
    return loader;
}

void recipe_loader_free(RecipeLoader *loader) {
    free(loader);
}

static char* find_recipe_filepath(const char *base_path, const char *package_name) {
    char path_buffer[4096];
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

Recipe* recipe_loader_load(const RecipeLoader *loader, const char *package_name) {
    printf("==> Loading recipe for '%s'...\n", package_name);
    
    char *filepath = find_recipe_filepath(loader->recipes_path, package_name);
    if (!filepath) {
        fprintf(stderr, "Error: Recipe for package '%s' not found.\n", package_name);
        return NULL;
    }
    
    Recipe *recipe = recipe_parse_from_file(filepath);
    free(filepath);

    if (!recipe) {
        fprintf(stderr, "Error: Failed to parse recipe for '%s'.\n", package_name);
        return NULL;
    }

    if (!recipe->info.name || !recipe->info.version || !recipe->source.url || recipe->install.step_count == 0) {
        fprintf(stderr, "Error: Recipe is missing required fields (name, version, source.url, or install steps).\n");
        free_recipe(recipe);
        return NULL;
    }
    
    printf("==> Successfully loaded recipe for %s %s.\n", recipe->info.name, recipe->info.version);
    return recipe;
}
