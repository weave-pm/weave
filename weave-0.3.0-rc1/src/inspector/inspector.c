#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

#include "weave/inspector/inspector.h"
#include "weave/receipt/receipt.h"
#include "weave/models.h"

static void register_discovered_file(const char *file_path) {
    char *last_slash = strrchr(file_path, '/');
    const char *file_name = last_slash ? last_slash + 1 : file_path;
    
    if (receipt_exists(file_name)) {
        return;
    }

    Package pkg = {0};
    pkg.name = strdup(file_name);
    pkg.version = strdup("discovered");
    pkg.origin = PKG_ORIGIN_DISCOVERED;
    pkg.install_date = 0;
    pkg.file_count = 1;
    pkg.files = malloc(sizeof(char*));
    if (!pkg.files) {
        free(pkg.name);
        free(pkg.version);
        return;
    }
    
    pkg.files[0] = strdup(file_path);

    receipt_save(&pkg);

    free(pkg.name);
    free(pkg.version);
    free(pkg.files[0]);
    free(pkg.files);
}

static void scan_directory(const char* path) {
    DIR *dir;
    struct dirent *entry;

    if ((dir = opendir(path)) == NULL) {
        return;
    }
    
    char full_path[4096];
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG || entry->d_type == DT_LNK) {
            snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
            register_discovered_file(full_path);
        }
    }
    closedir(dir);
}


void inspector_run_scan(void) {
    const char *paths_to_scan[] = {
        "/bin",
        "/usr/bin",
        "/sbin",
        "/usr/sbin"
    };
    int num_paths = sizeof(paths_to_scan) / sizeof(paths_to_scan[0]);

    printf("==> Scanning system for untracked binaries...\n");
    for(int i = 0; i < num_paths; ++i) {
        printf(" -> Scanning %s\n", paths_to_scan[i]);
        scan_directory(paths_to_scan[i]);
    }
    printf("==> Scan complete.\n");
}
