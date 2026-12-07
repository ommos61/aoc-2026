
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

#define MAX_CONNECTIONS 4
#define MAX_LIGHTS      5000

struct light {
    unsigned id;
    unsigned connections[MAX_CONNECTIONS];
    unsigned count_connections;
} lights[MAX_LIGHTS];
unsigned count_lights = 0;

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
        unsigned id = 0;
        while (isdigit(*p)) {
            id = 10 * id + *p - '0';
            p += 1;
        }
        lights[count_lights].id = id;
        assert((*p == '-') && "initial id must be followed by a dash");
        p += 1;

        unsigned connection = 0;
        while (*p) {
            id = 0;
            assert(isdigit(*p) && "connection must be a number");
            while (isdigit(*p)) {
                id = 10 * id + *p - '0';
                p += 1;
            }
            assert((connection < MAX_CONNECTIONS) && "there seem to be lights with more connections than supported");
            lights[count_lights].connections[connection] = id;
            connection += 1;
            if (*p == ',') {
                p += 1;
            }
        }
        lights[count_lights].count_connections = connection;
        count_lights += 1;

        line_count++;
    }

    printf("lines = %d\n", line_count);
    fclose(fin);
}

static void print_light(struct light l) {
    printf("%d:", l.id);
    for (unsigned i = 0; i < l.count_connections; i++) {
         printf("%c%d", (i == 0) ? ' ' : ',', l.connections[i]);
    }
    printf("\n");
}

static struct light *find_light(unsigned id) {
    struct light *found = NULL;
    for (unsigned i = 0; i < count_lights; i++) {
         if (lights[i].id == id) {
            found = &lights[i];
            break;
         }
    }
    return found;
}

static void add_connection(unsigned from, unsigned to) {
    // find the light and and a forward connection there
    int found = 0;
    for (unsigned i = 0; i < count_lights; i++) {
        if (lights[i].id == from) {
            found = 1;
            // update the connections
            int present = 0;
            for (unsigned c = 0; c < lights[i].count_connections; c++) {
                if (lights[i].connections[c] == to) {
//                    printf("trying to add a connection to %d that is already present\n", to);
//                    print_light(lights[i]);
                    present = 1;
                }
            }
            if (!present) {
                assert((lights[i].count_connections != 4) && "cannot have more than 4 connections");
                lights[i].connections[lights[i].count_connections] = to;
                lights[i].count_connections += 1;
            }
            break;
        }
    }
    if (!found) {
        lights[count_lights].id = from;
        lights[count_lights].connections[0] = to;
        lights[count_lights].count_connections = 1;
        count_lights += 1;
    }
}

#if 0
static unsigned find_down_light(unsigned from, unsigned to, unsigned exclude) {
    struct light *from_light = find_light(from);
    unsigned found = 0;
    for (unsigned c = 0; c < from_light->count_connections; c++) {
        if (from_light->connections[c] != exclude) {
            struct light *next = find_light(from_light->connections[c]);
            for (unsigned c1 = 0; c1 < next->count_connections; c1++) {
                if (next->connections[c1] == to) {
                    found = next->id;
                    break;
                }
            }
        }
    }
    assert((found != 0) && "there should be light");
    return found;
}
#endif

static void print_grid(unsigned *grid, unsigned side_len) {
    for (unsigned y = 0; y < side_len; y++) {
        for (unsigned x = 0; x < side_len; x++) {
            unsigned light = grid[y * side_len + x];
            if (light < 4) printf("\033[31m");
            if (light == 2026) printf("\033[32m");
            printf("%4d ", light);
            printf("\033[0m");
        }
        printf("\n");
    }
}

int main(int argc, char *argv[]) {
    char *fname = "input.txt";

    // when another input file is specified
    if (argc != 1) {
        fname = argv[1];
    }

    readData(fname);

    // TODO: implement algorithm
    unsigned max_id = 0;
    for (unsigned i = 0; i < count_lights; i++) {
        max_id = MAX(max_id, lights[i].id);
        for (unsigned j = 0; j < lights[i].count_connections; j++) {
            max_id = MAX(max_id, lights[i].connections[j]);
        }
    }
    if (debug) printf("The maximum id is %d\n", max_id);

    // complete all the connections
    for (unsigned i = 0; i < count_lights; i++) {
        for (unsigned c = 0; c < lights[i].count_connections; c++) {
            add_connection(lights[i].connections[c], lights[i].id);
        }
    }
    printf("There are %d lights\n", count_lights);
    unsigned corners[4];
    unsigned corner_index = 0;
    for (unsigned i = 0; i < count_lights; i++) {
        switch (lights[i].count_connections) {
            case 2:
                corners[corner_index++] = lights[i].id;
                if (debug) {printf("corner "); print_light(lights[i]);}
                break;
            case 3:
            case 4:
                break;
            default:
                printf("this should not happen. "); print_light(lights[i]);
                break;
        }
    }
    assert((corner_index == 4) && "there must be 4 corners");

    // walk from one corner to another along the side
    unsigned side_lights[1000];
    // IMPORTANT: here the correct corner and initial direction can be tweaked to get the correct configuration for lights 1, 2, 3
    side_lights[0] = corners[3];
    side_lights[1] = find_light(side_lights[0])->connections[0];
    unsigned last_index = 1;
    struct light *current = find_light(corners[0]), *next = NULL;
    //printf("start is "); print_light(*current);
    do {
        current = find_light(side_lights[last_index]);
        //printf("current is "); print_light(*current);
        assert((current->count_connections == 3) && "side lights have 3 connections");
        for (unsigned c = 0; c < current->count_connections; c++) {
            next = find_light(current->connections[c]);
            //printf("trying is %d\n", next->id);
            if (current->connections[c] == side_lights[last_index - 1]) {
                // don't skip back on the side
                //printf("skipping because it is other direction on side\n");
            } else {
                if (next->count_connections == 4) {
                    // ignore, because it is not a side
                    //printf("skip because not on side\n");
                } else {
                    assert((next->count_connections < 4) && "must be 2 or 3 for side or corner");
                    //printf("taking because connection count is %d\n", next->count_connections);
                    side_lights[last_index + 1] = next->id;
                    last_index += 1;
                    break;
                }
            }
        }
        //printf("next is %d\n", next->id);
    } while (next->count_connections != 2);
    printf("There are %d lights on a side\n", last_index + 1);
    
    // build the complete grid
    unsigned side_len = last_index + 1;
    unsigned *grid = malloc(side_len * side_len * sizeof(unsigned));
#define GRID(x, y) grid[(y) * side_len + (x)]
    memset(grid, 0, side_len * side_len * sizeof(unsigned));
    for (unsigned i = 0; i < side_len; i++) grid[i] = side_lights[i];
    //if (debug) { printf("start:\n"); print_grid(grid, side_len);}
    unsigned column = 0;
    while (column < side_len) {
        unsigned row = 0;
        while (row < side_len - 1) {
            //printf("col = %d, row = %d/%d\n", column, row, side_len - 1); fflush(stdout);
            current = find_light(GRID(column, row));
            if (current == NULL) break;
            assert((current != NULL) && "there should be a light here");
            //if (debug) { printf("current: "); print_light(*current); }
            unsigned down_light = 0;
            for (unsigned c = 0; c < current->count_connections; c++) {
                if (column == 0) {
                    // this is the left side
                    if (current->count_connections == 2) {
                        // this is one down from the top corner, so it should not be the one to the right
                        if (current->connections[c] != GRID(column + 1, row)) {
                            down_light = current->connections[c];
                            break;
                        }
                    } else {
                        // this is down on the left side, so it should not be the one above and not the one with more connections that this
                        struct light *next = find_light(current->connections[c]);
                        //printf("next candidate: %d, %d\n  ", current->connections[c], next->id); print_light(*next); fflush(stdout);
                        if ((current->connections[c] != GRID(column, row - 1)) && (next->count_connections <= current->count_connections)) {
                            down_light = current->connections[c];
                            break;
                        }
                    }
                } else {
                    // this is not the first column, so take the left and upper item and determine the shared light in the connections
                    // exclude the ones on the left and top
                    unsigned exclude1 = GRID(column - 1, row);
                    unsigned exclude2 = (row == 0) ? 0 : GRID(column, row - 1); // 0 is safe because it is not a light ID
                    if ((current->connections[c] != exclude1) && (current->connections[c] != exclude2)) {
                        // now check if it has a connection to the left that is correct
                        struct light *next = find_light(current->connections[c]);
                        for (unsigned c1 = 0; c1 < next->count_connections; c1++) {
                            if (next->connections[c1] == GRID(column - 1, row + 1)) {
                                down_light = current->connections[c];
                                break;
                            }
                        }
                    }
                }
            }
            //printf("chosen: %d\n", down_light); fflush(stdout);
            GRID(column, row + 1) = down_light;
            row += 1;
        }

        //if (debug) {printf("next:\n"); print_grid(grid, side_len);}
        column += 1;
    }
    printf("next:\n"); print_grid(grid, side_len);

    struct point {
           int x, y;
    } points[4] = {0};
    for (unsigned y = 0; y < side_len; y++) {
        for (unsigned x = 0; x < side_len; x++) {
            unsigned light = GRID(x, y);
            if (light < 4) {
                points[light - 1].x = x;
                points[light - 1].y = y;
            } else if (light == 2026) {
                points[3].x = x;
                points[3].y = y;
            }
        }
    }
    for (unsigned i = 0; i < 4; i++) {
        printf("light %d is at (%d, %d)\n", (i < 3) ? i + 1 : 2026, points[i].x, points[i].y);
    }
    unsigned offset_x = 47 - points[0].x;
    unsigned offset_y = 30 - points[0].y;
    printf("offset = (%d, %d)\n", offset_x, offset_y);

    printf("calculated solution for the light 2026 is (%d, %d)\n", points[3].x + offset_x, points[3].y + offset_y);

    printf("Info: the solution for the sample data should be %d\n", -1);
    printf("Info: the solution for the actual data should be %d,%d\n", 43, 58);
    return EXIT_SUCCESS;
}

