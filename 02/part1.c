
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
unsigned sample_results[] = { 16, 11, 30, 35 };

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

unsigned program_distance(char *program) {
    unsigned distance = 0, pc = 0, pos = 0;

    while (pc < strlen(program)) {
        do {
            pos = (pos + 1) % strlen(waypoints);
            distance += 1;
        } while (program[pc] != waypoints[pos]);
        pc += 1;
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

    // TODO: implement algorithm
    for (unsigned i = 0; i < count_programs; i++) {
        if (debug) printf("program: '%s'\n", program[i]);
        printf("distance: %d\n", program_distance(program[i]));
        printf("Info: the solution for the sample data should be %d\n", sample_results[i]);
    }

    printf("Info: the solution for the actual data should be %d\n", 3692);
    return EXIT_SUCCESS;
}

