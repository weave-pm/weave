#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>

#include "weave/core/builder.h"
#include "weave/utils/system.h"

static bool ensure_dir(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) return true;
    if (mkdir(path, 0755) != 0 && errno != EEXIST) return false;
    return true;
}

char* builder_prepare_workdir(const Recipe* recipe, const char* source_dir) {
    if (recipe->build.out_of_source) {
        size_t len = strlen(source_dir) + 8;
        char *work_dir = malloc(len);
        if (work_dir) {
            snprintf(work_dir, len, "%s-build", source_dir);
            ensure_dir(work_dir);
            printf("==> Performing out-of-source build in: %s\n", work_dir);
        }
        return work_dir;
    }
    printf("==> Performing in-source build.\n");
    return strdup(source_dir);
}

bool builder_run(const Recipe* recipe, const char* source_dir, const char* work_dir, const char* install_prefix) {
    printf("==> Starting build for %s %s\n", recipe->info.name, recipe->info.version);
    
    for (int i = 0; i < recipe->build.step_count; i++) {
        char full_command[4096];
        const char* current_step = recipe->build.steps[i].command;

        if (strncmp(current_step, "cmake", 5) == 0) {
            // Build the cmake command correctly from scratch
            snprintf(full_command, sizeof(full_command), "cmake -DCMAKE_INSTALL_PREFIX=%s %s",
                     install_prefix, source_dir);
        } else {
            // For other commands like 'make', use them as is
            strncpy(full_command, current_step, sizeof(full_command) - 1);
            full_command[sizeof(full_command) - 1] = '\0';
        }

        printf("==> Executing build step: %s\n", full_command);
        const char *const argv[] = {"/bin/sh", "-c", full_command, NULL};
        
        CommandResult result = system_run(argv, work_dir);
        if (result.out && strlen(result.out) > 0) fputs(result.out, stdout);
        if (result.err && strlen(result.err) > 0) fputs(result.err, stderr);

        bool success = (result.exit_code == 0);
        system_free_result(&result);

        if (!success) {
            fprintf(stderr, "Error: Build step failed.\n");
            return false;
        }
    }

    printf("==> Build successful.\n");
    return true;
}
