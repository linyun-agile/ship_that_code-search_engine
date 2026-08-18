#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_WORD_COUNT 64
#define MAX_DOC_COUNT 32

typedef struct {
    char *word;
    double idf;
} Word;

typedef struct {
    int doc_id;
    double term_frequency[MAX_WORD_COUNT];
    double raw_vector[MAX_WORD_COUNT];
    double normalized_vector[MAX_WORD_COUNT];
    double similarity;
} Doc;

typedef struct {
    double vector[MAX_WORD_COUNT];
    int sorted_vector[MAX_WORD_COUNT];
} Query;

static int global_word_count;
static int global_doc_count;
static Word global_words[MAX_WORD_COUNT];
static Doc global_docs[MAX_DOC_COUNT];
static Query global_query;

static int find_word(const char *word) {
    for (int i = 0; i < global_word_count; i++) {
        if (strcmp(global_words[i].word, word) == 0) return i;
    }
    return -1;
}

static int find_or_add_word(const char *word) {
    int index = find_word(word);
    if (index >= 0) return index;
    if (global_word_count >= MAX_WORD_COUNT) {
        fprintf(stderr, "too many unique words\n");
        exit(EXIT_FAILURE);
    }

    index = global_word_count++;
    global_words[index].word = strdup(word);
    if (global_words[index].word == NULL) {
        perror("strdup");
        exit(EXIT_FAILURE);
    }
    return index;
}

static void add_document(char *content, int doc_id) {
    if (global_doc_count >= MAX_DOC_COUNT) {
        fprintf(stderr, "too many documents\n");
        exit(EXIT_FAILURE);
    }

    Doc *doc = &global_docs[global_doc_count++];
    doc->doc_id = doc_id;
    for (char *word = strtok(content, " "); word != NULL;
         word = strtok(NULL, " ")) {
        int word_index = find_or_add_word(word);

        /* The original code stored term frequency in Word, but later read it
           from Doc. Keep it in Doc so each vector uses the correct document. */
        doc->term_frequency[word_index] += 1.0;
    }
}

static void update_idf(void) {
    for (int word = 0; word < global_word_count; word++) {
        int document_frequency = 0;
        for (int doc = 0; doc < global_doc_count; doc++) {
            if (global_docs[doc].term_frequency[word] > 0.0) {
                document_frequency++;
            }
        }

        /* Do not add 1 to df here: the expected TF-IDF definition is
           log10(N / df), and every indexed word has df >= 1. */
        global_words[word].idf =
            log10((double)global_doc_count / document_frequency);
    }
}

static void normalize(const double *source, double *destination) {
    double squared_norm = 0.0;
    for (int i = 0; i < global_word_count; i++) {
        squared_norm += source[i] * source[i];
    }

    double norm = sqrt(squared_norm);
    for (int i = 0; i < global_word_count; i++) {
        /* Avoid NaN for a query containing only unknown/zero-IDF terms. */
        destination[i] = norm == 0.0 ? 0.0 : source[i] / norm;
    }
}

static void build_document_vectors(void) {
    for (int doc = 0; doc < global_doc_count; doc++) {
        for (int word = 0; word < global_word_count; word++) {
            global_docs[doc].raw_vector[word] =
                global_docs[doc].term_frequency[word] * global_words[word].idf;
        }
        normalize(global_docs[doc].raw_vector,
                  global_docs[doc].normalized_vector);
    }
}

static void score_documents(const double *normalized_query) {
    for (int doc = 0; doc < global_doc_count; doc++) {
        double similarity = 0.0;
        for (int word = 0; word < global_word_count; word++) {
            similarity += normalized_query[word] *
                          global_docs[doc].normalized_vector[word];
        }
        global_docs[doc].similarity = similarity;
    }
}

static int compare_document_similarity(const void *left, const void *right) {
    int left_index = *(const int *)left;
    int right_index = *(const int *)right;
    double left_score = global_docs[left_index].similarity;
    double right_score = global_docs[right_index].similarity;
    if (left_score > right_score) return -1;
    if (left_score < right_score) return 1;
    return global_docs[left_index].doc_id - global_docs[right_index].doc_id;
}

static void print_top_three_documents(void) {
    int sorted_docs[MAX_DOC_COUNT];
    for (int i = 0; i < global_doc_count; i++) sorted_docs[i] = i;
    qsort(sorted_docs, global_doc_count, sizeof(sorted_docs[0]),
          compare_document_similarity);

    int printed = 0;
    for (int i = 0; i < global_doc_count && printed < 3; i++) {
        Doc *doc = &global_docs[sorted_docs[i]];
        if (doc->similarity <= 0.0) continue;

        /* sorted_docs contains array indexes; output requires the DOC id. */
        printf("%d %.4f\n", doc->doc_id, doc->similarity);
        printed++;
    }
}

static void evaluate_query(char *content) {
    memset(&global_query, 0, sizeof(global_query));
    update_idf();
    build_document_vectors();

    for (char *word = strtok(content, " "); word != NULL;
         word = strtok(NULL, " ")) {
        int index = find_word(word);
        if (index >= 0) global_query.vector[index] += global_words[index].idf;
    }

    double normalized_query[MAX_WORD_COUNT] = {0};
    normalize(global_query.vector, normalized_query);
    score_documents(normalized_query);
    print_top_three_documents();
}

static int document_index_from_id(int doc_id) {
    for (int i = 0; i < global_doc_count; i++) {
        if (global_docs[i].doc_id == doc_id) return i;
    }
    return -1;
}

static int parse_document_ids(char **cursor, int *indexes) {
    int count = 0;
    while (**cursor != '\0' && !isspace((unsigned char)**cursor)) {
        char *end = NULL;
        long doc_id = strtol(*cursor, &end, 10);
        if (end == *cursor) break;

        int index = document_index_from_id((int)doc_id);
        if (index >= 0 && count < MAX_DOC_COUNT) indexes[count++] = index;
        *cursor = end;
        if (**cursor == ',') (*cursor)++;
    }
    return count;
}

static void apply_relevance_feedback(const int *relevant_docs,
                                     int relevant_count,
                                     const int *irrelevant_docs,
                                     int irrelevant_count) {
    for (int word = 0; word < global_word_count; word++) {
        double relevant_mean = 0.0;
        double irrelevant_mean = 0.0;
        for (int i = 0; i < relevant_count; i++) {
            relevant_mean += global_docs[relevant_docs[i]].raw_vector[word];
        }
        for (int i = 0; i < irrelevant_count; i++) {
            irrelevant_mean += global_docs[irrelevant_docs[i]].raw_vector[word];
        }
        if (relevant_count > 0) relevant_mean /= relevant_count;
        if (irrelevant_count > 0) irrelevant_mean /= irrelevant_count;

        double updated_weight = global_query.vector[word] +
                                0.75 * relevant_mean -
                                0.15 * irrelevant_mean;

        /* Rocchio subtraction can make weights negative. The exercise expects
           those terms removed from the query, not searched with negative weight. */
        global_query.vector[word] = updated_weight > 0.0 ? updated_weight : 0.0;
    }

    double normalized_query[MAX_WORD_COUNT] = {0};
    normalize(global_query.vector, normalized_query);

    /* The old code printed stale scores calculated before feedback. */
    score_documents(normalized_query);
    print_top_three_documents();
}

static void evaluate_feedback(char *line) {
    int relevant_docs[MAX_DOC_COUNT];
    int irrelevant_docs[MAX_DOC_COUNT];
    int relevant_count = 0;
    int irrelevant_count = 0;

    char *relevant = strstr(line, "relevant=");
    char *irrelevant = strstr(line, "nonrelevant=");
    if (relevant != NULL) {
        relevant += strlen("relevant=");
        relevant_count = parse_document_ids(&relevant, relevant_docs);
    }
    if (irrelevant != NULL) {
        irrelevant += strlen("nonrelevant=");
        irrelevant_count = parse_document_ids(&irrelevant, irrelevant_docs);
    }

    apply_relevance_feedback(relevant_docs, relevant_count,
                             irrelevant_docs, irrelevant_count);
}

static int compare_query_terms(const void *left, const void *right) {
    int left_index = *(const int *)left;
    int right_index = *(const int *)right;
    double left_weight = global_query.vector[left_index];
    double right_weight = global_query.vector[right_index];
    if (left_weight > right_weight) return -1;
    if (left_weight < right_weight) return 1;

    /* Alphabetical tie-breaking makes equal-weight TERMS deterministic. */
    return strcmp(global_words[left_index].word, global_words[right_index].word);
}

static void print_query_terms(int limit) {
    for (int i = 0; i < global_word_count; i++) {
        global_query.sorted_vector[i] = i;
    }
    qsort(global_query.sorted_vector, global_word_count,
          sizeof(global_query.sorted_vector[0]), compare_query_terms);

    if (limit > global_word_count) limit = global_word_count;
    for (int i = 0; i < limit; i++) {
        if (i > 0) putchar(' ');
        printf("%s", global_words[global_query.sorted_vector[i]].word);
    }
    putchar('\n');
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
            int doc_id = (int)strtol(cursor, &cursor, 10);
            while (isspace((unsigned char)*cursor)) cursor++;
            add_document(cursor, doc_id);
            puts("OK");
        } else if (strncmp(line, "QUERY", 5) == 0) {
            char *cursor = line + 5;
            while (isspace((unsigned char)*cursor)) cursor++;
            evaluate_query(cursor);
        } else if (strncmp(line, "FEEDBACK", 8) == 0) {
            char *cursor = line + 8;
            while (isspace((unsigned char)*cursor)) cursor++;
            evaluate_feedback(cursor);
        } else if (strncmp(line, "TERMS", 5) == 0) {
            /* The original condition omitted == 0, so every non-TERMS line
               entered this branch instead. */
            print_query_terms(5);
        }
    }

    for (int i = 0; i < global_word_count; i++) free(global_words[i].word);
    return 0;
}
