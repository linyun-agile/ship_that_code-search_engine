#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Writes one VByte number, using most-significant 7-bit groups first. */
static void encode_vbyte(unsigned int value) {
    unsigned char groups[5];
    int count = 0;

    do {
        groups[count++] = value & 0x7f;
        value >>= 7;
    } while (value != 0);

    for (int i = count - 1; i >= 0; i--) {
        unsigned char byte = groups[i];
        if (i == 0) {
            byte |= 0x80;
        }
        printf("%02x", byte);
    }
}

static void encode_doc_ids(char *cursor) {
    unsigned int previous = 0;
    char *end;

    while (*cursor != '\0') {
        while (isspace((unsigned char)*cursor)) {
            cursor++;
        }
        if (*cursor == '\0') {
            break;
        }

        unsigned long current = strtoul(cursor, &end, 10);
        if (end == cursor) {
            break;
        }

        encode_vbyte((unsigned int)current - previous);
        previous = (unsigned int)current;
        cursor = end;
    }
    putchar('\n');
}

static int hex_value(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

static void decode_doc_ids(char *cursor) {
    unsigned int previous = 0;
    unsigned int value = 0;
    int first = 1;

    while (*cursor != '\0') {
        while (isspace((unsigned char)*cursor)) {
            cursor++;
        }
        if (cursor[0] == '\0' || cursor[1] == '\0') {
            break;
        }

        int high = hex_value(cursor[0]);
        int low = hex_value(cursor[1]);
        if (high < 0 || low < 0) {
            break;
        }

        unsigned char byte = (unsigned char)((high << 4) | low);
        value = (value << 7) | (byte & 0x7f);
        if (byte & 0x80) {
            previous += value;
            printf("%s%u", first ? "" : " ", previous);
            first = 0;
            value = 0;
        }
        cursor += 2;
    }
    putchar('\n');
}

int main(void) {
    char line[4096];

    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, "ENCODE", 6) == 0) {
            encode_doc_ids(line + 6);
        } else if (strncmp(line, "DECODE", 6) == 0) {
            decode_doc_ids(line + 6);
        }
    }
    return 0;
}
