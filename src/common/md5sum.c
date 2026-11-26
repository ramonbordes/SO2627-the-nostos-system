#define _GNU_SOURCE
#include <sys/types.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "md5sum.h"

char *MD5SUM_calcula_md5(char *path) {
    int pipe_fd[2];
    if (pipe(pipe_fd) < 0) return NULL;

    pid_t pid = fork();
    if (pid < 0) {
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        return NULL;
    }
    if (pid == 0) {
        close(pipe_fd[0]);
        dup2(pipe_fd[1], STDOUT_FILENO);
        close(pipe_fd[1]);
        execlp("md5sum", "md5sum", path, NULL);
        exit(1);
    }

    close(pipe_fd[1]);
    char md5[33];
    int total = 0;
    while (total < 32) {
        int read_bytes = read(pipe_fd[0], md5 + total, 32 - total);
        if (read_bytes <= 0) break;
        total += read_bytes;
    }
    close(pipe_fd[0]);
    waitpid(pid, NULL, 0);

    if (total != 32) return NULL;
    md5[32] = '\0';
    return strdup(md5);
}
