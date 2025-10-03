#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <pwd.h>
#include <dirent.h>

#include "weave/core/manager.h"
#include "weave/recipe/repository.h"
#include "weave/recipe/loader.h"
#include "weave/receipt/receipt.h"
#include "weave/utils/download.h"
#include "weave/utils/archive.h"
#include "weave/core/builder.h"
#include "weave/core/installer.h"
#include "weave/core/remover.h"
#include "weave/inspector/inspector.h"
#include "weave/models.h"

struct WeaveManager {
    RecipeRepository* repo;
    RecipeLoader* loader;
    char cache_dir[1024];
    char sources_dir[1024];
    char builds_dir[1024];
    char install_prefix[1024];
};

static void init_paths(WeaveManager* m) {
    const char *home = getenv("HOME");
    if (!home) home = getpwuid(getuid())->pw_dir;
    
    snprintf(m->cache_dir, sizeof(m->cache_dir), "%s/.cache/weave", home);
    snprintf(m->sources_dir, sizeof(m->sources_dir), "%s/sources", m->cache_dir);
    snprintf(m->builds_dir, sizeof(m->builds_dir), "%s/builds", m->cache_dir);
    snprintf(m->install_prefix, sizeof(m->install_prefix), "/usr/local");
    
    mkdir(m->cache_dir, 0755);
    mkdir(m->sources_dir, 0755);
    mkdir(m->builds_dir, 0755);
}

WeaveManager* manager_new(void) {
    WeaveManager* m = calloc(1, sizeof(WeaveManager));
    init_paths(m);
    
    char recipes_path[2048];
    snprintf(recipes_path, sizeof(recipes_path), "%s/recipes", m->cache_dir);

    m->repo = recipe_repo_new("https://github.com/weave-pm/weave-recipes.git", recipes_path);
    m->loader = recipe_loader_new(m->repo);
    return m;
}

void manager_free(WeaveManager* m) {
    if (m) {
        recipe_repo_free(m->repo);
        recipe_loader_free(m->loader);
        free(m);
    }
}

static char* get_source_file(WeaveManager* m, const Recipe* r) {
    char *fname = strrchr(r->source.url, '/');
    fname = fname ? fname + 1 : (char*)r->source.url;
    
    size_t len = strlen(m->sources_dir) + strlen(fname) + 2;
    char* path = malloc(len);
    snprintf(path, len, "%s/%s", m->sources_dir, fname);
    
    if (access(path, F_OK) != 0) {
        if (!download_file(r->source.url, path)) { free(path); return NULL; }
    } else { printf("==> Using cached source: %s\n", fname); }
    return path;
}

static char* find_actual_source_dir(const char* extract_dir) {
    DIR *d = opendir(extract_dir);
    if (!d) return strdup(extract_dir);
    
    struct dirent *dir;
    int count = 0;
    char* first_dir_name = NULL;
    
    while ((dir = readdir(d)) != NULL) {
        if (strcmp(dir->d_name, ".") == 0 || strcmp(dir->d_name, "..") == 0) continue;
        count++;
        if (dir->d_type == DT_DIR && !first_dir_name) {
            first_dir_name = strdup(dir->d_name);
        }
    }
    closedir(d);

    if (count == 1 && first_dir_name) {
        size_t len = strlen(extract_dir) + strlen(first_dir_name) + 2;
        char *path = malloc(len);
        snprintf(path, len, "%s/%s", extract_dir, first_dir_name);
        free(first_dir_name);
        return path;
    }
    
    free(first_dir_name);
    return strdup(extract_dir);
}

bool manager_install(WeaveManager* m, const char* name) {
    if (receipt_exists(name)) {
        printf("==> Package '%s' is already installed.\n", name);
        return true;
    }
    if (!recipe_repo_update(m->repo)) return false;
    
    Recipe* r = recipe_loader_load(m->loader, name);
    if (!r) return false;
    
    char* src_path = get_source_file(m, r);
    if (!src_path) { free_recipe(r); return false; }
    
    char extract_base_dir[2048];
    snprintf(extract_base_dir, sizeof(extract_base_dir), "%s/%s", m->builds_dir, r->info.name);
    char cmd[4096];
    snprintf(cmd, sizeof(cmd), "rm -rf %s && mkdir -p %s", extract_base_dir, extract_base_dir);
    system(cmd);
    
    if (!archive_extract(src_path, extract_base_dir)) { free_recipe(r); free(src_path); return false; }
    
    char* source_dir = find_actual_source_dir(extract_base_dir);
    printf("==> Source code found in: %s\n", source_dir);

    char* work_dir = builder_prepare_workdir(r, source_dir);
    bool ok = builder_run(r, source_dir, work_dir, m->install_prefix);
    
    Package* pkg = NULL;
    if (ok) pkg = installer_run(r, work_dir, m->install_prefix);
    
    if (pkg) {
        receipt_save(pkg);
        printf("==> Successfully registered '%s' receipt.\n", pkg->name);
    } else {
        ok = false;
        fprintf(stderr, "Error: Installation failed for '%s'.\n", name);
    }

    snprintf(cmd, sizeof(cmd), "rm -rf %s", extract_base_dir); system(cmd);
    if (strcmp(source_dir, work_dir) != 0) {
        snprintf(cmd, sizeof(cmd), "rm -rf %s", work_dir); system(cmd);
    }

    free(src_path); free(source_dir); free(work_dir); free_recipe(r); free_package(pkg);
    return ok;
}

bool manager_remove(WeaveManager* m, const char* name) {
    (void)m; return remover_run(name);
}

void manager_list(WeaveManager* m) {
    (void)m;
    int count = 0;
    char** names = receipt_list_all(&count);
    if (count == 0) { printf("No packages found.\n"); return; }
    
    printf("%-20s %-15s %s\n", "NAME", "VERSION", "ORIGIN");
    printf("------------------------------------------------------\n");
    
    for (int i = 0; i < count; i++) {
        Package* pkg = receipt_load(names[i]);
        if (pkg) {
            printf("%-20s %-15s %s\n", pkg->name, pkg->version,
                   pkg->origin == PKG_ORIGIN_WEAVE ? "weave" : "discovered");
            free_package(pkg);
        }
        free(names[i]);
    }
    free(names);
}

void manager_scan(WeaveManager* m) {
    (void)m; inspector_run_scan();
}
