#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <math.h>

#define MAX_DOC_LEN 64
#define MAX_DOC_COUNT 64

typedef struct{
    char* content[MAX_DOC_LEN];
    int doc_len;
    int doc_id;
} Doc;

int global_doc_count = 0;
Doc global_docs[MAX_DOC_COUNT];

typedef struct{
    int doc_id;
    double score;
} RankedDoc;

RankedDoc global_ranked_docs[MAX_DOC_COUNT];


void tokenize(char** buf, int* buf_len, char* raw_str){
    char* word = strtok(raw_str, " ");
    while(word){
        buf[(*buf_len)++] = strdup(word);
        word = strtok(NULL, " ");
    }
}

void add_doc(char* doc, int doc_id){
    Doc* d = &global_docs[global_doc_count];
    d->doc_id = doc_id;
    d->doc_len = 0;
    
    char* word = strtok(doc, " ");
    while(word){
        d->content[d->doc_len++] = strdup(word);
        word = strtok(NULL, " ");
    }
    global_doc_count++;
}

int tf(int doc_idx, char* word){
    int sum = 0;
    for(int i = 0; i < global_docs[doc_idx].doc_len; i++){
        if(strcmp(global_docs[doc_idx].content[i], word) == 0){
            sum += 1;
        }
    }
    return sum;
}

int contains_word(int doc_id, char* word){
    for(int i = 0; i < global_docs[doc_id].doc_len; i++){
        if(strcmp(global_docs[doc_id].content[i], word) == 0) return 1;
    }
    return 0;
}

double idf(char* word){
    int sum = 0;
    for(int i = 0 ; i < global_doc_count; i++){
        if(contains_word(i, word)) sum++;
    }
    if (sum == 0) return 0.0;
    return log((double)global_doc_count / sum);
}


int compare_ranked_docs(const void* a, const void* b){
    RankedDoc* r1 = (RankedDoc*)a;
    RankedDoc* r2 = (RankedDoc*)b;
    if (r1->score > r2->score) return -1;
    if (r1->score < r2->score) return 1;
    return r1->doc_id - r2->doc_id;
}

void evaluate(char* query){
    
    char* query_words[MAX_DOC_LEN];
    int query_words_len = 0;
    tokenize(query_words, &query_words_len, query);
    for(int i = 0; i < global_doc_count; i++){
        double sum_score = 0;
        for(int j = 0 ; j < query_words_len; j++){
            sum_score += tf(i, query_words[j]) * idf(query_words[j]);
        }
        global_ranked_docs[i].doc_id = global_docs[i].doc_id;
        global_ranked_docs[i].score = sum_score;
    }

    qsort(global_ranked_docs, global_doc_count, sizeof(RankedDoc), compare_ranked_docs);

    for(int i = 0; i < global_doc_count; i++){
        if (global_ranked_docs[i].score > 0) {
            printf("%d %.4f\n", global_ranked_docs[i].doc_id, global_ranked_docs[i].score);
        }
    }
    

}

int main(void) {
    char line[4096];
    while (fgets(line, sizeof(line), stdin)) {
        size_t n = strlen(line);
        while (n > 0 && (line[n-1]=='\n'||line[n-1]=='\r')) line[--n] = 0;
        /* TODO: implement */
        if(strncmp(line, "DOC", 3) == 0){
            char* cursor = line + 3;
            while(isspace(*cursor)) cursor++;
            int doc_id = strtol(cursor, &cursor, 10);
            add_doc(cursor, doc_id);
            printf("OK\n");
        }else if(strncmp(line, "RANK", 4) == 0){
            char* cursor = line + 4;
            while(isspace(*cursor)) cursor++;
            evaluate(cursor);
        }
    }
    return 0;
}
