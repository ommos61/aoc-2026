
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

static char *reverse(char *str, unsigned len) {
    for (unsigned i = 0; i < len / 2; i++) {
        char tmp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = tmp;
    }
    return str;
}

#ifdef TESTING
static void test_reverse(void) {
    char target[200];
    char *str = "abcde";
    strcpy(target, str);
    printf("reverse(\"%s\") = \"%s\"\n", str, reverse(target, strlen(target)));
    str = "123456";
    strcpy(target, str);
    printf("reverse(\"%s\") = \"%s\"\n", str, reverse(target, strlen(target)));
}
#endif

static void print_buffer_start(char *buffer, unsigned len) {
    unsigned min_len = MIN(strlen(buffer), len);
    for (unsigned i = 0; i < min_len; i++) {
         printf("%c", buffer[i]);
    }
}

char *buffer = NULL;
unsigned long buffer_capacity = 0;
char *to_reverse = NULL;
unsigned long to_reverse_size = 0;
char *password;

static void extend_seed(unsigned long start, unsigned passwd_len) {
    unsigned long required_length = start + passwd_len;
    printf("password is at %lu\n", start);

    // determine minimum N to reach the required length, so we can size the required buffers
    unsigned long length = strlen(seed);
    unsigned long n = 1;
    while (length < required_length) {
        length += n;
        if (length < required_length) { n += 1; }
    }
    printf("Required N to reach the password locations is %lu\n", n);
    printf("  length = %lu\n", length);
    // Allocate buffers
    buffer_capacity = strlen(seed) + 3 * n + 1;
    buffer = malloc(buffer_capacity);
    to_reverse_size = n + 1;
    to_reverse = malloc(to_reverse_size);

    strcpy(buffer, seed);
    length = strlen(seed);
    unsigned long buffer_size = strlen(seed);
    n = 1;
    while (length < required_length) {
        int copy_reverse = 0;
        if (buffer_size + n + 1 <= buffer_capacity) {
            copy_reverse = 1;
            strncpy(to_reverse, buffer + n - 1, n);
            reverse(to_reverse, n);
        
        
            // concatenate the reversed string to the buffer
            strncat(buffer, to_reverse, n);
            buffer_size += n;
        }

        if (debug && (n < 20)) { printf("buffer = '"); print_buffer_start(buffer, 50); printf("'\n"); }
//        if (debug) ( printf("buffer = '"); print_buffer_start(buffer, 20); printf("'\n"); }
//if (n == 10) exit(0);
        length += n;
#define CLREOL "\033[K"
        if (debug && ((n % 1000) == 0)) printf("  n = %lu, length = %lu %s" CLREOL "\r", n, length, copy_reverse ? "copying" : "not copying");
        if (length < required_length) { n += 1; }
    }
    if (debug) printf("  n = %lu, length = %lu %s\n", n, length, CLREOL);
    if (debug) printf("length = %lu, buffer = %lu\n", length, strlen(buffer));

    unsigned long pw_start = n + length - start - 1;
    if (password != NULL) free(password);
    password = malloc(passwd_len + 1);
    memset(password, 0, passwd_len + 1);
    for (unsigned i = 0; i < passwd_len; i++) {
        password[i] = buffer[pw_start - i];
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

#ifdef TESTING
    // some testing
    test_reverse();
#endif

    // TODO: implement algorithm
#define OFFSET 100000000000000UL

    printf("Seed: '%s', start: %d, length: %d\n", seed, start, length);
    extend_seed(OFFSET + start, length);
    if (password != NULL) printf("The calculated password is '%s'\n", password);
#if 0
    extend_seed(start + length);
    char *password = malloc(length + 1);
    memset(password, 0, length + 1);
    for (unsigned i = 0; i < length; i++) {
        password[i] = seed[(start - 1) + i];
    }
    printf("The calculated password is '%s'\n", password);
    printf("long number = %lu\n", OFFSET);
#endif
    printf("Info: the solution for the sample data should be '%s'\n", "edebcaac");
    printf("Info: the solution for the actual data should be '%s'\n", "secret");
    return EXIT_SUCCESS;
}

