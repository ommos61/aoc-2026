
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
    return new_display;
}

unsigned *all_displays = NULL;
unsigned all_displays_count = 0;

static void do_count_buttons(unsigned num_displays, unsigned *displays, unsigned count) {
    if (count == 0) {
        return;
    }

    // determine the new displays
    unsigned *new_displays = malloc(num_displays * count_buttons * sizeof(unsigned));
    assert((new_displays != NULL) && "not enough memory");
    for (unsigned d = 0; d < num_displays; d++) {
        for (unsigned b = 0; b < count_buttons; b++) {
            unsigned index = d * count_buttons + b;
            new_displays[index] = do_button(displays[d], buttons[b]);
        }
    }

    // add all new_displays to all_displays
    unsigned *new_all_displays;
    if (all_displays == NULL) {
        if (debug) printf("allocating initial storage for all_displays, for %d elements\n", num_displays * count_buttons);
        new_all_displays = malloc(num_displays * count_buttons * sizeof(unsigned));
        assert((new_all_displays != NULL) && "not enough memory");
        memcpy(new_all_displays, new_displays, num_displays * count_buttons * sizeof(unsigned));
        all_displays = new_all_displays;
        all_displays_count += num_displays * count_buttons;
    } else {
        if (debug) printf("allocating additional storage for all_displays, for %d elements\n", num_displays * count_buttons);
        new_all_displays = malloc((all_displays_count + num_displays * count_buttons) * sizeof(unsigned));
        assert((new_all_displays != NULL) && "not enough memory");
        memcpy(new_all_displays, all_displays, all_displays_count * sizeof(unsigned));
        memcpy(new_all_displays + all_displays_count, new_displays, num_displays * count_buttons * sizeof(unsigned));
        free(all_displays);
        all_displays = new_all_displays;
        all_displays_count += num_displays * count_buttons;
    }

    do_count_buttons(num_displays * count_buttons, new_displays, count - 1);
    free(new_displays);
}

static unsigned add_all_displays(void) {
    unsigned sum = 0;

    if (debug) printf("There are %d displays calculated\n", all_displays_count);
    for (unsigned index = 0; index < all_displays_count; index++) {
        int unique = 1;
        for (unsigned i = 0; i < index; i++) {
            if (all_displays[i] == all_displays[index]) {
                unique = 0;
            }
        }
        if (unique) {
            sum += all_displays[index];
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

    unsigned display = 0;
    do_count_buttons(1, &display, 3);
    assert((all_displays != NULL) && "there should be resulting displays");
    unsigned sum = add_all_displays();
    printf("Calculated sum of numbers is %d\n", sum);

    printf("Info: the solution for the sample data should be %d\n", 4268);
    printf("Info: the solution for the actual data should be %d\n", 17661);
    return EXIT_SUCCESS;
}

