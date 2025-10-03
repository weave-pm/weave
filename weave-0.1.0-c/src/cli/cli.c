#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "weave/cli.h"
#include "weave/core/manager.h"

static void print_usage() {
    fprintf(stderr, "Usage: weave <command> [options]\n");
    fprintf(stderr, "Commands:\n");
    fprintf(stderr, "  install <package_name>   Install a package.\n");
    fprintf(stderr, "  remove <package_name>    Remove a package.\n");
    fprintf(stderr, "  list                     List installed packages.\n");
    fprintf(stderr, "  --help                   Show this help message.\n");
    fprintf(stderr, "  --version                Show version information.\n");
}

static void print_version() {
    printf("weave 0.1.0-c\n");
}

int cli_run(int argc, char **argv) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    const char* command = argv[1];

    if (strcmp(command, "--help") == 0 || strcmp(command, "-h") == 0) {
        print_usage();
        return 0;
    }

    if (strcmp(command, "--version") == 0 || strcmp(command, "-v") == 0) {
        print_version();
        return 0;
    }

    WeaveManager* manager = weave_manager_new();
    if (!manager) {
        fprintf(stderr, "Error: Failed to initialize Weave manager.\n");
        return 1;
    }
    
    int ret_code = 1;

    if (strcmp(command, "install") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: 'install' command requires a package name.\n");
            print_usage();
        } else {
            const char* package_name = argv[2];
            if (weave_manager_install_package(manager, package_name)) {
                ret_code = 0;
            }
        }
    } else if (strcmp(command, "remove") == 0) {
        fprintf(stderr, "Feature not implemented: remove\n");
    } else if (strcmp(command, "list") == 0) {
        fprintf(stderr, "Feature not implemented: list\n");
    } else {
        fprintf(stderr, "Error: Unknown command '%s'.\n", command);
        print_usage();
    }
    
    weave_manager_free(manager);
    return ret_code;
}
