#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "weave/core/remover.h"
#include "weave/receipt/receipt.h"
#include "weave/models.h"

static void delete_files(const Package *pkg) {
    printf("==> Removing %d files for package '%s'...\n", pkg->file_count, pkg->name);
    for (int i = 0; i < pkg->file_count; ++i) {
        if (remove(pkg->files[i]) != 0) {
            fprintf(stderr, "Warning: Failed to remove file: %s\n", pkg->files[i]);
        }
    }
}

static void delete_empty_dirs(const Package *pkg) {
    char **dirs = NULL;
    int dir_count = 0;
    
    for (int i = 0; i < pkg->file_count; i++) {
        char *path = strdup(pkg->files[i]);
        char *last_slash = strrchr(path, '/');
        if (last_slash) {
            *last_slash = '\0';
            bool found = false;
            for (int j = 0; j < dir_count; j++) {
                if (strcmp(dirs[j], path) == 0) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                dirs = realloc(dirs, (dir_count + 1) * sizeof(char*));
                dirs[dir_count++] = strdup(path);
            }
        }
        free(path);
    }

    for (int i = 0; i < dir_count; i++) {
        rmdir(dirs[i]);
        free(dirs[i]);
    }
    free(dirs);
}

bool remover_run(const char *package_name) {
    printf("==> Preparing to remove package '%s'...\n", package_name);
    
    Package *pkg = receipt_load(package_name);
    if (!pkg) {
        fprintf(stderr, "Error: Package '%s' is not installed or receipt is corrupted.\n", package_name);
        return false;
    }

    if (pkg->origin == PKG_ORIGIN_DISCOVERED) {
        fprintf(stderr, "Error: Cannot remove a system-discovered package ('%s').\n", package_name);
        free_package(pkg);
        return false;
    }

    delete_files(pkg);
    delete_empty_dirs(pkg);

    printf("==> Unregistering package '%s'.\n", package_name);
    if (!receipt_delete(package_name)) {
        fprintf(stderr, "Error: Failed to delete receipt file for '%s'.\n", package_name);
        free_package(pkg);
        return false;
    }
    
    free_package(pkg);
    printf("==> Successfully removed package '%s'.\n", package_name);
    return true;
}

void free_package(Package *package) {
    if (!package) return;
    free(package->name); free(package->version);
    for (int i = 0; i < package->file_count; i++) free(package->files[i]);
    free(package->files);
    free(package);
}
