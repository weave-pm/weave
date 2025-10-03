#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <pwd.h>
#include <errno.h>

#include "weave/core/manager.h"
#include "weave/recipe/repository.h"
#include "weave/recipe/loader.h"
#include "weave/utils/download.h"
#include "weave/utils/archive.h"
#include "weave/core/builder.h"
#include "weave/core/installer.h"
#include "weave/core/remover.h"
#include "weave/db/database.h"
#include "weave/inspector/inspector.h"
#include "weave/models.h"

struct WeaveManager {
    RecipeRepository* repo;
    RecipeLoader* loader;
    Database* db;
    char cache_dir[1024];
    char sources_dir[1024];
    char builds_dir[1024];
};

static void setup_paths(WeaveManager* manager) {
    const char *home_dir = getenv("HOME");
    if (!home_dir) {
        struct passwd *pw = getpwuid(getuid());
        home_dir = pw ? pw->pw_dir : "";
    }
    snprintf(manager->cache_dir, sizeof(manager->cache_dir), "%s/.cache/weave", home_dir);
    snprintf(manager->sources_dir, sizeof(manager->sources_dir), "%s/sources", manager->cache_dir);
    snprintf(manager->builds_dir, sizeof(manager->builds_dir), "%s/builds", manager->cache_dir);
    
    mkdir(manager->cache_dir, 0755);
    mkdir(manager->sources_dir, 0755);
    mkdir(manager->builds_dir, 0755);
}

WeaveManager* weave_manager_new(void) {
    WeaveManager* manager = calloc(1, sizeof(WeaveManager));
    if (!manager) return NULL;
    
    setup_paths(manager);

    char recipes_path[2048];
    char db_path[2048];
    snprintf(recipes_path, sizeof(recipes_path), "%s/recipes", manager->cache_dir);
    snprintf(db_path, sizeof(db_path), "%s/packages.db", manager->cache_dir);

    manager->repo = recipe_repository_new("https://github.com/weave-pm/weave-recipes.git", recipes_path);
    manager->loader = recipe_loader_new(manager->repo);
    manager->db = db_open(db_path);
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

static char* download_source(WeaveManager* manager, const Recipe* recipe) {
    char source_filename[256];
    char *last_slash = strrchr(recipe->source.url, '/');
    snprintf(source_filename, sizeof(source_filename), "%s", last_slash ? last_slash + 1 : "download.tmp");

    size_t path_len = strlen(manager->sources_dir) + strlen(source_filename) + 2;
    char* source_path = malloc(path_len);
    snprintf(source_path, path_len, "%s/%s", manager->sources_dir, source_filename);

    if (access(source_path, F_OK) != 0) {
        if (!download_file(recipe->source.url, source_path)) {
            free(source_path); return NULL;
        }
    } else {
        printf("==> Using cached source: %s\n", source_filename);
    }
    return source_path;
}

static char* extract_source(WeaveManager* manager, const char* source_path, const Recipe* recipe) {
    size_t len = strlen(manager->builds_dir) + strlen(recipe->info.name) + 12;
    char* extract_dir = malloc(len);
    snprintf(extract_dir, len, "%s/%s-extracted", manager->builds_dir, recipe->info.name);
    
    char command[4096];
    snprintf(command, sizeof(command), "rm -rf %s && mkdir -p %s", extract_dir, extract_dir);
    system(command);
    
    if (!archive_extract(source_path, extract_dir)) {
        free(extract_dir); return NULL;
    }
    return extract_dir;
}

bool weave_manager_install_package(WeaveManager* manager, const char* package_name) {
    Package *existing_pkg = db_get_package_by_name(manager->db, package_name);
    if (existing_pkg) {
        printf("==> Package '%s' version %s is already installed. Nothing to do.\n", existing_pkg->name, existing_pkg->version);
        free_package(existing_pkg);
        return true;
    }

    if (!recipe_repository_update(manager->repo)) return false;
    Recipe* recipe = recipe_loader_load(manager->loader, package_name);
    if (!recipe) return false;
    
    char* source_path = download_source(manager, recipe);
    if (!source_path) { free_recipe(recipe); return false; }

    char* extract_dir = extract_source(manager, source_path, recipe);
    if (!extract_dir) { free(source_path); free_recipe(recipe); return false; }

    char* work_dir = builder_prepare_build_directory(recipe, extract_dir);
    if (!builder_run(recipe, extract_dir, work_dir)) {
        free(source_path); free(extract_dir); free(work_dir); free_recipe(recipe); return false;
    }

    Package* pkg = installer_run(recipe, work_dir);
    if (pkg) {
        db_add_package(manager->db, pkg);
        printf("==> Successfully registered '%s' in the database.\n", pkg->name);
        free_package(pkg);
    }

    char command[4096];
    snprintf(command, sizeof(command), "rm -rf %s", extract_dir);
    system(command);
    if (strcmp(extract_dir, work_dir) != 0) {
        snprintf(command, sizeof(command), "rm -rf %s", work_dir);
        system(command);
    }
    
    free(source_path); free(extract_dir); free(work_dir); free_recipe(recipe);
    printf("==> Installation of '%s' completed successfully.\n", package_name);
    return true;
}

bool weave_manager_remove_package(WeaveManager* manager, const char* package_name) {
    return remover_remove_package(manager->db, package_name);
}

void weave_manager_list_packages(WeaveManager* manager) {
    int count = 0;
    Package** packages = db_get_all_packages(manager->db, &count);
    if (!packages) {
        printf("No packages found in the database.\n");
        return;
    }

    printf("%-20s %-15s %-12s\n", "NAME", "VERSION", "ORIGIN");
    printf("--------------------------------------------------\n");
    for (int i = 0; i < count; i++) {
        printf("%-20s %-15s %-12s\n",
            packages[i]->name,
            packages[i]->version,
            packages[i]->origin == PKG_ORIGIN_WEAVE ? "weave" : "discovered"
        );
        free_package(packages[i]);
    }
    free(packages);
}

void weave_manager_scan_system(WeaveManager* manager) {
    inspector_scan_system(manager->db);
}
