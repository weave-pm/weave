#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

#include "weave/inspector/inspector.h"
#include "weave/models.h"

static void register_discovered_package(Database *db, const char *binary_name) {
    Package pkg = {0};
    pkg.name = strdup(binary_name);
    pkg.version = strdup("unknown");
    pkg.origin = PKG_ORIGIN_DISCOVERED;
    pkg.install_date = 0;
    pkg.file_count = 1;
    pkg.files = malloc(sizeof(char*));
    
    char path_buffer[1024];
    snprintf(path_buffer, sizeof(path_buffer), "/usr/bin/%s", binary_name);
    pkg.files[0] = strdup(path_buffer);

    if (!db_add_package(db, &pkg)) {
        fprintf(stderr, "Warning: Could not register discovered package '%s'\n", binary_name);
    }

    free(pkg.name);
    free(pkg.version);
    free(pkg.files[0]);
    free(pkg.files);
}

void inspector_scan_system(Database *db) {
    const char *path = "/usr/bin";
    DIR *dir;
    struct dirent *entry;

    printf("==> Scanning system path: %s\n", path);

    if ((dir = opendir(path)) == NULL) {
        perror("opendir");
        return;
    }

    int count = 0;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG || entry->d_type == DT_LNK) {
            char *owner = db_find_owner(db, entry->d_name);
            if (!owner) {
                register_discovered_package(db, entry->d_name);
                count++;
            }
            free(owner);
        }
    }

    closedir(dir);
    printf("==> Scan complete. Discovered and registered %d new packages.\n", count);
}
