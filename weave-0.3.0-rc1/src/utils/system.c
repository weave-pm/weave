#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

#include "weave/utils/system.h"

#define READ_BUFFER_SIZE 4096

static char* read_from_pipe(int fd) {
    size_t capacity = READ_BUFFER_SIZE;
    size_t size = 0;
    char *buffer = malloc(capacity);
    if (!buffer) return NULL;

    ssize_t bytes_read;
    while ((bytes_read = read(fd, buffer + size, capacity - size)) > 0) {
        size += bytes_read;
        if (size >= capacity -1) {
            capacity *= 2;
            char *new_buffer = realloc(buffer, capacity);
            if (!new_buffer) { free(buffer); return NULL; }
            buffer = new_buffer;
        }
    }
    buffer[size] = '\0';
    return buffer;
}

CommandResult system_run(const char* const* argv, const char* cwd) {
    CommandResult result = { .out = NULL, .err = NULL, .exit_code = -1 };
    int out_pipe[2], err_pipe[2];

    if (pipe(out_pipe) == -1 || pipe(err_pipe) == -1) return result;

    pid_t pid = fork();
    if (pid == -1) {
        close(out_pipe[0]); close(out_pipe[1]);
        close(err_pipe[0]); close(err_pipe[1]);
        return result;
    }

    if (pid == 0) {
        if (cwd && chdir(cwd) != 0) _exit(126);
        
        dup2(out_pipe[1], STDOUT_FILENO);
        dup2(err_pipe[1], STDERR_FILENO);

        close(out_pipe[0]); close(out_pipe[1]);
        close(err_pipe[0]); close(err_pipe[1]);

        execvp(argv[0], (char* const*)argv);
        _exit(127);
    }

    close(out_pipe[1]);
    close(err_pipe[1]);

    result.out = read_from_pipe(out_pipe[0]);
    result.err = read_from_pipe(err_pipe[0]);
    
    close(out_pipe[0]);
    close(err_pipe[0]);

    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) {
        result.exit_code = WEXITSTATUS(status);
    }

    return result;
}

void system_free_result(CommandResult* result) {
    if (result) {
        free(result->out);
        result->out = NULL;
        free(result->err);
        result->err = NULL;
    }
}
