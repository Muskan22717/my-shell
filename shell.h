#ifndef SHELL_H
#define SHELL_H

#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>

/* ─────────────── Constants ─────────────── */
#define SHELL_BUFSIZE    1024
#define MAX_ARGS     64
#define MAX_TOKENS   128
#define MAX_HISTORY  100
#define HISTORY_FILE ".myshell_history"

/* ANSI colors */
#define COLOR_RESET  "\033[0m"
#define COLOR_BLUE   "\033[1;34m"
#define COLOR_GREEN  "\033[1;32m"
#define COLOR_RED    "\033[1;31m"
#define COLOR_YELLOW "\033[1;33m"
#define COLOR_CYAN   "\033[1;36m"

/* ─────────────── Structs ─────────────── */

/*
 * Command: one executable unit
 *   ls -la > out.txt   → args=["ls","-la"], output_file="out.txt"
 */
typedef struct {
    char **args;          /* NULL-terminated argument array */
    int    argc;          /* argument count */
    char  *input_file;    /* < redirect source */
    char  *output_file;   /* > or >> redirect target */
    int    append;        /* 1 if >> , 0 if > */
    int    background;    /* 1 if & suffix */
} Command;

/*
 * Pipeline: one or more Commands chained by |
 *   ls | grep .c | wc -l → 3 commands
 */
typedef struct {
    Command *cmds;
    int      num_cmds;
} Pipeline;

/* ─────────────── Function Declarations ─────────────── */

/* parser.c */
Pipeline *parse_input(char *input);
void      free_pipeline(Pipeline *p);

/* builtins.c */
int is_builtin(const char *cmd);
int run_builtin(Command *cmd);

/* executor.c */
int execute_pipeline(Pipeline *p);

/* history.c */
void history_add(const char *line);
void history_print(void);
void history_load(void);
void history_save(void);

/* utils.c */
char *trim(char *s);
void  print_prompt(void);

extern char **environ;

#endif /* SHELL_H */