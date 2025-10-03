#ifndef WEAVE_RECIPE_LOADER_H
#define WEAVE_RECIPE_LOADER_H

#include "weave/models.h"
#include "weave/recipe/repository.h"

typedef struct RecipeLoader RecipeLoader;

RecipeLoader* recipe_loader_new(const RecipeRepository* repo);
void recipe_loader_free(RecipeLoader* loader);
Recipe* recipe_loader_load(const RecipeLoader* loader, const char* package_name);

#endif // WEAVE_RECIPE_LOADER_H
