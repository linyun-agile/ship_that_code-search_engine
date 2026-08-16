#include <stdio.h>
#include <string.h>


/* In Porter notation, y is a vowel only when preceded by a consonant. */
int is_vowel(char *s, int i) {
    char c = s[i];

    if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') {
        return 1;
    }
    if (c == 'y' && i > 0) {
        return !is_vowel(s, i - 1);
    }
    return 0;
}

/* Count VC pairs in the word's [C](VC)^m[V] shape. */
int m(char *stem) {
    int count = 0;
    int in_vowel_run = 0;

    for (int i = 0; stem[i] != '\0'; i++) {
        if (is_vowel(stem, i)) {
            in_vowel_run = 1;
        } else if (in_vowel_run) {
            count++;
            in_vowel_run = 0;
        }
    }
    return count;
}

int contains_vowel(char *stem) {
    for (int i = 0; stem[i] != '\0'; i++) {
        if (is_vowel(stem, i)) {
            return 1;
        }
    }
    return 0;
}

int ends_double_consonant(char *stem) {
    size_t length = strlen(stem);

    return length >= 2 &&
           stem[length - 1] == stem[length - 2] &&
           !is_vowel(stem, (int)length - 1);
}

int ends_cvc(char *stem) {
    size_t length = strlen(stem);
    char final;

    if (length < 3) {
        return 0;
    }
    final = stem[length - 1];
    return !is_vowel(stem, (int)length - 3) &&
           is_vowel(stem, (int)length - 2) &&
           !is_vowel(stem, (int)length - 1) &&
           final != 'w' && final != 'x' && final != 'y';
}


typedef struct {
    const char *suffix;
    const char *replacement;
} SuffixRule;

static int ends_with(const char *word, const char *suffix) {
    size_t word_length = strlen(word);
    size_t suffix_length = strlen(suffix);

    return word_length >= suffix_length &&
           strcmp(word + word_length - suffix_length, suffix) == 0;
}

/* Remove suffix, leaving the candidate stem in word. */
static int remove_suffix(char *word, const char *suffix) {
    size_t word_length;
    size_t suffix_length;

    if (!ends_with(word, suffix)) {
        return 0;
    }
    word_length = strlen(word);
    suffix_length = strlen(suffix);
    word[word_length - suffix_length] = '\0';
    return 1;
}

static void append_text(char *word, const char *text) {
    strcat(word, text);
}

/* Apply only the first matching rule, and only when its stem passes the gate. */
static void apply_rules(char *word, const SuffixRule *rules, size_t rule_count,
                        int minimum_measure) {
    for (size_t i = 0; i < rule_count; i++) {
        size_t word_length = strlen(word);
        size_t suffix_length = strlen(rules[i].suffix);

        if (!ends_with(word, rules[i].suffix)) {
            continue;
        }

        word[word_length - suffix_length] = '\0';
        if (m(word) >= minimum_measure) {
            append_text(word, rules[i].replacement);
        } else {
            append_text(word, rules[i].suffix);
        }
        return;
    }
}

static void step_1a(char *word) {
    if (remove_suffix(word, "sses")) {
        append_text(word, "ss");
    } else if (remove_suffix(word, "ies")) {
        append_text(word, "i");
    } else if (ends_with(word, "ss")) {
        /* ss -> ss */
    } else {
        remove_suffix(word, "s");
    }
}

static void step_1b(char *word) {
    size_t length = strlen(word);
    int removed_verb_ending = 0;

    if (ends_with(word, "eed")) {
        word[length - 3] = '\0';
        if (m(word) > 0) {
            append_text(word, "ee");
        } else {
            append_text(word, "eed");
        }
        return;
    }

    if (ends_with(word, "ed")) {
        word[length - 2] = '\0';
        if (contains_vowel(word)) {
            removed_verb_ending = 1;
        } else {
            append_text(word, "ed");
        }
    } else if (ends_with(word, "ing")) {
        word[length - 3] = '\0';
        if (contains_vowel(word)) {
            removed_verb_ending = 1;
        } else {
            append_text(word, "ing");
        }
    }

    if (!removed_verb_ending) {
        return;
    }

    if (ends_with(word, "at") || ends_with(word, "bl") ||
        ends_with(word, "iz")) {
        append_text(word, "e");
    } else if (ends_double_consonant(word)) {
        length = strlen(word);
        if (word[length - 1] != 'l' && word[length - 1] != 's' &&
            word[length - 1] != 'z') {
            word[length - 1] = '\0';
        }
    } else if (m(word) == 1 && ends_cvc(word)) {
        append_text(word, "e");
    }
}

static void step_1c(char *word) {
    size_t length = strlen(word);

    if (length > 0 && word[length - 1] == 'y') {
        word[length - 1] = '\0';
        if (contains_vowel(word)) {
            append_text(word, "i");
        } else {
            append_text(word, "y");
        }
    }
}

static void step_2(char *word) {
    static const SuffixRule rules[] = {
        {"ational", "ate"}, {"tional", "tion"}, {"enci", "ence"},
        {"anci", "ance"},   {"izer", "ize"},    {"bli", "ble"},
        {"alli", "al"},     {"entli", "ent"},   {"eli", "e"},
        {"ousli", "ous"},   {"ization", "ize"}, {"ation", "ate"},
        {"ator", "ate"},    {"alism", "al"},    {"iveness", "ive"},
        {"fulness", "ful"}, {"ousness", "ous"}, {"aliti", "al"},
        {"iviti", "ive"},   {"biliti", "ble"},  {"logi", "log"}
    };

    apply_rules(word, rules, sizeof(rules) / sizeof(rules[0]), 1);
}

static void step_3(char *word) {
    static const SuffixRule rules[] = {
        {"icate", "ic"}, {"ative", ""}, {"alize", "al"},
        {"iciti", "ic"}, {"ical", "ic"}, {"ful", ""}, {"ness", ""}
    };

    apply_rules(word, rules, sizeof(rules) / sizeof(rules[0]), 1);
}

static void step_4(char *word) {
    static const SuffixRule rules[] = {
        {"al", ""},  {"ance", ""}, {"ence", ""}, {"er", ""},
        {"ic", ""},  {"able", ""}, {"ible", ""}, {"ant", ""},
        {"ement", ""}, {"ment", ""}, {"ent", ""}, {"ou", ""},
        {"ism", ""}, {"ate", ""},  {"iti", ""},  {"ous", ""},
        {"ive", ""}, {"ize", ""}
    };
    size_t length = strlen(word);

    /* ion is special: the stem must also end in s or t. */
    if (ends_with(word, "ion")) {
        word[length - 3] = '\0';
        length = strlen(word);
        if (m(word) > 1 && length > 0 &&
            (word[length - 1] == 's' || word[length - 1] == 't')) {
            return;
        }
        append_text(word, "ion");
        return;
    }

    apply_rules(word, rules, sizeof(rules) / sizeof(rules[0]), 2);
}

static void step_5(char *word) {
    size_t length = strlen(word);

    if (length > 0 && word[length - 1] == 'e') {
        word[length - 1] = '\0';
        if (!(m(word) > 1 || (m(word) == 1 && !ends_cvc(word)))) {
            append_text(word, "e");
        }
    }

    length = strlen(word);
    if (length >= 2 && word[length - 1] == 'l' &&
        word[length - 2] == 'l' && m(word) > 1) {
        word[length - 1] = '\0';
    }
}

static void porter_stem(char *word) {
    step_1a(word);
    step_1b(word);
    step_1c(word);
    step_2(word);
    step_3(word);
    step_4(word);
    step_5(word);
}

int main(void) {
    char line[4096];

    while (fgets(line, sizeof(line), stdin)) {
        size_t length = strlen(line);

        while (length > 0 &&
               (line[length - 1] == '\n' || line[length - 1] == '\r')) {
            line[--length] = '\0';
        }
        porter_stem(line);
        printf("%s\n", line);
    }
    return 0;
}
