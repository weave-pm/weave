#ifndef WEAVE_UTILS_SYSTEM_H
#define WEAVE_UTILS_SYSTEM_H

#include <stdbool.h>

typedef struct {
    char *out;
    char *err;
    int exit_code;
} CommandResult;

CommandResult system_run(const char* const* argv, const char* cwd);

void system_free_result(CommandResult* result);

#endif // WEAVE_UTILS_SYSTEM_H
