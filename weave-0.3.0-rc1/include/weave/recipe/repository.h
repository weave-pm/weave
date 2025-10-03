#ifndef WEAVE_RECIPE_REPOSITORY_H
#define WEAVE_RECIPE_REPOSITORY_H

#include <stdbool.h>

typedef struct RecipeRepository RecipeRepository;

RecipeRepository* recipe_repo_new(const char *url, const char *local_path);
void recipe_repo_free(RecipeRepository *repo);
bool recipe_repo_update(RecipeRepository *repo);
const char* recipe_repo_get_path(const RecipeRepository *repo);

#endif // WEAVE_RECIPE_REPOSITORY_H
