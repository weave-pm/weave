#ifndef WEAVE_MODELS_H
#define WEAVE_MODELS_H

#include <stdbool.h>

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
} Step;

typedef struct {
    bool out_of_source;
    Step *steps;
    int step_count;
} BuildInfo;

typedef struct {
    Step *steps;
    int step_count;
} InstallInfo;

typedef struct {
    RecipeInfo info;
    SourceInfo source;
    Dependencies dependencies;
    BuildInfo build;
    InstallInfo install;
} Recipe;

void free_recipe(Recipe *recipe);

typedef enum {
    PKG_ORIGIN_WEAVE,
    PKG_ORIGIN_DISCOVERED
} PackageOrigin;

typedef struct {
    char *name;
    char *version;
    char **files;
    int file_count;
    long install_date;
    PackageOrigin origin;
} Package;

void free_package(Package *package);

#endif // WEAVE_MODELS_H
