#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>


// Stop word list (small): a an and are as at be by for from has he in is it its of on that the to was were will with
char* stop_words[] = {
    "a", "an", "and", "as", "at", "by", "for", "from", "has", "he", "in", "is", "it", "its", "of", "on", "that", "the", "to", "was", "were", "will", "with",
};
const size_t stop_words_size = sizeof(stop_words) / sizeof(stop_words[0]);

int is_stop_word(const char *token) {
    for (size_t i = 0; i < stop_words_size; i++)
        if (strcmp(token, stop_words[i]) == 0)
            return 1;
    return 0;
}
void trim_mark(char *str) {
    size_t str_len = strlen(str);
    while (str_len > 0 && ispunct((unsigned char)str[str_len - 1])) {
        str[--str_len] = '\0';
    }
}

void to_lowercase(char *str) {
    while (*str) {
        *str = tolower((unsigned char)*str);
        str++;
    }
}

int main(void) {
    char line[4096];
    while (fgets(line, sizeof(line), stdin)) {
        int output_head = 1;
        to_lowercase(line);
        size_t n = strlen(line);
        while (n > 0 && (line[n-1]=='\n'||line[n-1]=='\r')) line[--n] = 0;
        /* TODO: implement */
        char* p = line;

        while(p && *p){
            
            char* space = strchr(p, ' ');
            if(space) *space = '\0';
            char* backup_p = p;
            p = space? space+ 1: NULL;
            trim_mark(backup_p);
            if(*backup_p == '\0')
                continue;
            if(is_stop_word(backup_p))
                continue;
            if(output_head)
                output_head = 0;
            else{
                printf(" ");
            }
            printf("%s", backup_p);
        }
        printf("\n");
    }
    return 0;
}
