/*
 * builtins.c — Shell built-in commands
 *
 * Built-ins must run in the shell process itself (not a child) because
 * they change the shell's own state — e.g., cd changes the shell's CWD,
 * exit terminates the shell process, export modifies the shell's env.
 *
 * Built-ins implemented:
 *   cd        Change directory
 *   pwd       Print working directory
 *   exit/quit Exit the shell
 *   help      List all built-ins
 *   history   Show command history
 *   env       Print environment variables
 *   export    Set/update environment variable
 *   unset     Remove environment variable
 *   clear     Clear screen
 *   echo      Print text (handles $VAR expansion)
 */
#include "shell.h"

/* ── Forward declarations ─── */
static int builtin_cd(Command *cmd);
static int builtin_pwd(Command *cmd);
static int builtin_exit(Command *cmd);
static int builtin_help(Command *cmd);
static int builtin_history(Command *cmd);
static int builtin_env(Command *cmd);
static int builtin_export(Command *cmd);
static int builtin_unset(Command *cmd);
static int builtin_clear(Command *cmd);
static int builtin_echo(Command *cmd);

/* ── Built-in table ─────────────────────────────────────────────────── */
typedef struct {
    const char *name;
    int (*func)(Command *);
    const char *desc;
} Builtin;

static const Builtin builtins[] = {
    { "cd",      builtin_cd,      "cd [DIR]              Change current directory" },
    { "pwd",     builtin_pwd,     "pwd                   Print working directory"  },
    { "exit",    builtin_exit,    "exit [CODE]           Exit the shell"           },
    { "quit",    builtin_exit,    "quit                  Exit the shell"           },
    { "help",    builtin_help,    "help                  Show this help"           },
    { "history", builtin_history, "history               Show command history"     },
    { "env",     builtin_env,     "env                   List environment vars"    },
    { "export",  builtin_export,  "export NAME=VALUE     Set environment variable" },
    { "unset",   builtin_unset,   "unset NAME            Remove environment var"   },
    { "clear",   builtin_clear,   "clear                 Clear the terminal"       },
    { "echo",    builtin_echo,    "echo [args...]        Print arguments"          },
    { NULL, NULL, NULL }
};

int is_builtin(const char *cmd) {
    for (int i = 0; builtins[i].name; i++)
        if (strcmp(cmd, builtins[i].name) == 0) return 1;
    return 0;
}

int run_builtin(Command *cmd) {
    for (int i = 0; builtins[i].name; i++)
        if (strcmp(cmd->args[0], builtins[i].name) == 0)
            return builtins[i].func(cmd);
    return -1;
}

/* ── cd ─────────────────────────────────────────────────────────────── */
static int builtin_cd(Command *cmd) {
    const char *dir;

    if (!cmd->args[1] || strcmp(cmd->args[1], "~") == 0) {
        dir = getenv("HOME");
        if (!dir) { fprintf(stderr, "cd: HOME not set\n"); return 1; }
    } else if (strcmp(cmd->args[1], "-") == 0) {
        dir = getenv("OLDPWD");
        if (!dir) { fprintf(stderr, "cd: OLDPWD not set\n"); return 1; }
        printf("%s\n", dir);
    } else {
        dir = cmd->args[1];
    }

    /* Save current dir as OLDPWD */
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd))) setenv("OLDPWD", cwd, 1);

    if (chdir(dir) != 0) {
        perror(dir);
        return 1;
    }

    /* Update PWD env var */
    if (getcwd(cwd, sizeof(cwd))) setenv("PWD", cwd, 1);
    return 0;
}

/* ── pwd ─────────────────────────────────────────-----──────────────── */
static int builtin_pwd(Command *cmd) {
    (void)cmd;
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)))
        printf("%s\n", cwd);
    else
        perror("pwd");
    return 0;
}

/* ── exit ───────────────────────────────────────────────────────────── */
static int builtin_exit(Command *cmd) {
    int code = (cmd->args[1]) ? atoi(cmd->args[1]) : 0;
    history_save();
    printf(COLOR_GREEN "Goodbye!\n" COLOR_RESET);
    exit(code);
}

/* ── help ───────────────────────────────────────────────────────────── */
static int builtin_help(Command *cmd) {
    (void)cmd;
    printf("\n" COLOR_CYAN "  myshell" COLOR_RESET " — Built-in Commands\n");
    printf("  ─────────────────────────────────────────────────\n");
    for (int i = 0; builtins[i].name; i++)
        printf("  " COLOR_GREEN "%-8s" COLOR_RESET "  %s\n",
               builtins[i].name, builtins[i].desc);
    printf("\n  " COLOR_YELLOW "Features:" COLOR_RESET
           "  Pipes (|)  Redirection (< > >>)  Background (&)\n\n");
    return 0;
}

/* ── history ────────────────────────────────────────────────────────── */
static int builtin_history(Command *cmd) {
    (void)cmd;
    history_print();
    return 0;
}

/* ── env ────────────────────────────────────────────────────────────── */
static int builtin_env(Command *cmd) {
    (void)cmd;
    for (char **e = environ; *e; e++)
        printf("%s\n", *e);
    return 0;
}

/* ── export NAME=VALUE ──────────────────────────────────────────────── */
static int builtin_export(Command *cmd) {
    if (!cmd->args[1]) {
        fprintf(stderr, "export: usage: export NAME=VALUE\n");
        return 1;
    }
    char *eq = strchr(cmd->args[1], '=');
    if (!eq) {
        fprintf(stderr, "export: missing '=' — use NAME=VALUE\n");
        return 1;
    }
    *eq = '\0';
    setenv(cmd->args[1], eq + 1, 1);
    *eq = '=';  /* restore original string */
    return 0;
}

/* ── unset NAME ─────────────────────────────────────────────────────── */
static int builtin_unset(Command *cmd) {
    if (!cmd->args[1]) {
        fprintf(stderr, "unset: usage: unset NAME\n");
        return 1;
    }
    unsetenv(cmd->args[1]);
    return 0;
}

/* ── clear ──────────────────────────────────────────────────────────── */
static int builtin_clear(Command *cmd) {
    (void)cmd;
    printf("\033[2J\033[H");
    fflush(stdout);
    return 0;
}

/* ── echo (with $VAR expansion) ─────────────────────────────────────── */
static int builtin_echo(Command *cmd) {
    int newline = 1;
    int start   = 1;

    /* Check for -n flag (no newline) */
    if (cmd->args[1] && strcmp(cmd->args[1], "-n") == 0) {
        newline = 0;
        start   = 2;
    }

    for (int i = start; cmd->args[i]; i++) {
        char *arg = cmd->args[i];
        /* Expand $VAR references */
        if (arg[0] == '$') {
            const char *val = getenv(arg + 1);
            printf("%s", val ? val : "");
        } else {
            printf("%s", arg);
        }
        if (cmd->args[i + 1]) printf(" ");
    }
    if (newline) printf("\n");
    return 0;
}