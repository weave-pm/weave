#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <pwd.h>

#include "weave/core/manager.h"
#include "weave/recipe/repository.h"
#include "weave/recipe/loader.h"
#include "weave/utils/download.h"
#include "weave/utils/archive.h"
#include "weave/core/builder.h"
#include "weave/core/installer.h"
#include "weave/db/database.h"
#include "weave/models.h"

struct WeaveManager {
    RecipeRepository* repo;
    RecipeLoader* loader;
    Database* db;
    char cache_dir[1024];
    char sources_dir[1024];
    char builds_dir[1024];
    char db_path[1024];
};

static bool ensure_dir_exists(const char* path) {
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
        return true;
    }
    if (mkdir(path, 0755) != 0 && errno != EEXIST) {
        perror("mkdir");
        return false;
    }
    return true;
}

WeaveManager* weave_manager_new(void) {
    WeaveManager* manager = malloc(sizeof(WeaveManager));
    if (!manager) return NULL;
    
    const char *home_dir = getenv("HOME");
    if (!home_dir) {
        struct passwd *pw = getpwuid(getuid());
        home_dir = pw->pw_dir;
    }

    snprintf(manager->cache_dir, sizeof(manager->cache_dir), "%s/.cache/weave", home_dir);
    snprintf(manager->sources_dir, sizeof(manager->sources_dir), "%s/sources", manager->cache_dir);
    snprintf(manager->builds_dir, sizeof(manager->builds_dir), "%s/builds", manager->cache_dir);
    snprintf(manager->db_path, sizeof(manager->db_path), "%s/packages.db", manager->cache_dir);

    ensure_dir_exists(manager->cache_dir);
    ensure_dir_exists(manager->sources_dir);
    ensure_dir_exists(manager->builds_dir);

    char recipes_path[1024];
    snprintf(recipes_path, sizeof(recipes_path), "%s/recipes", manager->cache_dir);

    manager->repo = recipe_repository_new("https://github.com/weave-pm/weave-recipes.git", recipes_path);
    manager->loader = recipe_loader_new(manager->repo);
    manager->db = db_open(manager->db_path);
    if (manager->db) {
        db_init_schema(manager->db);
    }
    
    return manager;
}

void weave_manager_free(WeaveManager* manager) {
    if (manager) {
        recipe_repository_free(manager->repo);
        recipe_loader_free(manager->loader);
        db_close(manager->db);
        free(manager);
    }
}

bool weave_manager_install_package(WeaveManager* manager, const char* package_name) {
    printf("==> Initializing installation for '%s'\n", package_name);

    if (db_is_package_installed(manager->db, package_name)) {
        printf("==> Package '%s' is already installed. Nothing to do.\n", package_name);
        return true;
    }
    
    if (!recipe_repository_update(manager->repo)) {
        return false;
    }

    Recipe* recipe = recipe_loader_load(manager->loader, package_name);
    if (!recipe) return false;

    char source_filename[256];
    char *last_slash = strrchr(recipe->source.url, '/');
    snprintf(source_filename, sizeof(source_filename), "%s", last_slash ? last_slash + 1 : recipe->source.url);

    char source_path[2048];
    snprintf(source_path, sizeof(source_path), "%s/%s", manager->sources_dir, source_filename);
    
    if (access(source_path, F_OK) != 0) {
        if (!download_file(recipe->source.url, source_path)) {
            free_recipe(recipe);
            return false;
        }
    } else {
        printf("==> Using cached source: %s\n", source_filename);
    }

    char extract_dir[2048];
    snprintf(extract_dir, sizeof(extract_dir), "%s/%s-extracted", manager->builds_dir, recipe->info.name);
    
    char command[4096];
    snprintf(command, sizeof(command), "rm -rf %s && mkdir -p %s", extract_dir, extract_dir);
    system(command);
    
    if (!archive_extract(source_path, extract_dir)) {
        free_recipe(recipe);
        return false;
    }

    if (!builder_build_package(recipe, extract_dir)) {
        free_recipe(recipe);
        return false;
    }

    Package* pkg = installer_install_package(recipe, extract_dir);
    if (!pkg) {
        free_recipe(recipe);
        return false;
    }
    
    if (!db_save_package(manager->db, pkg)) {
        fprintf(stderr, "Error: Failed to save package information to database.\n");
    } else {
        printf("==> Successfully registered '%s' in the database.\n", pkg->name);
    }
    
    printf("==> Cleaning up build files...\n");
    snprintf(command, sizeof(command), "rm -rf %s", extract_dir);
    system(command);
    
    char build_dir[2048];
    snprintf(build_dir, sizeof(build_dir), "%s-build", extract_dir);
    snprintf(command, sizeof(command), "rm -rf %s", build_dir);
    system(command);
    
    free_recipe(recipe);
    free_package(pkg);

    printf("==> Installation of '%s' completed successfully.\n", package_name);
    return true;
}
