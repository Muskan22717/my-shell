/*
 * history.c — Command history (in-memory + persistent file)
 *
 * - Keeps last MAX_HISTORY commands in memory
 * - Persists to ~/.myshell_history on exit, loads on startup
 * - Skips duplicate consecutive entries
 */
#include "shell.h"

static char *history[MAX_HISTORY];
static int   history_count = 0;

/* ── history_add ────────────────────────────────────────────────────── */
void history_add(const char *line) {
    if (!line || !*line) return;

    /* Skip duplicate of last entry */
    if (history_count > 0 &&
        strcmp(history[history_count - 1], line) == 0)
        return;

    if (history_count < MAX_HISTORY) {
        history[history_count++] = strdup(line);
    } else {
        /* Ring: discard oldest, shift left, add to end */
        free(history[0]);
        memmove(history, history + 1, (MAX_HISTORY - 1) * sizeof(char *));
        history[MAX_HISTORY - 1] = strdup(line);
    }
}

/* ── history_print ──────────────────────────────────────────────────── */
void history_print(void) {
    if (history_count == 0) {
        printf("  (no history)\n");
        return;
    }
    for (int i = 0; i < history_count; i++)
        printf("  " COLOR_YELLOW "%3d" COLOR_RESET "  %s\n",
               i + 1, history[i]);
}

/* ── history_load ───────────────────────────────────────────────────── */
void history_load(void) {
    const char *home = getenv("HOME");
    if (!home) return;

    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s", home, HISTORY_FILE);

    FILE *f = fopen(path, "r");
    if (!f) return;   /* first run — file doesn't exist yet */

    char line[SHELL_BUFSIZE];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = '\0';
        if (*line) history_add(line);
    }
    fclose(f);
}

/* ── history_save ───────────────────────────────────────────────────── */
void history_save(void) {
    const char *home = getenv("HOME");
    if (!home) return;

    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s", home, HISTORY_FILE);

    FILE *f = fopen(path, "w");
    if (!f) return;

    /* Save last 50 entries */
    int start = (history_count > 50) ? history_count - 50 : 0;
    for (int i = start; i < history_count; i++)
        fprintf(f, "%s\n", history[i]);

    fclose(f);
}