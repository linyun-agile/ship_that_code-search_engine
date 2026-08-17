#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DOCS 1024
#define MAX_TOKENS 4096
#define MAX_LINE 4096

typedef struct {
    int id;
    char *tokens[MAX_TOKENS];
    int token_count;
} Document;

static Document docs[MAX_DOCS];
static int doc_count = 0;

static int compare_ints(const void *left, const void *right) {
    int a = *(const int *)left;
    int b = *(const int *)right;
    return (a > b) - (a < b);
}

static char *copy_token(const char *start, int len) {
    char *token = malloc((size_t)len + 1);
    if (!token) {
        exit(1);
    }

    for (int i = 0; i < len; i++) {
        token[i] = (char)tolower((unsigned char)start[i]);
    }
    token[len] = '\0';
    return token;
}

static int tokenize(const char *text, char **tokens, int max_tokens) {
    int count = 0;

    while (*text && count < max_tokens) {
        while (*text && !isalnum((unsigned char)*text)) {
            text++;
        }

        const char *start = text;
        while (*text && isalnum((unsigned char)*text)) {
            text++;
        }

        if (text > start) {
            tokens[count++] = copy_token(start, (int)(text - start));
        }
    }

    return count;
}

static void add_document(const char *line) {
    if (doc_count >= MAX_DOCS) {
        puts("OK");
        return;
    }

    char *end = NULL;
    int id = (int)strtol(line + 3, &end, 10);
    while (*end && isspace((unsigned char)*end)) {
        end++;
    }

    docs[doc_count].id = id;
    docs[doc_count].token_count = tokenize(end, docs[doc_count].tokens, MAX_TOKENS);
    doc_count++;

    puts("OK");
}

static bool document_has_phrase(const Document *doc, char **query, int query_count) {
    if (query_count == 0 || query_count > doc->token_count) {
        return false;
    }

    for (int i = 0; i <= doc->token_count - query_count; i++) {
        int j = 0;
        while (j < query_count && strcmp(doc->tokens[i + j], query[j]) == 0) {
            j++;
        }

        if (j == query_count) {
            return true;
        }
    }

    return false;
}

static void phrase_query(const char *line) {
    const char *query_text = strchr(line, '"');
    char query_buf[MAX_LINE];

    if (query_text) {
        query_text++;
        const char *closing_quote = strchr(query_text, '"');
        size_t len = closing_quote ? (size_t)(closing_quote - query_text) : strlen(query_text);
        if (len >= sizeof(query_buf)) {
            len = sizeof(query_buf) - 1;
        }
        memcpy(query_buf, query_text, len);
        query_buf[len] = '\0';
    } else {
        query_text = line + 6;
        while (*query_text && isspace((unsigned char)*query_text)) {
            query_text++;
        }
        snprintf(query_buf, sizeof(query_buf), "%s", query_text);
    }

    char *query_tokens[MAX_TOKENS];
    int query_count = tokenize(query_buf, query_tokens, MAX_TOKENS);
    int matches[MAX_DOCS];
    int match_count = 0;

    for (int i = 0; i < doc_count; i++) {
        if (document_has_phrase(&docs[i], query_tokens, query_count)) {
            matches[match_count++] = docs[i].id;
        }
    }

    qsort(matches, (size_t)match_count, sizeof(matches[0]), compare_ints);
    for (int i = 0; i < match_count; i++) {
        printf("%s%d", i == 0 ? "" : ",", matches[i]);
    }
    puts(match_count > 0 ? "" : "none");

    for (int i = 0; i < query_count; i++) {
        free(query_tokens[i]);
    }
}

int main(void) {
    char line[MAX_LINE];

    while (fgets(line, sizeof(line), stdin)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }

        if (strncmp(line, "DOC", 3) == 0 && isspace((unsigned char)line[3])) {
            add_document(line);
        } else if (strncmp(line, "PHRASE", 6) == 0) {
            phrase_query(line);
        }
    }

    return 0;
}
