#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "weave/cli.h"
#include "weave/core/manager.h"

static void print_usage() {
    fprintf(stderr, "Usage: weave <command> [arguments...]\n\n");
    fprintf(stderr, "Core Commands:\n");
    fprintf(stderr, "  install <package_name>   Install a package from a recipe.\n");
    fprintf(stderr, "  remove <package_name>    Remove a package installed by Weave.\n\n");
    fprintf(stderr, "Query Commands:\n");
    fprintf(stderr, "  list                     List all tracked packages (Weave & discovered).\n");
    fprintf(stderr, "  scan                     Scan the system for un-tracked packages.\n");
    fprintf(stderr, "  owns <file_path>         Find which package owns a file.\n");
    fprintf(stderr, "  info <package_name>      Show detailed information about a package.\n\n");
    fprintf(stderr, "Other Options:\n");
    fprintf(stderr, "  --help, -h               Show this help message.\n");
    fprintf(stderr, "  --version, -v            Show version information.\n");
}

static void print_version() {
    printf("weave 0.2.0-rc1\n");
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
    bool success = false;

    if (strcmp(command, "install") == 0) {
        if (argc < 3) fprintf(stderr, "Error: 'install' command requires a package name.\n");
        else success = weave_manager_install_package(manager, argv[2]);
    } else if (strcmp(command, "remove") == 0) {
        if (argc < 3) fprintf(stderr, "Error: 'remove' command requires a package name.\n");
        else success = weave_manager_remove_package(manager, argv[2]);
    } else if (strcmp(command, "list") == 0) {
        weave_manager_list_packages(manager);
        success = true;
    } else if (strcmp(command, "scan") == 0) {
        weave_manager_scan_system(manager);
        success = true;
    } else if (strcmp(command, "owns") == 0) {
        fprintf(stderr, "Feature not yet fully implemented: owns\n");
    } else if (strcmp(command, "info") == 0) {
        fprintf(stderr, "Feature not yet fully implemented: info\n");
    } else {
        fprintf(stderr, "Error: Unknown command '%s'.\n", command);
        print_usage();
    }
    
    if (success) {
        ret_code = 0;
    }
    
    weave_manager_free(manager);
    return ret_code;
}
