
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define array_count(a) (sizeof(a)/sizeof(a[0]))
#define LINE_LENGTH 1024
#define MIN(a,b) (((a) < (b)) ? (a) : (b))
#define MAX(a,b) (((a) > (b)) ? (a) : (b))

// TODO: Global data information
int debug = 0; // 0 = no debug output, 1 = some extra debug output

#define MAX_BARCODES 5000
char *barcodes[MAX_BARCODES];
unsigned count_barcodes = 0;

// Function to read all input data to memory
void readData(char *fname) {
    FILE *fin = fopen(fname, "r");
    if (fin == NULL) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }

    int line_count = 0;
    char line[LINE_LENGTH];
    while (fgets(line, LINE_LENGTH, fin) != NULL) {
        // strip line ending
        if (strlen(line) != 0) line[strlen(line) - 1] = 0;

        barcodes[count_barcodes] = malloc(strlen(line) + 1);
        strcpy(barcodes[count_barcodes], line);
        count_barcodes += 1;

        line_count++;
    }

    printf("lines = %d\n", line_count);
    fclose(fin);
}

unsigned find_repeat_pattern(char *code) {
    unsigned pattern_len = 0;

    for (unsigned len = 1; len < strlen(code); len++) {
        char *pattern = malloc(len + 1);
        strncpy(pattern, code, len); pattern[len] = 0;
        if (debug) printf("trying pattern '%s'\n", pattern);

        unsigned index = len;
        int matched = 1;
        while (matched && (index < strlen(code))) {
            for (unsigned i = 0; (i < len) && (index + i < strlen(code)); i++) {
                if (pattern[i] == code[index + i]) {
                    // pattern still matches
                } else if (pattern[i] == '?') {
                    // replace the character in the pattern, so it still matches
                    pattern[i] = code[index + i];
                } else if (code[index + i] == '?') {
                    // pattern still matches
                } else {
                    if (debug) printf("pattern '%c' != code '%c'\n", pattern[i], code[index + i]);
                    matched = 0;
                    break; // stop matching this pattern
                }
            }
            if (matched) {
                index += len;
            } else {
                break; // stop matching this pattern
            }
        }
        
        if (matched) {
            if (debug) printf("found matching pattern '%s' with length %d\n", pattern, len);
            pattern_len = len;
            break; // shortest matching pattern is the best solution
        }
    }

    return pattern_len;
}

unsigned get_min_instructions(char *barcode) {
    unsigned instructions = 0;

    unsigned pattern_len = find_repeat_pattern(barcode);
    if (pattern_len == 0) {
        instructions = strlen(barcode);
    } else {
        instructions = pattern_len;
    }

    return instructions;
}

int main(int argc, char *argv[]) {
    char *fname = "input.txt";

    // when another input file is specified
    if (argc != 1) {
        fname = argv[1];
    }

    readData(fname);

    // implement algorithm
    unsigned min_instructions = 0;
    if (strcmp(fname, "input.txt") != 0) {
        char *barcode = "rro???g?g?????r???????g???yy?v?o???vb?g???y??v?or????r?o????????r??v?r";
        min_instructions = get_min_instructions(barcode);
        if (debug) printf("barcode '%s' instuctions: %d\n", barcode, min_instructions);
    } else {
        // create the long barcode
#define MAX_BARCODE_LEN 100000
        debug = 0;
        char *barcode = malloc(MAX_BARCODE_LEN); barcode[0] = 0;
        for (unsigned i = 0; i < count_barcodes; i++) {
            strcat(barcode, barcodes[i]);
        }
        min_instructions = get_min_instructions(barcode);
        if (debug) printf("barcode '%s' instuctions: %d\n", barcode, min_instructions);
    }
    printf("Calculated minimal instructions total is %d\n", min_instructions);

    printf("Info: the solution for the sample data should be %d\n", 16);
    printf("Info: the solution for the actual data should be %d\n", 1857);
    return EXIT_SUCCESS;
}

