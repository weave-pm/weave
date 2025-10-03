#ifndef WEAVE_UTILS_SYSTEM_H
#define WEAVE_UTILS_SYSTEM_H

#include <stdbool.h>

typedef struct {
    char *out;
    char *err;
    int exit_code;
    bool success;
} CommandResult;

CommandResult run_command(const char *const *argv, const char *cwd);

void free_command_result(CommandResult *result);

#endif // WEAVE_UTILS_SYSTEM_H
