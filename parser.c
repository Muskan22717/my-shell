/*
 * parser.c — Tokenizer + Pipeline parser
 *
 * Steps:
 *   1. tokenize() → breaks raw input into tokens
 *      e.g.  "ls -la | grep .c > out.txt"
 *            → ["ls", "-la", "|", "grep", ".c", ">", "out.txt"]
 *
 *   2. parse_input() → groups tokens into a Pipeline of Commands
 *      Splits on "|" tokens, assigns redirects (<, >, >>) and
 *      background flag (&) to each Command.
 */
#include "shell.h"

/* Internal token list (stack-allocated for speed) */
typedef struct {
    char  buf[SHELL_BUFSIZE * 2]; /* contiguous storage for all token strings */
    char *toks[MAX_TOKENS];
    int   n;                  /* number of tokens */
} TokenList;

/* ── tokenize ──────────────────────────────────────────────────────────
 * Splits `input` into tokens, stored inside `tl`.
 * Handles:
 *   - Whitespace-separated words
 *   - Quoted strings: "hello world" → one token
 *   - Operators: |  <  >  >>  &
 */
static void tokenize(const char *input, TokenList *tl) {
    tl->n = 0;
    char       *dst = tl->buf;
    const char *p   = input;

    while (*p) {
        /* Skip leading whitespace */
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;

        char *start = dst;

        if (*p == '"') {
            /* Quoted string — strip quotes, keep interior */
            p++;
            while (*p && *p != '"') *dst++ = *p++;
            if (*p == '"') p++;        /* skip closing quote */

        } else if (*p == '>' && *(p + 1) == '>') {
            /* Append redirect >> */
            *dst++ = '>'; *dst++ = '>'; p += 2;

        } else if (*p == '>' || *p == '<' || *p == '|' || *p == '&') {
            /* Single-char operator */
            *dst++ = *p++;

        } else {
            /* Regular word: read until whitespace or operator */
            while (*p && *p != ' ' && *p != '\t' &&
                   *p != '>' && *p != '<' &&
                   *p != '|' && *p != '&' && *p != '"')
                *dst++ = *p++;
        }

        *dst++ = '\0';                 /* null-terminate token */

        if (tl->n < MAX_TOKENS)
            tl->toks[tl->n++] = start;
    }
}

/* ── parse_input ───────────────────────────────────────────────────────
 * Converts raw input string → Pipeline*.
 * Returns NULL if input is empty.
 * Caller must free_pipeline() the result.
 */
Pipeline *parse_input(char *input) {
    TokenList tl;
    tokenize(input, &tl);
    if (tl.n == 0) return NULL;

    /* Count pipe-separated commands */
    int num_cmds = 1;
    for (int i = 0; i < tl.n; i++)
        if (strcmp(tl.toks[i], "|") == 0) num_cmds++;

    Pipeline *p  = malloc(sizeof(Pipeline));
    p->cmds      = calloc(num_cmds, sizeof(Command));
    p->num_cmds  = num_cmds;

    /* Initialise first command */
    int ci   = 0;
    Command *cmd = &p->cmds[0];
    cmd->args = calloc(MAX_ARGS, sizeof(char *));
    cmd->argc = 0;

    for (int i = 0; i < tl.n; i++) {
        char *tok = tl.toks[i];

        if (strcmp(tok, "|") == 0) {
            /* Terminate current command, start next */
            cmd->args[cmd->argc] = NULL;
            ci++;
            cmd = &p->cmds[ci];
            cmd->args = calloc(MAX_ARGS, sizeof(char *));
            cmd->argc = 0;

        } else if (strcmp(tok, "<") == 0) {
            if (i + 1 < tl.n) cmd->input_file = tl.toks[++i];

        } else if (strcmp(tok, ">>") == 0) {
            if (i + 1 < tl.n) {
                cmd->output_file = tl.toks[++i];
                cmd->append      = 1;
            }

        } else if (strcmp(tok, ">") == 0) {
            if (i + 1 < tl.n) {
                cmd->output_file = tl.toks[++i];
                cmd->append      = 0;
            }

        } else if (strcmp(tok, "&") == 0) {
            cmd->background = 1;

        } else {
            /* Regular argument */
            if (cmd->argc < MAX_ARGS - 1)
                cmd->args[cmd->argc++] = tok;
        }
    }
    cmd->args[cmd->argc] = NULL;

    return p;
}

/* ── free_pipeline ─────────────────────────────────────────────────── */
void free_pipeline(Pipeline *p) {
    if (!p) return;
    for (int i = 0; i < p->num_cmds; i++)
        free(p->cmds[i].args);
    free(p->cmds);
    free(p);
}