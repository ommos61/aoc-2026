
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
#define MAX_LINES 1024
char *lines[MAX_LINES];
unsigned count_lines = 0;

// Function to read all input data to memory
void readData(char *fname) {
    FILE *fin = fopen(fname, "r");
    if (fin == NULL) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }

    int line_count = 0;
    char line[LINE_LENGTH];
    unsigned line_length = 0;
    while (fgets(line, LINE_LENGTH, fin) != NULL) {
        // strip line ending
        if (strlen(line) != 0) line[strlen(line) - 1] = 0;

        if (line_length == 0) {
            line_length = strlen(line);
        } else {
            assert((line_length == strlen(line)) && "lines must be the same length");
        }

        lines[count_lines] = malloc(strlen(line) + 1);
        strcpy(lines[count_lines], line);
        count_lines += 1;

        line_count++;
    }
    assert((line_length == count_lines) && "the map must be square");

    printf("lines = %d\n", line_count);
    fclose(fin);
}

#define TREE   '#'
#define GROUND '.'

unsigned count_squares(unsigned size, char *lines[]) {
    unsigned squares = 0;

    for (unsigned y = 0; y < size; y++) {
        char *line = lines[y];
        for (unsigned x = 0; x < size; x++) {
            // only check for possible squares if there is a tree
            if (line[x] == TREE) {
                // find next tree in the x direction
                for (unsigned next_tree = x + 1; next_tree < size; next_tree++) {
                    if (line[next_tree] == TREE) {
                        unsigned distance = next_tree - x;
                        unsigned y_pos = y + distance;
                        if (y_pos < size) {
                            if ((lines[y_pos][x] == TREE) && (lines[y_pos][next_tree] == TREE)) {
                                if (debug) printf("[%d, %d] size: %d\n", x, y, distance);
                                squares += 1;
                            }
                        }
                    }
                }
            }
        }
    }

    return squares;
}

int main(int argc, char *argv[]) {
    char *fname = "input.txt";

    // when another input file is specified
    if (argc != 1) {
        fname = argv[1];
    }

    readData(fname);

    // implement algorithm
    unsigned squares = count_squares(count_lines, lines);
    printf("Calculated number of squares: %d\n", squares);

    printf("Info: the solution for the sample data should be %d\n", 5);
    printf("Info: the solution for the actual data should be %d\n", 300);
    return EXIT_SUCCESS;
}

