#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <string.h>

#include "weave/utils/git.h"
#include "weave/utils/system.h"

static bool path_exists(const char *path) {
    struct stat st;
    return (stat(path, &st) == 0);
}

static bool git_pull(const char* local_path) {
    printf("==> Updating recipes repository...\n");
    const char *const argv[] = {"git", "pull", "--ff-only", "--quiet", NULL};
    CommandResult result = system_run(argv, local_path);
    bool success = (result.exit_code == 0);
    
    if (!success) {
        fprintf(stderr, "Warning: Failed to update recipes repository.\n%s\n", result.err);
    }

    system_free_result(&result);
    return true; 
}

static bool git_clone(const char* repo_url, const char* local_path) {
    printf("==> Cloning recipes repository from %s...\n", repo_url);
    const char *const argv[] = {"git", "clone", "--depth=1", repo_url, local_path, "--quiet", NULL};
    CommandResult result = system_run(argv, NULL);
    bool success = (result.exit_code == 0);

    if (!success) {
        fprintf(stderr, "Error: Failed to clone recipes repository.\n%s\n", result.err);
    }
    
    system_free_result(&result);
    return success;
}

bool git_update_repo(const char* repo_url, const char* local_path) {
    if (path_exists(local_path)) {
        return git_pull(local_path);
    } else {
        return git_clone(repo_url, local_path);
    }
}
