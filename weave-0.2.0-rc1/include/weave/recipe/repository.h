#ifndef WEAVE_RECIPE_REPOSITORY_H
#define WEAVE_RECIPE_REPOSITORY_H

#include <stdbool.h>

typedef struct RecipeRepository RecipeRepository;

RecipeRepository* recipe_repository_new(const char *repo_url, const char *local_path);

bool recipe_repository_update(RecipeRepository *repo);

const char* recipe_repository_get_path(RecipeRepository *repo);

void recipe_repository_free(RecipeRepository *repo);

#endif // WEAVE_RECIPE_REPOSITORY_H
