#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

#include "weave/utils/system.h"

#define READ_BUFFER_SIZE 4096

static char* read_from_fd(int fd) {
    size_t capacity = READ_BUFFER_SIZE;
    size_t size = 0;
    char *buffer = malloc(capacity);
    if (!buffer) {
        return NULL;
    }

    ssize_t bytes_read;
    while ((bytes_read = read(fd, buffer + size, capacity - size)) > 0) {
        size += bytes_read;
        if (size == capacity) {
            capacity *= 2;
            char *new_buffer = realloc(buffer, capacity);
            if (!new_buffer) {
                free(buffer);
                return NULL;
            }
            buffer = new_buffer;
        }
    }

    buffer[size] = '\0';
    return buffer;
}

CommandResult run_command(const char *const *argv, const char *cwd) {
    CommandResult result = {0};
    int stdout_pipe[2];
    int stderr_pipe[2];

    if (pipe(stdout_pipe) == -1 || pipe(stderr_pipe) == -1) {
        perror("pipe");
        result.exit_code = -1;
        return result;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        result.exit_code = -1;
        goto cleanup_pipes;
    }

    if (pid == 0) {
        if (cwd && chdir(cwd) != 0) {
            fprintf(stderr, "chdir failed for %s: %s\n", cwd, strerror(errno));
            _exit(126);
        }

        close(stdout_pipe[0]);
        close(stderr_pipe[0]);
        dup2(stdout_pipe[1], STDOUT_FILENO);
        dup2(stderr_pipe[1], STDERR_FILENO);
        close(stdout_pipe[1]);
        close(stderr_pipe[1]);

        execvp(argv[0], (char *const *)argv);
        fprintf(stderr, "execvp failed for %s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }

    close(stdout_pipe[1]);
    close(stderr_pipe[1]);

    result.out = read_from_fd(stdout_pipe[0]);
    result.err = read_from_fd(stderr_pipe[0]);

    int status;
    waitpid(pid, &status, 0);

    if (WIFEXITED(status)) {
        result.exit_code = WEXITSTATUS(status);
    } else {
        result.exit_code = -1;
    }
    
    result.success = (result.exit_code == 0);

cleanup_pipes:
    close(stdout_pipe[0]);
    close(stdout_pipe[1]);
    close(stderr_pipe[0]);
    close(stderr_pipe[1]);

    return result;
}

void free_command_result(CommandResult *result) {
    if (result) {
        free(result->out);
        result->out = NULL;
        free(result->err);
        result->err = NULL;
    }
}
