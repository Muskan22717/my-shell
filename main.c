/*
 * main.c — Shell entry point & REPL (Read-Eval-Print Loop)
 *
 * Flow:
 *   1. Setup signal handlers
 *   2. Load history from file
 *   3. Loop: print prompt → read input → parse → execute
 *   4. On exit: save history
 */
#include "shell.h"

int main(void) {
    char input[SHELL_BUFSIZE];

    /* ── Signal Setup ──────────────────────────────────────────
     * The shell itself ignores Ctrl-C (SIGINT), Ctrl-\ (SIGQUIT),
     * and Ctrl-Z (SIGTSTP). Child processes restore defaults
     * (done in executor.c before exec).
     * SIGCHLD default lets background children be reaped.
     */
    signal(SIGINT,  SIG_IGN);
    signal(SIGQUIT, SIG_IGN);
    signal(SIGTSTP, SIG_IGN);
    signal(SIGCHLD, SIG_DFL);

    /* Load command history from ~/.myshell_history */
    history_load();

    printf(COLOR_CYAN
           "\n  ╔══════════════════════════╗\n"
           "  ║   myshell  v1.0          ║\n"
           "  ║   type 'help' to start   ║\n"
           "  ╚══════════════════════════╝\n"
           COLOR_RESET "\n");

    /* ── REPL ──────────────────────────────────────────────── */
    while (1) {
        print_prompt();

        /* fgets returns NULL on EOF (Ctrl-D) */
        if (!fgets(input, SHELL_BUFSIZE, stdin)) {
            printf("\n");
            break;
        }

        /* Strip trailing newline */
        input[strcspn(input, "\n")] = '\0';

        char *line = trim(input);
        if (!*line) continue;          /* skip blank lines */

        history_add(line);             /* save to history */

        Pipeline *p = parse_input(line);
        if (!p) continue;

        execute_pipeline(p);
        free_pipeline(p);
    }

    history_save();
    printf(COLOR_GREEN "Goodbye!\n" COLOR_RESET);
    return 0;
}