#include <stdbool.h>
#ifndef WEAVE_MODELS_H
#define WEAVE_MODELS_H

typedef struct {
    char *name;
    char *version;
    char *description;
} RecipeInfo;

typedef struct {
    char *url;
    char *sha256;
    char *format;
} SourceInfo;

typedef struct {
    char **build;
    int build_count;
    char **runtime;
    int runtime_count;
} Dependencies;

typedef struct {
    char *command;
} BuildStep;

typedef struct {
    bool out_of_source;
    BuildStep *steps;
    int step_count;
} BuildInfo;

typedef struct {
    RecipeInfo info;
    SourceInfo source;
    Dependencies dependencies;
    BuildInfo build;
} Recipe;

void free_recipe(Recipe *recipe);

typedef struct {
    char *name;
    char *version;
    char **files;
    int file_count;
    long install_date;
} Package;

void free_package(Package *package);

#endif // WEAVE_MODELS_H
