/*
 * utils.c — Helper utilities
 *
 * print_prompt()  — colored prompt showing username@host:~/path$
 * trim()          — strip leading/trailing whitespace in-place
 */
#include "shell.h"

/* ── trim ───────────────────────────────────────────────────────────── */
char *trim(char *s) {
    /* Left-trim */
    while (*s == ' ' || *s == '\t') s++;

    if (!*s) return s;

    /* Right-trim */
    char *end = s + strlen(s) - 1;
    while (end > s && (*end == ' ' || *end == '\t' || *end == '\r'))
        end--;
    *(end + 1) = '\0';
    return s;
}

/* ── print_prompt ───────────────────────────────────────────────────── */
/*
 * Displays:  username@hostname:~/path$ _
 *            (blue path, green $, similar to bash default)
 */
void print_prompt(void) {
    char cwd[PATH_MAX];
    char display[PATH_MAX];

    /* Get current directory */
    if (!getcwd(cwd, sizeof(cwd)))
        strcpy(cwd, "?");

    /* Replace home prefix with ~ */
    const char *home = getenv("HOME");
    if (home && strncmp(cwd, home, strlen(home)) == 0)
        snprintf(display, sizeof(display), "~%s", cwd + strlen(home));
    else
        strcpy(display, cwd);

    /* Get username */
    const char *user = getenv("USER");
    if (!user) user = "user";

    /* Get hostname (short) */
    char host[64] = "localhost";
    gethostname(host, sizeof(host));
    /* Truncate at first '.' for short hostname */
    char *dot = strchr(host, '.');
    if (dot) *dot = '\0';

    /* Print:  user@host:path$ */
    printf(COLOR_GREEN "%s@%s" COLOR_RESET
           ":" COLOR_BLUE "%s" COLOR_RESET
           COLOR_GREEN "$ " COLOR_RESET,
           user, host, display);
    fflush(stdout);
}