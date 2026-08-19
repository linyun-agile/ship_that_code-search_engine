#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DOC_COUNT 64
#define MAX_WORD_COUNT 1024
#define MAX_TOKENS_PER_FIELD 64
#define TITLE_BOOST 3.0
#define K1 1.2
#define B 0.75

typedef struct {
    int id;
    int title_length;
    int content_length;
    int title_frequency[MAX_WORD_COUNT];
    int content_frequency[MAX_WORD_COUNT];
} Document;

typedef struct {
    char *text;
} Word;

typedef struct {
    int document_index;
    double score;
} RankedDocument;

static Document documents[MAX_DOC_COUNT];
static Word words[MAX_WORD_COUNT];
static int document_count;
static int word_count;

static int is_stop_word(const char *word) {
    static const char *stop_words[] = {
        "a", "an", "and", "are", "as", "at", "be", "but", "by",
        "for", "from", "in", "is", "it", "of", "on", "or", "that",
        "the", "to", "was", "were", "will", "with"
    };

    for (size_t i = 0; i < sizeof(stop_words) / sizeof(stop_words[0]); i++) {
        if (strcmp(word, stop_words[i]) == 0) return 1;
    }
    return 0;
}

static char *copy_string(const char *source) {
    size_t length = strlen(source) + 1;
    char *copy = malloc(length);
    if (copy == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    memcpy(copy, source, length);
    return copy;
}

static int find_word(const char *text) {
    for (int i = 0; i < word_count; i++) {
        if (strcmp(words[i].text, text) == 0) return i;
    }
    return -1;
}

static int find_or_add_word(const char *text) {
    int index = find_word(text);
    if (index >= 0) return index;
    if (word_count >= MAX_WORD_COUNT) {
        fprintf(stderr, "too many unique words\n");
        exit(EXIT_FAILURE);
    }

    words[word_count].text = copy_string(text);
    return word_count++;
}

static int tokenize(char *text, char **tokens, int max_tokens) {
    int count = 0;
    for (char *token = strtok(text, " \t\r\n"); token != NULL;
         token = strtok(NULL, " \t\r\n")) {
        for (char *character = token; *character != '\0'; character++) {
            *character = (char)tolower((unsigned char)*character);
        }
        if (!is_stop_word(token) && count < max_tokens) tokens[count++] = token;
    }
    return count;
}

static void index_field(char *text, int *frequency, int *field_length) {
    char *tokens[MAX_TOKENS_PER_FIELD];
    *field_length = tokenize(text, tokens, MAX_TOKENS_PER_FIELD);

    for (int i = 0; i < *field_length; i++) {
        frequency[find_or_add_word(tokens[i])]++;
    }
}

static void add_document(char *text, int id) {
    if (document_count >= MAX_DOC_COUNT) return;

    Document *document = &documents[document_count];
    document->id = id;

    /*
     * The input has two separate fields: "DOC id | title | content".
     * Splitting with strtok() here and then tokenizing with strtok() again
     * would overwrite strtok's shared state, causing the content to be lost.
     */
    char *first_pipe = strchr(text, '|');
    if (first_pipe == NULL) return;
    char *second_pipe = strchr(first_pipe + 1, '|');
    if (second_pipe == NULL) return;
    *first_pipe = '\0';
    *second_pipe = '\0';

    index_field(first_pipe + 1, document->title_frequency,
                &document->title_length);
    index_field(second_pipe + 1, document->content_frequency,
                &document->content_length);
    document_count++;
}

static double average_field_length(int title_field) {
    double total = 0.0;
    for (int i = 0; i < document_count; i++) {
        total += title_field ? documents[i].title_length
                             : documents[i].content_length;
    }
    return document_count == 0 ? 0.0 : total / document_count;
}

static double idf_for_field(int word_index, int title_field) {
    int document_frequency = 0;
    for (int i = 0; i < document_count; i++) {
        int frequency = title_field ? documents[i].title_frequency[word_index]
                                    : documents[i].content_frequency[word_index];
        if (frequency > 0) document_frequency++;
    }

    if (document_frequency == 0) return 0.0;
    return log((document_count - document_frequency + 0.5) /
               (document_frequency + 0.5) + 1.0);
}

static double score_field(const Document *document, char **query_tokens,
                          int query_count, int title_field) {
    double average_length = average_field_length(title_field);
    int field_length = title_field ? document->title_length
                                   : document->content_length;
    const int *frequency = title_field ? document->title_frequency
                                       : document->content_frequency;
    double score = 0.0;

    if (average_length == 0.0) return 0.0;
    for (int i = 0; i < query_count; i++) {
        int word_index = find_word(query_tokens[i]);
        if (word_index < 0 || frequency[word_index] == 0) continue;

        double term_frequency = frequency[word_index];
        double normalized_tf =
            term_frequency * (K1 + 1.0) /
            (term_frequency + K1 *
             (1.0 - B + B * field_length / average_length));
        score += idf_for_field(word_index, title_field) * normalized_tf;
    }
    return score;
}

static int compare_ranked_documents(const void *left, const void *right) {
    const RankedDocument *a = left;
    const RankedDocument *b = right;
    if (a->score > b->score) return -1;
    if (a->score < b->score) return 1;
    return documents[a->document_index].id - documents[b->document_index].id;
}

static void rank_documents(char *query) {
    char *query_tokens[MAX_TOKENS_PER_FIELD];
    int query_count = tokenize(query, query_tokens, MAX_TOKENS_PER_FIELD);
    RankedDocument ranked[MAX_DOC_COUNT];

    for (int i = 0; i < document_count; i++) {
        ranked[i].document_index = i;
        ranked[i].score =
            TITLE_BOOST * score_field(&documents[i], query_tokens, query_count, 1) +
            score_field(&documents[i], query_tokens, query_count, 0);
    }

    qsort(ranked, document_count, sizeof(ranked[0]), compare_ranked_documents);
    for (int i = 0; i < document_count; i++) {
        if (ranked[i].score > 0.0) {
            printf("%d %.4f\n", documents[ranked[i].document_index].id,
                   ranked[i].score);
        }
    }
}

int main(void) {
    char line[4096];
    while (fgets(line, sizeof(line), stdin) != NULL) {
        size_t length = strlen(line);
        while (length > 0 &&
               (line[length - 1] == '\n' || line[length - 1] == '\r')) {
            line[--length] = '\0';
        }

        if (strncmp(line, "DOC", 3) == 0) {
            char *cursor = line + 3;
            while (isspace((unsigned char)*cursor)) cursor++;
            int id = (int)strtol(cursor, &cursor, 10);
            add_document(cursor, id);
            puts("OK");
        } else if (strncmp(line, "RANK", 4) == 0) {
            char *cursor = line + 4;
            while (isspace((unsigned char)*cursor)) cursor++;
            rank_documents(cursor);
        }
    }

    for (int i = 0; i < word_count; i++) free(words[i].text);
    return 0;
}
