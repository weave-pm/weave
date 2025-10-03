#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>

#include "weave/core/builder.h"
#include "weave/utils/system.h"

static bool ensure_directory_exists(const char *path) {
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

static char** split_command(const char *command_str, int *argc) {
    char **argv = NULL;
    *argc = 0;
    char *copy = strdup(command_str);
    if (!copy) return NULL;
    char *token = strtok(copy, " \t\n");
    while (token) {
        (*argc)++;
        argv = realloc(argv, (*argc) * sizeof(char *));
        if (!argv) { free(copy); return NULL; }
        argv[(*argc) - 1] = strdup(token);
        token = strtok(NULL, " \t\n");
    }
    free(copy);
    (*argc)++;
    argv = realloc(argv, (*argc) * sizeof(char *));
    if (!argv) return NULL;
    argv[(*argc) - 1] = NULL;
    return argv;
}

static void free_argv(char **argv, int argc) {
    if (!argv) return;
    for (int i = 0; i < argc - 1; i++) free(argv[i]);
    free(argv);
}

char* builder_prepare_build_directory(const Recipe* recipe, const char *source_dir) {
    if (recipe->build.out_of_source) {
        size_t len = strlen(source_dir) + 7;
        char *build_dir = malloc(len);
        if (build_dir) {
            snprintf(build_dir, len, "%s-build", source_dir);
            ensure_directory_exists(build_dir);
        }
        return build_dir;
    }
    return strdup(source_dir);
}

bool builder_run(const Recipe* recipe, const char *source_dir, const char* work_dir) {
    printf("==> Starting build for %s %s\n", recipe->info.name, recipe->info.version);
    
    for (int i = 0; i < recipe->build.step_count; i++) {
        char *command = strdup(recipe->build.steps[i].command);
        if (strstr(command, "..")) {
            char temp_cmd[4096];
            snprintf(temp_cmd, sizeof(temp_cmd), "cmake %s", source_dir);
            free(command);
            command = strdup(temp_cmd);
        }

        int argc;
        char **argv = split_command(command, &argc);
        if (!argv) {
            fprintf(stderr, "Error: Failed to allocate memory for command arguments.\n");
            free(command);
            return false;
        }

        printf("==> Executing build step: %s\n", command);
        
        CommandResult result = run_command((const char *const *)argv, work_dir);
        if (result.out && strlen(result.out) > 0) fputs(result.out, stdout);
        if (result.err && strlen(result.err) > 0) fputs(result.err, stderr);
        
        free_argv(argv, argc);
        free(command);

        if (!result.success) {
            fprintf(stderr, "Error: Build step failed with exit code %d.\n", result.exit_code);
            free_command_result(&result);
            return false;
        }
        free_command_result(&result);
    }

    printf("==> Build for %s completed successfully.\n", recipe->info.name);
    return true;
}
