#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_WORD_COUNT 64
#define MAX_DOC_COUNT 64
#define MAX_WORD_LENGTH 255

typedef struct {
    int id;
    int term_freq[MAX_WORD_COUNT];
} Doc;

static char global_words[MAX_WORD_COUNT][MAX_WORD_LENGTH + 1];
static int global_word_count = 0;
static Doc global_docs[MAX_DOC_COUNT];
static int global_doc_count = 0;

static int find_word(const char *word) {
    for (int i = 0; i < global_word_count; i++) {
        if (strcmp(global_words[i], word) == 0) {
            return i;
        }
    }
    return -1;
}

static int find_or_add_word(const char *word) {
    int index = find_word(word);

    if (index >= 0) {
        return index;
    }
    if (global_word_count == MAX_WORD_COUNT) {
        return -1;
    }

    snprintf(global_words[global_word_count],
             sizeof(global_words[global_word_count]), "%s", word);
    return global_word_count++;
}

static void add_doc(char *line) {
    char *cursor = line;
    char *word;
    Doc doc = {0};

    while (isspace((unsigned char)*cursor)) {
        cursor++;
    }
    doc.id = (int)strtol(cursor, &cursor, 10);

    word = strtok(cursor, " \t");
    while (word != NULL) {
        int word_index = find_or_add_word(word);

        if (word_index >= 0) {
            doc.term_freq[word_index]++;
        }
        word = strtok(NULL, " \t");
    }

    if (global_doc_count < MAX_DOC_COUNT) {
        global_docs[global_doc_count++] = doc;
    }
    puts("OK");
}

static int edit_distance(const char *first, const char *second) {
    size_t first_length = strlen(first);
    size_t second_length = strlen(second);
    int distances[first_length + 1][second_length + 1];

    for (size_t i = 0; i <= first_length; i++) {
        distances[i][0] = (int)i;
    }
    for (size_t j = 0; j <= second_length; j++) {
        distances[0][j] = (int)j;
    }
    for (size_t i = 1; i <= first_length; i++) {
        for (size_t j = 1; j <= second_length; j++) {
            int deletion = distances[i - 1][j] + 1;
            int insertion = distances[i][j - 1] + 1;
            int replacement = distances[i - 1][j - 1] +
                              (first[i - 1] != second[j - 1]);
            int minimum = deletion < insertion ? deletion : insertion;

            distances[i][j] = minimum < replacement ? minimum : replacement;
        }
    }
    return distances[first_length][second_length];
}

static const char *get_suggestion(const char *word) {
    for (int i = 0; i < global_word_count; i++) {
        if (edit_distance(global_words[i], word) <= 2) {
            return global_words[i];
        }
    }
    return NULL;
}

static void search(char *line) {
    char *word = line;
    int word_index;
    int found = 0;

    while (isspace((unsigned char)*word)) {
        word++;
    }
    word_index = find_word(word);

    if (word_index >= 0) {
        for (int i = 0; i < global_doc_count; i++) {
            if (global_docs[i].term_freq[word_index] > 0) {
                printf("%s%d", found == 0 ? "" : ",", global_docs[i].id);
                found++;
            }
        }
    }

    if (found > 0) {
        puts("");
        puts("no suggestion");
        return;
    }

    puts("none");
    {
        const char *suggested_word = get_suggestion(word);

        if (suggested_word != NULL) {
            printf("suggest: %s\n", suggested_word);
        } else {
            puts("no suggestion");
        }
    }
}

int main(void) {
    char line[4096];

    while (fgets(line, sizeof(line), stdin) != NULL) {
        size_t length = strcspn(line, "\r\n");

        line[length] = '\0';
        if (strncmp(line, "DOC ", 4) == 0) {
            add_doc(line + 4);
        } else if (strncmp(line, "SEARCH ", 7) == 0) {
            search(line + 7);
        }
    }
    return 0;
}
