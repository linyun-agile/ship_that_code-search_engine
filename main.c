#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_WORDS 1024
#define MAX_DOCS 16
#define MAX_TOKEN_LENGTH 255

typedef uint32_t DocSet;

typedef struct {
    char *word;
    DocSet documents;
} IndexEntry;

typedef enum {
    TOKEN_END,
    TOKEN_WORD,
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_NOT,
    TOKEN_LEFT_PAREN,
    TOKEN_RIGHT_PAREN,
    TOKEN_INVALID
} TokenType;

typedef struct {
    const char *cursor;
    TokenType type;
    char text[MAX_TOKEN_LENGTH + 1];
    int error;
} Parser;

static IndexEntry index_entries[MAX_WORDS];
static int index_entry_count;
static int document_ids[MAX_DOCS];
static int document_count;

static char *copy_string(const char *source)
{
    size_t length = strlen(source) + 1;
    char *copy = malloc(length);
    if (copy != NULL) {
        memcpy(copy, source, length);
    }
    return copy;
}

static int compare_document_ids(const void *left, const void *right)
{
    int a = *(const int *)left;
    int b = *(const int *)right;
    return (a > b) - (a < b);
}

static int find_document(int document_id)
{
    for (int i = 0; i < document_count; ++i) {
        if (document_ids[i] == document_id) {
            return i;
        }
    }
    return -1;
}

static int add_document(int document_id)
{
    int position = find_document(document_id);
    if (position >= 0) {
        return position;
    }
    if (document_count >= MAX_DOCS) {
        return -1;
    }
    document_ids[document_count] = document_id;
    return document_count++;
}

static int find_word(const char *word)
{
    for (int i = 0; i < index_entry_count; ++i) {
        if (strcmp(index_entries[i].word, word) == 0) {
            return i;
        }
    }
    return -1;
}

static void index_word(const char *word, int document_position)
{
    int position = find_word(word);
    if (position < 0) {
        if (index_entry_count >= MAX_WORDS) {
            return;
        }
        position = index_entry_count++;
        index_entries[position].word = copy_string(word);
        index_entries[position].documents = 0;
        if (index_entries[position].word == NULL) {
            --index_entry_count;
            return;
        }
    }
    index_entries[position].documents |= (DocSet)1u << document_position;
}

static void index_document_text(const char *text, int document_position)
{
    char word[MAX_TOKEN_LENGTH + 1];

    while (*text != '\0') {
        while (*text != '\0' && !isalnum((unsigned char)*text)) {
            ++text;
        }

        size_t length = 0;
        while (isalnum((unsigned char)*text)) {
            if (length < MAX_TOKEN_LENGTH) {
                word[length++] = (char)tolower((unsigned char)*text);
            }
            ++text;
        }

        /* The course tokenizer discards one-character tokens. */
        if (length > 1) {
            word[length] = '\0';
            index_word(word, document_position);
        }
    }
}

static DocSet all_documents(void)
{
    if (document_count == 0) {
        return 0;
    }
    return ((DocSet)1u << document_count) - 1u;
}

static DocSet documents_for_word(const char *word)
{
    int position = find_word(word);
    return position < 0 ? 0 : index_entries[position].documents;
}

static void next_token(Parser *parser)
{
    while (isspace((unsigned char)*parser->cursor)) {
        ++parser->cursor;
    }

    if (*parser->cursor == '\0') {
        parser->type = TOKEN_END;
        return;
    }
    if (*parser->cursor == '(') {
        parser->type = TOKEN_LEFT_PAREN;
        ++parser->cursor;
        return;
    }
    if (*parser->cursor == ')') {
        parser->type = TOKEN_RIGHT_PAREN;
        ++parser->cursor;
        return;
    }
    if (!isalnum((unsigned char)*parser->cursor)) {
        parser->type = TOKEN_INVALID;
        ++parser->cursor;
        return;
    }

    size_t length = 0;
    while (isalnum((unsigned char)*parser->cursor)) {
        if (length < MAX_TOKEN_LENGTH) {
            parser->text[length++] =
                (char)tolower((unsigned char)*parser->cursor);
        }
        ++parser->cursor;
    }
    parser->text[length] = '\0';

    if (strcmp(parser->text, "and") == 0) {
        parser->type = TOKEN_AND;
    } else if (strcmp(parser->text, "or") == 0) {
        parser->type = TOKEN_OR;
    } else if (strcmp(parser->text, "not") == 0) {
        parser->type = TOKEN_NOT;
    } else {
        parser->type = TOKEN_WORD;
    }
}

static DocSet parse_or_expression(Parser *parser);

static DocSet parse_primary(Parser *parser)
{
    if (parser->type == TOKEN_WORD) {
        DocSet result = documents_for_word(parser->text);
        next_token(parser);
        return result;
    }

    if (parser->type == TOKEN_LEFT_PAREN) {
        next_token(parser);
        DocSet result = parse_or_expression(parser);
        if (parser->type != TOKEN_RIGHT_PAREN) {
            parser->error = 1;
            return 0;
        }
        next_token(parser);
        return result;
    }

    parser->error = 1;
    return 0;
}

static DocSet parse_not_expression(Parser *parser)
{
    if (parser->type == TOKEN_NOT) {
        next_token(parser);
        return all_documents() & ~parse_not_expression(parser);
    }
    return parse_primary(parser);
}

static DocSet parse_and_expression(Parser *parser)
{
    DocSet result = parse_not_expression(parser);
    while (!parser->error && parser->type == TOKEN_AND) {
        next_token(parser);
        result &= parse_not_expression(parser);
    }
    return result;
}

static DocSet parse_or_expression(Parser *parser)
{
    DocSet result = parse_and_expression(parser);
    while (!parser->error && parser->type == TOKEN_OR) {
        next_token(parser);
        result |= parse_and_expression(parser);
    }
    return result;
}

static DocSet evaluate_query(const char *query, int *valid)
{
    Parser parser = {query, TOKEN_END, "", 0};
    next_token(&parser);
    DocSet result = parse_or_expression(&parser);
    if (parser.type != TOKEN_END) {
        parser.error = 1;
    }
    *valid = !parser.error;
    return parser.error ? 0 : result;
}

static void print_results(DocSet results)
{
    int matches[MAX_DOCS];
    int match_count = 0;

    for (int i = 0; i < document_count; ++i) {
        if ((results & ((DocSet)1u << i)) != 0) {
            matches[match_count++] = document_ids[i];
        }
    }

    if (match_count == 0) {
        puts("none");
        return;
    }

    qsort(matches, (size_t)match_count, sizeof(matches[0]),
          compare_document_ids);
    for (int i = 0; i < match_count; ++i) {
        printf("%s%d", i == 0 ? "" : ",", matches[i]);
    }
    putchar('\n');
}

int main(void)
{
    char line[4096];

    while (fgets(line, sizeof(line), stdin) != NULL) {
        size_t length = strlen(line);
        while (length > 0 &&
               (line[length - 1] == '\n' || line[length - 1] == '\r')) {
            line[--length] = '\0';
        }

        if (strncmp(line, "DOC ", 4) == 0) {
            char *text;
            long document_id = strtol(line + 4, &text, 10);
            while (isspace((unsigned char)*text)) {
                ++text;
            }
            int position = add_document((int)document_id);
            if (position >= 0) {
                index_document_text(text, position);
                puts("OK");
            }
        } else if (strncmp(line, "QUERY ", 6) == 0) {
            int valid;
            DocSet results = evaluate_query(line + 6, &valid);
            print_results(valid ? results : 0);
        }
    }

    for (int i = 0; i < index_entry_count; ++i) {
        free(index_entries[i].word);
    }
    return 0;
}
