#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "weave/core/builder.h"
#include "weave/utils/system.h"

static bool ensure_directory_exists(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
        return true;
    }
    if (mkdir(path, 0755) != 0) {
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
        if (!argv[(*argc) - 1]) { free(copy); free(argv); return NULL; }
        token = strtok(NULL, " \t\n");
    }
    free(copy);
    
    *argc += 1;
    argv = realloc(argv, (*argc) * sizeof(char *));
    if (!argv) return NULL;
    argv[(*argc) - 1] = NULL;
    return argv;
}

static void free_argv(char **argv, int argc) {
    if (!argv) return;
    for (int i = 0; i < argc - 1; i++) {
        free(argv[i]);
    }
    free(argv);
}

bool builder_build_package(Recipe *recipe, const char *source_dir) {
    char build_dir[2048];
    const char *work_dir;

    if (recipe->build.out_of_source) {
        snprintf(build_dir, sizeof(build_dir), "%s-build", source_dir);
        if (!ensure_directory_exists(build_dir)) {
            return false;
        }
        work_dir = build_dir;
        printf("==> Performing out-of-source build in: %s\n", work_dir);
    } else {
        work_dir = source_dir;
        printf("==> Performing in-source build.\n");
    }
    
    printf("==> Starting build for %s %s\n", recipe->info.name, recipe->info.version);
    
    for (int i = 0; i < recipe->build.step_count; i++) {
        int argc;
        char **argv = split_command(recipe->build.steps[i].command, &argc);
        if (!argv) {
            fprintf(stderr, "Error: Failed to allocate memory for command arguments.\n");
            return false;
        }

        printf("==> Executing build step %d/%d: %s\n", i + 1, recipe->build.step_count, recipe->build.steps[i].command);

        CommandResult result = run_command((const char *const *)argv, work_dir);

        if (result.out && strlen(result.out) > 0) {
            fputs(result.out, stdout);
        }
        if (result.err && strlen(result.err) > 0) {
            fputs(result.err, stderr);
        }

        free_argv(argv, argc);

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
