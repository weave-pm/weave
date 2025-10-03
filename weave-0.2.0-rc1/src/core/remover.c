#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "weave/core/remover.h"
#include "weave/models.h"

static bool delete_files(Package *pkg) {
    bool all_removed = true;
    printf("==> Removing %d files for package '%s'...\n", pkg->file_count, pkg->name);

    for (int i = 0; i < pkg->file_count; ++i) {
        if (remove(pkg->files[i]) != 0) {
            perror("remove");
            fprintf(stderr, "Warning: Failed to remove file: %s\n", pkg->files[i]);
            all_removed = false;
        }
    }
    return all_removed;
}

bool remover_remove_package(Database *db, const char *package_name) {
    printf("==> Preparing to remove package '%s'.\n", package_name);
    
    Package *pkg = db_get_package_by_name(db, package_name);
    if (!pkg) {
        fprintf(stderr, "Error: Package '%s' not found in database.\n", package_name);
        return false;
    }

    if (pkg->origin == PKG_ORIGIN_DISCOVERED) {
        fprintf(stderr, "Error: Cannot remove a system-discovered package ('%s').\n", package_name);
        fprintf(stderr, "Use your system's package manager instead.\n");
        free_package(pkg);
        return false;
    }

    if (!delete_files(pkg)) {
        fprintf(stderr, "Warning: Not all files for '%s' could be removed.\n", package_name);
    }
    
    printf("==> Unregistering package '%s' from the database.\n", package_name);
    if (!db_remove_package(db, package_name)) {
        fprintf(stderr, "Error: Failed to unregister package from the database.\n");
        free_package(pkg);
        return false;
    }
    
    free_package(pkg);
    printf("==> Successfully removed package '%s'.\n", package_name);
    return true;
}
