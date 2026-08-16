#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define MAX_WORDS 1024
#define MAX_DOCUMENTS_PER_WORD 10

char *words[MAX_WORDS];
int word_count = 0;
int word_index[MAX_WORDS][MAX_DOCUMENTS_PER_WORD];
int word_index_count[MAX_WORDS];

char* stopwords[] = {"a", "an", "the", "and", "or", "but", "is", "are", "was", "were", "in", "on", "at", "to", "of"};

int is_stopword(char* s){
    int num_stopwords = sizeof(stopwords) / sizeof(stopwords[0]);

    for (int i = 0; i < num_stopwords; i++) {
        if (strcmp(s, stopwords[i]) == 0) {
            return 1; // It's a stopword
        }
    }
    return 0; // Not a stopword
}

void to_lowercase(char *s) {
    for (size_t i = 0; s[i] != '\0'; i++) {
        s[i] = (char)tolower((unsigned char)s[i]);
    }
}

void strip_line(char *s){
    size_t n = strlen(s);
    for (size_t i = 0; i < n; i++) {
        unsigned char character = (unsigned char)s[i];

        if (!isalpha(character) && !isdigit(character)) {
            s[i] = ' ';
        }
    }
}


static char *copy_string(const char *source) {
    size_t size = strlen(source) + 1;
    char *copy = malloc(size);

    if (copy != NULL) {
        memcpy(copy, source, size);
    }
    return copy;
}


static int compare_word_indexes(const void *a, const void *b) {
    int index_a = *(const int *)a;
    int index_b = *(const int *)b;

    return strcmp(words[index_a], words[index_b]);
}
int main(void) {
    char line[4096];
    while (fgets(line, sizeof(line), stdin)) {
        size_t n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) {
            line[--n] = '\0';
        }
        strip_line(line);

        if (strncmp(line, "DOC ", 4) == 0) {
            char *cursor = line + 4;
            char *white_space = strchr(cursor, ' ');

            if (white_space != NULL) {
                *white_space = 0;
                int doc_id = atoi(cursor);
                cursor = white_space + 1;
                char *token = strtok(cursor, " ");

                while (token != NULL) {
                    to_lowercase(token);
                    if (is_stopword(token)) {
                        token = strtok(NULL, " ");
                        continue;
                    }
                    int found = 0;

                    for (int i = 0; i < word_count; i++) {
                        if (strcmp(words[i], token) == 0) {
                            if (word_index_count[i] < MAX_DOCUMENTS_PER_WORD) {
                                word_index[i][word_index_count[i]++] = doc_id;
                            }
                            found = 1;
                            break;
                        }
                    }

                    if (!found && word_count < MAX_WORDS) {
                        words[word_count] = copy_string(token);
                        if (words[word_count] == NULL) {
                            fprintf(stderr, "Could not allocate memory for word\n");
                            break;
                        }
                        word_index[word_count][0] = doc_id;
                        word_index_count[word_count] = 1;
                        word_count++;
                    }
                    token = strtok(NULL, " ");
                }
            }
            printf("OK\n");
        } else if (strcmp(line, "INDEX") == 0) {
            int order[MAX_WORDS];
            for(int i = 0; i < word_count; i++) {
                order[i] = i;
            }
            qsort(order, word_count, sizeof(order[0]), compare_word_indexes);
            for (int i = 0; i < word_count; i++) {
                int out_start = 1;
                printf("%s: ", words[order[i]]);
                for (int j = 0; j < word_index_count[order[i]]; j++) {
                    if(!out_start) printf(",");
                    if(out_start) out_start = 0;
                    printf("%d", word_index[order[i]][j]);
                }
                printf("\n");
            }
        } else if (strncmp(line, "POSTING ", 8) == 0) {
            char *query = line + 8;
            int found = 0;

            for (int i = 0; i < word_count; i++) {
                if (strcmp(words[i], query) == 0) {
                    found = 1;
                    for (int j = 0; j < word_index_count[i]; j++) {
                        if (j > 0) {
                            printf(",");
                        }
                        printf("%d", word_index[i][j]);
                    }
                    break;
                }
            }
            if(found) {printf("\n");}
            if (!found) {
                printf("EMPTY\n");
            }
        }
    }

    for (int i = 0; i < word_count; i++) {
        free(words[i]);
    }
    return 0;
}
