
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

char *samples[][10] = {
    {
        "#...#",
        ".....",
        ".....",
        ".....",
        "#...#"
    },
    {
        ".#...",
        "....#",
        ".....",
        "#....",
        "...#.",
    },
    {
        "..#..",
        ".....",
        "#...#",
        ".....",
        "..#..",
    },
    {
        "....#..",
        ".......",
        "#......",
        ".......",
        "......#",
        ".......",
        "..#....",
    },
    {
        "#.###",
        ".##.#",
        "##.##",
        ".#.#.",
        ".##.#",
    }
};
unsigned samples_results[] = {
    1,
    1,
    1,
    1,
    5,
};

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

#define is_tree(size, lines, x, y) (((x) >= 0) && ((x) < (int)(size)) && ((y) >= 0) && ((y) < (int)(size)) && ((lines)[(y)][(x)] == TREE))

unsigned count_squares(int size, char *lines[]) {
    unsigned squares = 0;

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            // only check for possible squares if there is a tree
            if (is_tree(size, lines, x, y)) {
                for (int dy = 0; y + dy < size; dy++) {
                    for (int dx = 0; x + dx < size; dx++) {
                        if (((dx != 0) || (dy != 0)) && is_tree(size, lines, x + dx, y + dy)) {
                            // found potential corner 2, determice corner 3 and 4
                            //if (debug) printf("trying: [%d, %d] distance: (%d, %d)\n", x, y, dx, dy);
                            int dx3 = dy, dy3 = -dx;
                            int dx4 = dx + dx3, dy4 = dy + dy3;
                            if (is_tree(size, lines, x + dx3, y + dy3) &&
                                is_tree(size, lines, x + dx4, y + dy4)) {
                                if (dy == 0) continue; // squares are caught with (dx == 0)
                                if (debug) printf("[%d, %d] distance: (%d, %d)\n", x, y, dx, dy);
                                if (debug) printf("   (%d, %d), (%d, %d)\n", dx3, dy3, dx4, dy4);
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
    if (strcmp(fname, "input.txt") == 0) {
        debug = 0;
        unsigned squares = count_squares(count_lines, lines);
        printf("Calculated number of squares: %d\n", squares);
    } else {
        for (unsigned i = 0; i < array_count(samples); i++) {
            unsigned squares = count_squares(strlen(samples[i][0]), samples[i]);
            printf("Calculated number of squares: %d\n", squares);
            printf("Info: the solution for this sample data should be %d\n", samples_results[i]);
        }
    }

    printf("Info: the solution for the actual data should be %d\n", 1219);
    return EXIT_SUCCESS;
}

