#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "weave/utils/git.h"
#include "weave/utils/system.h"

static bool directory_exists(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) {
        return false;
    }
    return S_ISDIR(st.st_mode);
}

bool git_ensure_repo_is_current(const char *repo_url, const char *local_path) {
    if (directory_exists(local_path)) {
        printf("Updating Weave recipes repository...\n");
        const char *const pull_argv[] = {"git", "pull", NULL};
        CommandResult result = run_command(pull_argv, local_path);

        if (!result.success) {
            fprintf(stderr, "Warning: Failed to update recipes repository.\n%s\n", result.err);
        }

        free_command_result(&result);
        return true;
    } else {
        printf("Cloning Weave recipes from %s...\n", repo_url);
        const char *const clone_argv[] = {"git", "clone", repo_url, local_path, NULL};
        CommandResult result = run_command(clone_argv, NULL);
        bool success = result.success;

        if (!success) {
            fprintf(stderr, "Error: Failed to clone recipes repository.\n%s\n", result.err);
        } else {
            printf("Successfully cloned recipes repository.\n");
        }
        
        free_command_result(&result);
        return success;
    }
}
