#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "weave/cli.h"
#include "weave/core/manager.h"

static void print_usage() {
    fprintf(stderr, "Usage: weave <command> [arguments...]\n\n");
    fprintf(stderr, "Core Commands:\n");
    fprintf(stderr, "  install <package_name>    Install a package from a recipe.\n");
    fprintf(stderr, "  remove <package_name>     Remove a package installed by Weave.\n\n");
    fprintf(stderr, "Database Commands:\n");
    fprintf(stderr, "  list                      List all tracked packages.\n");
    fprintf(stderr, "  scan                      Scan /usr/bin for untracked binaries.\n\n");
    fprintf(stderr, "Other Options:\n");
    fprintf(stderr, "  -h, --help                Show this help message.\n");
    fprintf(stderr, "  -v, --version             Show version information.\n");
}

static void print_version() {
    printf("weave 0.3.0-rc1\n");
}

static bool check_root() {
    return (geteuid() == 0);
}

int cli_run(int argc, char **argv) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    const char* command = argv[1];

    if (strcmp(command, "-h") == 0 || strcmp(command, "--help") == 0) {
        print_usage();
        return 0;
    }
    if (strcmp(command, "-v") == 0 || strcmp(command, "--version") == 0) {
        print_version();
        return 0;
    }

    if (strcmp(command, "install") == 0 || strcmp(command, "remove") == 0 || strcmp(command, "scan") == 0) {
        if (!check_root()) {
            fprintf(stderr, "Error: '%s' command requires root privileges.\n", command);
            return 1;
        }
    }

    WeaveManager* manager = manager_new();
    if (!manager) {
        fprintf(stderr, "Error: Failed to initialize Weave manager.\n");
        return 1;
    }
    
    bool success = false;
    if (strcmp(command, "install") == 0) {
        if (argc < 3) { fprintf(stderr, "Error: 'install' requires a package name.\n"); }
        else { success = manager_install(manager, argv[2]); }
    } else if (strcmp(command, "remove") == 0) {
        if (argc < 3) { fprintf(stderr, "Error: 'remove' requires a package name.\n"); }
        else { success = manager_remove(manager, argv[2]); }
    } else if (strcmp(command, "list") == 0) {
        manager_list(manager);
        success = true;
    } else if (strcmp(command, "scan") == 0) {
        manager_scan(manager);
        success = true;
    } else {
        fprintf(stderr, "Error: Unknown command '%s'.\n", command);
        print_usage();
    }
    
    manager_free(manager);
    return success ? 0 : 1;
}
