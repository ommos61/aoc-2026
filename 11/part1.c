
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

#define TYPE_OP_ADD     0
#define TYPE_OP_SUB     1
#define TYPE_TEST_NONE  2
#define TYPE_TEST_LT    3
#define TYPE_TEST_GT    4

#define MAX_INSTRUCTIONS    200
struct instruction {
    unsigned operation;
    unsigned test;
    long op_value, test_value;
} instructions[MAX_INSTRUCTIONS];
unsigned count_instructions = 0;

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

        // parse the data
        long value1, value2;
        char test_char;
        if (sscanf(line, "acc = acc + %ld if acc %c %ld", &value1, &test_char, &value2) == 3) {
            instructions[count_instructions].operation = TYPE_OP_ADD;
            instructions[count_instructions].op_value = value1;
            assert(((test_char == '>') || (test_char == '<')) && "unknown if test");
            instructions[count_instructions].test = (test_char == '<') ? TYPE_TEST_LT : TYPE_TEST_GT;
            instructions[count_instructions].test_value = value2;
            count_instructions += 1;
        } else if (sscanf(line, "acc = acc + %ld", &value1) == 1) {
            instructions[count_instructions].operation = TYPE_OP_ADD;
            instructions[count_instructions].op_value = value1;
            instructions[count_instructions].test = TYPE_TEST_NONE;
            count_instructions += 1;
        } else if (sscanf(line, "acc = %ld - acc if acc %c %ld", &value1, &test_char, &value2) == 3) {
            instructions[count_instructions].operation = TYPE_OP_SUB;
            instructions[count_instructions].op_value = value1;
            assert(((test_char == '>') || (test_char == '<')) && "unknown if test");
            instructions[count_instructions].test = (test_char == '<') ? TYPE_TEST_LT : TYPE_TEST_GT;
            instructions[count_instructions].test_value = value2;
            count_instructions += 1;
        } else if (sscanf(line, "acc = %ld - acc", &value1) == 1) {
            instructions[count_instructions].operation = TYPE_OP_SUB;
            instructions[count_instructions].op_value = value1;
            instructions[count_instructions].test = TYPE_TEST_NONE;
            count_instructions += 1;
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

static long process(long input) {
    long acc = input;

    for (unsigned i = 0; i < count_instructions; i++) {
        struct instruction step = instructions[i];
        if (debug) printf("%d: acc = %ld\n", i + 1, acc);
        int execute = 1;
        switch (step.test) {
            case TYPE_TEST_LT: {
                if (debug) printf("  test LT %ld\n", step.test_value);
                execute = (acc < step.test_value);
            } break;
            case TYPE_TEST_GT: {
                if (debug) printf("  test GT %ld\n", step.test_value);
                execute = (acc > step.test_value);
            } break;
            case TYPE_TEST_NONE:
                // always execute
                break;
            default:
                printf("Unknown test operation '%d' at line %d\n", step.test, i + 1);
                break;
        }
        if (execute) {
            switch (step.operation) {
                case TYPE_OP_ADD: {
                    if (debug) printf("  add %ld\n", step.op_value);
                    acc = acc + step.op_value;
                } break;
                case TYPE_OP_SUB: {
                    if (debug) printf("  sub %ld\n", step.op_value);
                    acc = step.op_value - acc;
                } break;
                default:
                    printf("Unknown operation '%d' at line %d\n", step.operation, i + 1);
                    break;
            }
        }
    }

    return acc;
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
    printf("There are %d instructions.\n", count_instructions);
    long result = process(2026L);
    printf("The calculated result is %ld\n", result);

    printf("Info: the solution for the sample data should be %ld\n", 3545L);
    printf("Info: the solution for the actual data should be %ld\n", 6239292L);
    return EXIT_SUCCESS;
}

