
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

#define MAX_THINGS 2048
struct thing {
    unsigned id;
    unsigned count;
} things[MAX_THINGS];
unsigned count_things = 0;

void add_thing(unsigned value) {
    int found = 0;
    unsigned index = 0;
    while ((!found) && (index < count_things)) {
        if (things[index].id == value) {
            things[index].count += 1;
            found = 1;
            break;
        }
        index += 1;
    }
    if (!found) {
        things[count_things].id = value;
        things[count_things].count = 1;
        count_things += 1;
    }
}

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
        if (sscanf(line, "%d", &value) == 1) {
            // add the thing to the list
            add_thing(value);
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

static int cmp_count(const void *p1, const void *p2) {
    struct thing *t1 = (struct thing *)p1;
    struct thing *t2 = (struct thing *)p2;

    return t2->count - t1->count;
}

int main(int argc, char *argv[]) {
    char *fname = "input.txt";

    // when another input file is specified
    if (argc != 1) {
        fname = argv[1];
    }

    readData(fname);

    // print the totals
    qsort(things, count_things, sizeof(struct thing), cmp_count);
    unsigned max = 5;
    unsigned result = 1;
    for (unsigned i = 0; i < count_things; i++) {
        unsigned index = count_things - i - 1; 
        if (debug) printf("%5d: %4d\n", things[index].id, things[index].count);
        if (i < 3) result *= things[index].id;
        if (max-- == 0) break;
    }
    printf("Calculated solution is: %d\n", result);

    printf("Info: the solution for the sample data should be %d\n", 193050);
    printf("Info: the solution for the actual data should be %d\n", 44242704);
    return EXIT_SUCCESS;
}

