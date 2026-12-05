
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define array_count(a) (sizeof(a)/sizeof(a[0]))
#define LINE_LENGTH 1024
#define MIN(a,b) (((a) < (b)) ? (a) : (b))
#define MAX(a,b) (((a) > (b)) ? (a) : (b))

// TODO: Global data information
int debug = 0; // 0 = no debug output, 1 = some extra debug output

#define TYPE_NUM 0
#define TYPE_MUL 1
#define TYPE_DIV 2
#define TYPE_XCH 3
#define TYPE_OCT 4
#define TYPE_BKSP 5

#define MAX_BUTTONS 500
struct button {
    unsigned type;
    unsigned num1, num2;
} buttons[MAX_BUTTONS];
unsigned count_buttons = 0;

#define MAX_DISPLAYS 10000
int displays[MAX_DISPLAYS] = {0};
int changed[MAX_DISPLAYS] = {0};

static void print_button(struct button b);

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

        char *p = line;
        while (*p != 0) {
            assert((count_buttons < MAX_BUTTONS) && "cannot handle more buttons");
            // skip spaces
            while (isspace(*p)) p += 1;
            assert((*p == '[') && "button must start with ']'");
            p += 1;
            switch (*p) {
            case '*': {
                    p += 1;
                    assert(isdigit(*p) && "multiply value must be a number");
                    buttons[count_buttons].type = TYPE_MUL;
                    buttons[count_buttons].num1 = *p - '0';
                    p += 1;
                    count_buttons += 1;
                } break;
            case '/': {
                    p += 1;
                    assert(isdigit(*p) && "divide value must be a number");
                    buttons[count_buttons].type = TYPE_DIV;
                    assert((*p != '0') && "cannot devide by 0");
                    buttons[count_buttons].num1 = *p - '0';
                    p += 1;
                    count_buttons += 1;
                } break;
            case 'o': {
                    assert((strncmp(p, "oct", 3) == 0) && "unrecognised command on button");
                    buttons[count_buttons].type = TYPE_OCT;
                    p += 3;
                    count_buttons += 1;
                } break;
            case 'b': {
                    assert((strncmp(p, "bksp", 4) == 0) && "unrecognised command on button");
                    buttons[count_buttons].type = TYPE_BKSP;
                    p += 4;
                    count_buttons += 1;
                } break;
            default: {
                    assert(isdigit(*p) && "unrecognised character un button");
                    buttons[count_buttons].num1 = *p - '0';
                    p += 1;
                    if (*p == '-') {
                        assert((*(p + 1) == '>') && "unrecognised character on button");
                        buttons[count_buttons].type = TYPE_XCH;
                        p += 2;
                        assert(isdigit(*p) && "exchange must be to a digit");
                        buttons[count_buttons].num2 = *p - '0';
                        p += 1;
                    } else {
                        buttons[count_buttons].type = TYPE_NUM;
                    }
                    count_buttons += 1;
                } break;
            }
            assert((*p == ']') && "button must end with ']'");
            p += 1;
            // skip spaces
            while (isspace(*p)) p+= 1;
        }

        line_count++;
    }

    printf("lines = %d\n", line_count);
    fclose(fin);
}

static void print_button(struct button b) {
    switch (b.type) {
    case TYPE_NUM: 
        printf("[%d]", b.num1);
        break;
    case TYPE_MUL: 
        printf("[*%d]", b.num1);
        break;
    case TYPE_DIV: 
        printf("[/%d]", b.num1);
        break;
    case TYPE_XCH: 
        printf("[%d->%d]", b.num1, b.num2);
        break;
    case TYPE_OCT: 
        printf("[oct]");
        break;
    case TYPE_BKSP: 
        printf("[bksp]");
        break;
    default:
        printf("\nError: unknown button\n");
        break;
    }
}

static unsigned do_button(unsigned display, struct button b) {
    unsigned new_display = display;
    switch (b.type) {
        case TYPE_NUM: {
            new_display = new_display * 10 + b.num1;
        } break;
        case TYPE_MUL: {
            new_display = new_display * b.num1;
        } break;
        case TYPE_DIV: {
            new_display = new_display / b.num1;
        } break;
        case TYPE_XCH: {
            new_display = 0;
            unsigned pos = 1;
            do {
                unsigned digit = display % 10;
                if (digit == b.num1) {
                    digit = b.num2;
                }
                new_display += digit * pos;
                pos *= 10;
                display /= 10;
            } while (display != 0);
        } break;
        case TYPE_OCT: {
            new_display = 0;
            unsigned pos = 1;
            while (display != 0) {
                unsigned digit = display % 8;
                new_display += digit * pos;
                pos *= 10;
                display /= 8;
            }
        } break;
        case TYPE_BKSP: {
            if (new_display < 10) {
                new_display = 0;
            } else {
                new_display /= 10;
            }
        } break;
        default:
            printf("\nError: unknown button\n");
            break;
    }
    return (new_display < MAX_DISPLAYS) ? new_display : display;
}

static unsigned do_iteration(void) {
    unsigned change_count = 0;
    int iteration_changed[MAX_DISPLAYS] = {0};

    // Update the displays and the changes for this iteration
    for (unsigned d = 0; d < MAX_DISPLAYS; d++) {
        if (changed[d]) {
            //if (debug) printf("handling previous changed display %d\n", d);
            for (unsigned b = 0; b < count_buttons; b++) {
                unsigned new_display = do_button(d, buttons[b]);
                assert((new_display < MAX_DISPLAYS) && "cannot have more than MAX_DISPAYS");
                if (!displays[new_display]) {
                    displays[new_display] = 1;
                    if (!iteration_changed[new_display]) {
                        iteration_changed[new_display] = 1;
                        change_count += 1;
                    }
                }
            }
        }
    }

    // copy this itertions changes to changed
    for (unsigned i = 0; i < MAX_DISPLAYS; i++) {
        changed[i] = iteration_changed[i];
    }

    return change_count;
}

static unsigned add_all_displays(void) {
    unsigned sum = 0;

    for (unsigned index = 0; index < MAX_DISPLAYS; index++) {
        if (displays[index] != 0) {
            sum += index;
        }
    }

    return sum;
}

int main(int argc, char *argv[]) {
    char *fname = "input.txt";

    // when another input file is specified
    if (argc != 1) {
        fname = argv[1];
    }

    readData(fname);

    // TODO: implement algorithm
    // 0 * buttons -> 1 displays
    // 1 * buttons -> (count_buttons) displays
    // 2 * buttons -> (count_buttons * count_buttons) displays
    // 3 * buttons -> (count_buttons * count_buttons * count_cuttons) displays
    if (debug) printf("count_buttons = %d\n", count_buttons);
    unsigned permutations = 1, perm_sum = 1;
    for (unsigned i = 1; i <= 3; i++) {
        permutations *= count_buttons;
        perm_sum += permutations;
    }
    if (debug) printf("added premutations for 3 levels of %d buttons is %d\n", count_buttons, perm_sum);
    for (unsigned i = 0; i < count_buttons; i++) if (debug) print_button(buttons[i]);
    if (debug) printf("\n");

    displays[0] = 1;
    changed[0] = 1;
    unsigned change_count = 1;
    unsigned iteration = 1;
    while (change_count != 0) {
        change_count = do_iteration();
        if (debug) printf("iteration %d has %d changes\n", iteration, change_count);
        iteration += 1;
    }
    unsigned sum = add_all_displays();
    printf("Calculated sum of numbers is %d\n", sum);

    printf("Info: the solution for the sample data should be %d\n", 35332647);
    printf("Info: the solution for the actual data should be %d\n", 42533537);
    return EXIT_SUCCESS;
}

