#ifndef WEAVE_RECIPE_LOADER_H
#define WEAVE_RECIPE_LOADER_H

#include "weave/models.h"
#include "weave/recipe/repository.h"

typedef struct RecipeLoader RecipeLoader;

RecipeLoader* recipe_loader_new(RecipeRepository* repo);

Recipe* recipe_loader_load(RecipeLoader* loader, const char* package_name);

void recipe_loader_free(RecipeLoader* loader);

#endif // WEAVE_RECIPE_LOADER_H
