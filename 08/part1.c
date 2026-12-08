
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

char *seed = NULL;
unsigned start, length;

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

        int value = 0;
#define MAX_INITIAL_SEED 100
        char str[MAX_INITIAL_SEED];
        if (sscanf(line, "Seed: %s", str) == 1) {
            seed = malloc(strlen(str) + 1);
            strcpy(seed, str);
        } else if (sscanf(line, "Password start: %d", &value) == 1) {
            start = value;
        } else if (sscanf(line, "Password length: %d", &value) == 1) {
            length = value;
        } else if (errno != 0) {
            perror("sscanf");
        } else {
            fprintf(stderr, "Unexpected input format '%s'.\n", line);
        }

        line_count++;
    }

    printf("lines = %d\n", line_count);
    fclose(fin);
}

static void extend_seed(unsigned required_length) {
    unsigned n = 1;
    while (strlen(seed) < required_length) {
        char *new_seed = malloc(strlen(seed) + n + 1);
        strcpy(new_seed, seed);
        for (unsigned index = n; index > 0; index--) {
            char to_append = seed[(n - 1) + (index - 1)];
            new_seed[strlen(new_seed) + 1] = 0;
            new_seed[strlen(new_seed)] = to_append;
        }
        free(seed); seed = new_seed;
        if (debug) printf("new seed: '%s'\n", seed);
        n += 1;
    }
}

int main(int argc, char *argv[]) {
    char *fname = "input.txt";
    // set stdout to unbuffered
    setvbuf(stdout, NULL, _IONBF, 0);

    // when another input file is specified
    if (argc != 1) {
        fname = argv[1];
    }

    readData(fname);

    // TODO: implement algorithm
    // print the input
    printf("Seed: '%s', start: %d, length: %d\n", seed, start, length);
    extend_seed(start + length);
    char *password = malloc(length + 1);
    memset(password, 0, length + 1);
    for (unsigned i = 0; i < length; i++) {
        password[i] = seed[(start - 1) + i];
    }
    printf("The calculated password is '%s'\n", password);

    printf("Info: the solution for the sample data should be '%s'\n", "dceacbed");
    printf("Info: the solution for the actual data should be '%s'\n", "mdjtkvmdqwdjwvmd");
    return EXIT_SUCCESS;
}

