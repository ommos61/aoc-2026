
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

#define MAX_SIZE 200
char *lines[MAX_SIZE];
unsigned line_width = 0;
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
    while (fgets(line, LINE_LENGTH, fin) != NULL) {
        // strip line ending
        if (strlen(line) != 0) line[strlen(line) - 1] = 0;

        if (line_width == 0) {
            line_width = strlen(line);
        } else {
            assert((line_width == strlen(line)) && "lines must be the same length");
        }
        lines[count_lines] = malloc(strlen(line) + 1);
        strcpy(lines[count_lines], line);
        count_lines += 1;

        line_count++;
    }

    printf("lines = %d\n", line_count);
    fclose(fin);
}

char *print_test_lines1[] = {
    "F-7",
    "|#|",
    "L-J",
};
unsigned time_test_lines1 = 50104;
char *print_test_lines2[] = {
    "F7F-.....7",
    "|||F..|L..",
    "..||FJL-..",
    "...LJF-..J",
    "L..7#L..-7",
    "F..JF-.F7|",
    "|F7#L..|||",
    "|||F...JLJ",
    "||||..---7",
    "LJLJL----J",
};
unsigned time_test_lines2 = 1853455;

static unsigned long calculate_print_time(char *lines[], unsigned width, unsigned height) {
    unsigned long time = 0;

    for (unsigned y = 0; y < width; y++) {
        for (unsigned x = 0; x < height; x++) {
            unsigned base_time = 0;
            char what = lines[y][x];
            switch (what) {
                case '|':
                    base_time = 2;
                    break;
                case '-':
                    base_time = 3;
                    break;
                case 'F':
                    base_time = 5;
                    break;
                case '7':
                    base_time = 7;
                    break;
                case 'L':
                    base_time = 11;
                    break;
                case 'J':
                    base_time = 13;
                    break;
            }
            unsigned factor = 1 + y + x * 1000;
            // if (debug) printf("char = '%c', base_time = %d, factor = %d\n", what, base_time, factor);
            time += (factor * base_time);
        }
    }

    return time;
}

static void print_board(char *lines[], unsigned width, unsigned height) {
    (void)width;
    for (unsigned i = 0; i < height; i++) {
        printf("%s\n", lines[i]);
    }
}


#define DIR_UP    0
#define DIR_DOWN  1
#define DIR_LEFT  2
#define DIR_RIGHT 3
struct dir {
    int dx, dy;
} dirs[] = {
    { 0, -1 },
    { 0, 1 },
    { -1, 0 },
    { 1, 0 },
};

static int target_in(char c, char *set) {
    int is_in = 0;
    char *p = set;
    while (*p != '\000') {
        if (*p == c) {
            is_in = 1;
            break;
        }
        p += 1;
    }
    return is_in;
}

static void resolve_traces(char *lines[], unsigned width, unsigned height) {
    int changed = 1;
    unsigned iteration = 0;
    while (changed) {
        changed = 0;
        iteration += 1;
        if (debug) printf("Iteration %d:\n", iteration);

        for (int y = 0; y < (int)height; y++) {
            for (int x = 0; x < (int)width; x++) {
                char what = lines[y][x];
                if (what == '.') {
                    int dir_closed[4] = {0};
                    int dir_forced[4] = {0};
                    int forced_count = 0;
                    for (unsigned d = 0; d < array_count(dirs); d++) {
                        int target_x = x + dirs[d].dx;
                        int target_y = y + dirs[d].dy;
                        if (target_x < 0) dir_closed[DIR_LEFT] = 1;
                        else if (target_x >= (int)width) dir_closed[DIR_RIGHT] = 1;
                        else if (target_y < 0) dir_closed[DIR_UP] = 1;
                        else if (target_y >= (int)height) dir_closed[DIR_DOWN] = 1;
                        else {
                            // see if it blocked by a trace or a block
                            char target = lines[target_y][target_x];
                            if ((d == DIR_UP) && target_in(target, "-JL#")) dir_closed[DIR_UP] = 1;
                            if ((d == DIR_DOWN) && target_in(target, "-7F#")) dir_closed[DIR_DOWN] = 1;
                            if ((d == DIR_LEFT) && target_in(target, "|7J#")) dir_closed[DIR_LEFT] = 1;
                            if ((d == DIR_RIGHT) && target_in(target, "|LF#")) dir_closed[DIR_RIGHT] = 1;

                            // see if it is a forced connection
                            if ((d == DIR_UP) && target_in(target, "|F7")) { dir_forced[DIR_UP] = 1; forced_count += 1; }
                            if ((d == DIR_DOWN) && target_in(target, "|LJ")) { dir_forced[DIR_DOWN] = 1; forced_count += 1; }
                            if ((d == DIR_LEFT) && target_in(target, "-FL")) { dir_forced[DIR_LEFT] = 1; forced_count += 1; }
                            if ((d == DIR_RIGHT) && target_in(target, "-7J")) { dir_forced[DIR_RIGHT] = 1; forced_count += 1; }
                        }
                    }
                    // if there a exactly two free neightbors, a trace can be printed here
                    //  using octal for the mask because C doesn't have binary literals
                    unsigned closed = 4;
                    unsigned closed_mask = 0;
                    for (unsigned i = 0; i < array_count(dir_closed); i++) {
                        if (!dir_closed[i]) { closed -= 1; closed_mask *= 8; } else { closed_mask = closed_mask * 8 + 1; }
                    }
                    if ((closed != 2) && (forced_count == 2)) {
                        // build a closed_mask from dir_forced
                        closed_mask = 0;
                        for (unsigned i = 0; i < array_count(dir_forced); i++) {
                            if (dir_forced[i]) { closed_mask *= 8; } else { closed_mask = closed_mask * 8 + 1; }
                        }
                    }
                    if ((closed == 2) || (forced_count == 2)) {
                        // put in the correct trace
                        //if (debug) printf("(%d, %d) closed_mask = %04o\n", x, y, closed_mask);
                        switch (closed_mask) {
                            case 00011:
                                lines[y][x] = '|';
                                break;
                            case 01100:
                                lines[y][x] = '-';
                                break;
                            case 01010:
                                lines[y][x] = 'F';
                                break;
                            case 01001:
                                lines[y][x] = '7';
                                break;
                            case 00110:
                                lines[y][x] = 'L';
                                break;
                            case 00101:
                                lines[y][x] = 'J';
                                break;
                            default:
                                break;
                        }
                        changed = 1;
                    }
                }
            }
        }
    }
    if (debug) print_board(lines, width, height);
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

    // some function tests
    printf(" test_lines1 print time %lu, should be %d\n",
           calculate_print_time(print_test_lines1, strlen(print_test_lines1[0]), array_count(print_test_lines1)),
           time_test_lines1);
    printf(" test_lines2 print time %lu, should be %d\n",
           calculate_print_time(print_test_lines2, strlen(print_test_lines2[0]), array_count(print_test_lines2)),
           time_test_lines2);

    // TODO: implement algorithm
    if (debug) printf("The board is %dx%d.\n", line_width, count_lines);
    resolve_traces(lines, line_width, count_lines);
    printf("The calculated print time is %lu\n", calculate_print_time(lines, line_width, count_lines));

    printf("Info: the solution for the sample data should be %lu\n", 1853455L);
    printf("Info: the solution for the actual data should be %lu\n", 7988213261L);
    return EXIT_SUCCESS;
}

