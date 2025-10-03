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

RecipeRepository* recipe_repository_new(const char *repo_url, const char *local_path) {
    if (!repo_url || !local_path) {
        return NULL;
    }
    
    RecipeRepository *repo = malloc(sizeof(RecipeRepository));
    if (!repo) {
        return NULL;
    }

    repo->url = strdup(repo_url);
    repo->path = strdup(local_path);

    if (!repo->url || !repo->path) {
        free(repo->url);
        free(repo->path);
        free(repo);
        return NULL;
    }

    return repo;
}

bool recipe_repository_update(RecipeRepository *repo) {
    if (!repo) {
        return false;
    }
    
    return git_ensure_repo_is_current(repo->url, repo->path);
}

const char* recipe_repository_get_path(RecipeRepository *repo) {
    if (!repo) {
        return NULL;
    }
    return repo->path;
}

void recipe_repository_free(RecipeRepository *repo) {
    if (repo) {
        free(repo->url);
        repo->url = NULL;
        free(repo->path);
        repo->path = NULL;
        free(repo);
    }
}
