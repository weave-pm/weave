#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "weave/recipe/repository.h"
#include "weave/utils/git.h"

struct RecipeRepository {
    char *url;
    char *path;
};

RecipeRepository* recipe_repo_new(const char *url, const char *local_path) {
    RecipeRepository *repo = malloc(sizeof(RecipeRepository));
    if (!repo) return NULL;
    repo->url = strdup(url);
    repo->path = strdup(local_path);
    if (!repo->url || !repo->path) {
        free(repo->url);
        free(repo->path);
        free(repo);
        return NULL;
    }
    return repo;
}

void recipe_repo_free(RecipeRepository *repo) {
    if (repo) {
        free(repo->url);
        free(repo->path);
        free(repo);
    }
}

bool recipe_repo_update(RecipeRepository *repo) {
    return git_update_repo(repo->url, repo->path);
}

const char* recipe_repo_get_path(const RecipeRepository *repo) {
    return repo->path;
}
