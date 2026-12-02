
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

char *waypoints = "roygbv";

#define MAX_PROGRAM 4096
#define MAX_PROGRAMS 10
char program[MAX_PROGRAMS][MAX_PROGRAM];
unsigned count_programs = 0;

// Function to read all input data to memory
void readData(char *fname) {
    FILE *fin = fopen(fname, "r");
    if (fin == NULL) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }

    int line_count = 0;
    while (fgets(program[count_programs], MAX_PROGRAM, fin) != NULL) {
        // strip line ending
        if (strlen(program[count_programs]) != 0) program[count_programs][strlen(program[count_programs]) - 1] = 0;
        count_programs += 1;

        line_count++;
    }

    printf("lines = %d\n", line_count);
    fclose(fin);
}

char next_targets[] = { 'r', 'v', 'b', 'g', 'y', 'o' };
unsigned target_counts[6] = { 0 };

unsigned program_distance(char *program) {
    unsigned distance = 0;

    for (unsigned i = 0; i < array_count(next_targets); i++) {
        target_counts[i] = 0;
        for (unsigned j = 0; j < strlen(program); j++) {
            if (program[j] == next_targets[i]) {
                target_counts[i] += 1;
            }
        }
    }
    unsigned next_distance = 5;
    distance = target_counts[0] * 6;
    if (debug) printf("%c: %d\n", next_targets[0], target_counts[0]);
    for (unsigned i = 1; i < array_count(next_targets); i++) {
        if (debug) printf("%c: %d\n", next_targets[i], target_counts[i]);
        if (target_counts[i] != 0) {
            distance += 6 * (target_counts[i] - 1) + next_distance;
            next_distance = 5;
        } else {
            next_distance -= 1;
        }
    }

    return distance;
}

int main(int argc, char *argv[]) {
    char *fname = "input.txt";

    // when another input file is specified
    if (argc != 1) {
        fname = argv[1];
    }

    readData(fname);

    // Fixed new sample data
    char *samples[] = {
        "rybryb",
        "vrvbvg",
        "groovyyoyo",
        "roygbvroygbvroygbv"
    };
    unsigned sample_results[] = { 32, 33, 55, 103 };

    // TODO: implement algorithm
    if (strcmp(fname, "input.txt") != 0) {
        for (unsigned i = 0; i < array_count(samples); i++) {
            if (debug) printf("program[%d]: '%s'\n", i, samples[i]);
            printf("distance: %d\n", program_distance(samples[i]));
            printf("Info: the solution for the sample data should be %d\n", sample_results[i]);
        }
    } else {
        if (debug) printf("program: '%s'\n", program[0]);
        printf("distance: %d\n", program_distance(program[0]));
        printf("Info: the solution for the actual data should be %d\n", 6079);
    }

    return EXIT_SUCCESS;
}

