/*
 * executor.c — Command execution engine
 *
 * Handles:
 *   1. Single command execution (with I/O redirection, background)
 *   2. Multi-command pipeline:  cmd1 | cmd2 | cmd3
 *
 * Key system calls used:
 *   fork()   — create child process
 *   execvp() — replace child with program
 *   pipe()   — create anonymous pipe (read_fd, write_fd)
 *   dup2()   — redirect stdout/stdin to pipe or file
 *   waitpid()— parent waits for child to finish
 *   open()   — open file for I/O redirection
 */
#include "shell.h"

/* ── setup_redirection ─────────────────────────────────────────────────
 * Called in child process BEFORE execvp().
 * Replaces stdin/stdout with specified files.
 */
static void setup_redirection(Command *cmd) {
    if (cmd->input_file) {
        int fd = open(cmd->input_file, O_RDONLY);
        if (fd < 0) {
            perror(cmd->input_file);
            exit(1);
        }
        dup2(fd, STDIN_FILENO);   /* stdin now reads from file */
        close(fd);
    }

    if (cmd->output_file) {
        int flags = O_WRONLY | O_CREAT |
                    (cmd->append ? O_APPEND : O_TRUNC);
        int fd = open(cmd->output_file, flags, 0644);
        if (fd < 0) {
            perror(cmd->output_file);
            exit(1);
        }
        dup2(fd, STDOUT_FILENO);  /* stdout now writes to file */
        close(fd);
    }
}

/* ── restore_child_signals ─────────────────────────────────────────────
 * Children must reset signal handlers to default so they respond
 * normally to Ctrl-C etc. (shell ignores these for itself).
 */
static void restore_child_signals(void) {
    signal(SIGINT,  SIG_DFL);
    signal(SIGQUIT, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);
}

/* ── execute_single ────────────────────────────────────────────────────
 * Runs a single Command (no pipes).
 * Checks builtins first; otherwise fork+exec.
 */
static int execute_single(Command *cmd) {
    if (!cmd->args[0]) return 0;

    /* Builtins run in the shell process itself */
    if (is_builtin(cmd->args[0]))
        return run_builtin(cmd);

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return -1; }

    if (pid == 0) {
        /* ── Child process ── */
        restore_child_signals();
        setup_redirection(cmd);
        execvp(cmd->args[0], cmd->args);
        /* execvp only returns on error */
        fprintf(stderr, COLOR_RED "myshell: %s: command not found\n" COLOR_RESET,
                cmd->args[0]);
        exit(127);
    }

    /* ── Parent process ── */
    if (cmd->background) {
        printf("[bg] PID %d started\n", pid);
        return 0;              /* don't wait — run in background */
    }

    int status;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

/* ── execute_pipeline ──────────────────────────────────────────────────
 * Runs N commands connected by N-1 pipes.
 *
 * For  cmd1 | cmd2 | cmd3:
 *
 *   pipes[0]: cmd1_stdout → cmd2_stdin
 *   pipes[1]: cmd2_stdout → cmd3_stdin
 *
 *   cmd1: stdin=terminal  stdout=pipes[0][1]
 *   cmd2: stdin=pipes[0][0]  stdout=pipes[1][1]
 *   cmd3: stdin=pipes[1][0]  stdout=terminal
 *
 * The PARENT closes ALL pipe ends after forking all children —
 * this is critical so children see EOF when the previous stage ends.
 */
int execute_pipeline(Pipeline *p) {
    if (!p || p->num_cmds == 0) return 0;

    /* Single command — fast path */
    if (p->num_cmds == 1)
        return execute_single(&p->cmds[0]);

    int  n    = p->num_cmds;
    /* pipes[i] connects cmds[i] → cmds[i+1] */
    int (*pipes)[2] = malloc((n - 1) * sizeof(int[2]));
    pid_t *pids     = malloc(n * sizeof(pid_t));

    if (!pipes || !pids) { perror("malloc"); free(pipes); free(pids); return -1; }

    /* Create all pipes upfront */
    for (int i = 0; i < n - 1; i++) {
        if (pipe(pipes[i]) < 0) {
            perror("pipe");
            free(pipes); free(pids);
            return -1;
        }
    }

    /* Fork one child per command */
    for (int i = 0; i < n; i++) {
        Command *cmd = &p->cmds[i];

        pids[i] = fork();
        if (pids[i] < 0) { perror("fork"); free(pipes); free(pids); return -1; }

        if (pids[i] == 0) {
            /* ── Child i ── */
            restore_child_signals();

            /* Connect stdin to previous pipe's read end */
            if (i > 0) {
                dup2(pipes[i - 1][0], STDIN_FILENO);
            }

            /* Connect stdout to current pipe's write end */
            if (i < n - 1) {
                dup2(pipes[i][1], STDOUT_FILENO);
            }

            /* Close ALL pipe fds in child (we've dup2'd what we need) */
            for (int j = 0; j < n - 1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            /* File redirections (override pipe if explicitly given) */
            setup_redirection(cmd);

            execvp(cmd->args[0], cmd->args);
            fprintf(stderr, COLOR_RED "myshell: %s: command not found\n" COLOR_RESET,
                    cmd->args[0]);
            exit(127);
        }
    }

    /* ── Parent: close ALL pipe fds ─────────────────────────────────
     * CRITICAL: if parent keeps write ends open, reader child will
     * never see EOF and will hang forever.
     */
    for (int i = 0; i < n - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    /* Wait for all children */
    int last_status = 0;
    for (int i = 0; i < n; i++) {
        int status;
        waitpid(pids[i], &status, 0);
        if (i == n - 1)
            last_status = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    }

    free(pipes);
    free(pids);
    return last_status;
}