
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

#define TYPE_AT       0
#define TYPE_REL      1
#define TYPE_BETWEEN  2
#define TYPE_EXTEND   3
#define MAX_LOCATIONS 1000
#define MAX_NAME      20
struct location {
    char *name;
    unsigned loc_type;
    int visited;
    int x, y;
    int rel_x, rel_y;
    char *loc1, *loc2;
} locations[MAX_LOCATIONS];
unsigned count_locations = 0;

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

        int val1, val2;
        char name1[MAX_NAME];
        char name2[MAX_NAME];
        char name3[MAX_NAME];
        if (sscanf(line, "%s is at %d,%d", name1, &val1, &val2) == 3) {
            locations[count_locations].loc_type = TYPE_AT;
            locations[count_locations].name = malloc(strlen(name1) + 1);
            strcpy(locations[count_locations].name, name1);
            locations[count_locations].x = val1;
            locations[count_locations].y = val2;
            count_locations += 1;
        } else if (sscanf(line, "%s is %d,%d from %s", name1, &val1, &val2, name2) == 4) {
            locations[count_locations].loc_type = TYPE_REL;
            locations[count_locations].name = malloc(strlen(name1) + 1);
            strcpy(locations[count_locations].name, name1);
            locations[count_locations].rel_x = val1;
            locations[count_locations].rel_y = val2;
            locations[count_locations].loc1 = malloc(strlen(name2) + 1);
            strcpy(locations[count_locations].loc1, name2);
            count_locations += 1;
        } else if (sscanf(line, "%s is between %s and %s", name1, name2, name3) == 3) {
            locations[count_locations].loc_type = TYPE_BETWEEN;
            locations[count_locations].name = malloc(strlen(name1) + 1);
            strcpy(locations[count_locations].name, name1);
            locations[count_locations].loc1 = malloc(strlen(name2) + 1);
            strcpy(locations[count_locations].loc1, name2);
            locations[count_locations].loc2 = malloc(strlen(name3) + 1);
            strcpy(locations[count_locations].loc2, name3);
            count_locations += 1;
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

static void print_location(struct location l) {
    switch (l.loc_type) {
        case TYPE_AT:
            printf("%s is at %d,%d\n", l.name, l.x, l.y);
            break;
        case TYPE_REL:
            printf("%s is %+d,%+d from %s\n", l.name, l.rel_x, l.rel_y, l.loc1);
            break;
        case TYPE_BETWEEN:
            printf("%s is between %s and %s\n", l.name, l.loc1, l.loc2);
            break;
        case TYPE_EXTEND:
            printf("%s extend from %s to %s\n", l.name, l.loc1, l.loc2);
            break;
        default:
            printf("Error: should not happen\n");
            break;
    }
}

static void mark_all_unvisited(void) {
    for (unsigned i = 0; i < count_locations; i++) {
        locations[i].visited = 0;
    }
}

static struct location *find_location(char *name) {
    struct location *found = NULL;
    for (unsigned i = 0; i < count_locations; i++) {
        if (locations[i].visited) continue;
        if (strcmp(locations[i].name, name) == 0) {
            found = locations + i;
            break;
        }
    }
    return found;
}

#if 0
static struct location *find_location_next(char *name, struct location *from) {
         struct location *found = NULL;
    unsigned index = from - locations + 1;
    for (unsigned i = index; i < count_locations; i++) {
         if (strcmp(locations[i].name, name) == 0) {
            found = locations + i;
            break;
         }
    }
    return found;
}
#endif

static struct location *find_location_reverse(char *name) {
    struct location *found = NULL;
    for (unsigned i = 0; i < count_locations; i++) {
        if (locations[i].visited) continue;
        // only relevant for 'relative' and 'between'
        switch (locations[i].loc_type) {
            case TYPE_REL: {
                    if (strcmp(locations[i].loc1, name) == 0) {
                        found = locations + i;
                        break;
                    }
                } break;
            case TYPE_BETWEEN: {
                    if ((strcmp(locations[i].loc1, name) == 0) || (strcmp(locations[i].loc2, name) == 0)) {
                        found = locations + i;
                        break;
                    }
                } break;
            default:
                //printf("not allowed to find_location_reverse() for location '%s'\n", name);
                break;
        }
    }
    return found;
}

static struct location *determine_at(char *name, struct location *from) {
    (void)from;
    if (debug) printf("determine_at(\"%s\")\n", name);
    struct location *l = find_location(name);
//    if (l == from) {
//        printf("same location information found, try finding a next one\n");
//        l = find_location_next(name, from);
//    }
    if (l != NULL) {
        if (debug) { printf("entry forward: "); print_location(*l); }
        l->visited = 1;
        switch (l->loc_type) {
            case TYPE_AT:
                // nothing to do
                break;
            case TYPE_REL: {
                // first determine the reference position
                struct location *reference = determine_at(l->loc1, NULL);
                assert((reference->loc_type == TYPE_AT) && "the reference location could not be determined");
                // calculate the relative position
                l->x = reference->x + l->rel_x;
                l->y = reference->y + l->rel_y;
                l->loc_type = TYPE_AT;
            } break;
            case TYPE_BETWEEN: {
                // first determine the reference positions
                struct location *ref1 = determine_at(l->loc1, NULL);
                struct location *ref2 = determine_at(l->loc2, NULL);
                assert((ref1->loc_type == TYPE_AT) && (ref2->loc_type == TYPE_AT) && "the reference locations could not be determined");
                l->x = (ref1->x + ref2->x) / 2;
                l->y = (ref1->y + ref2->y) / 2;
                l->loc_type = TYPE_AT;
            } break;
            case TYPE_EXTEND: {
                struct location *ref1 = determine_at(l->loc1, NULL);
                struct location *ref2 = determine_at(l->loc2, NULL);
                assert((ref1->loc_type == TYPE_AT) && (ref2->loc_type == TYPE_AT) && "the reference locations could not be determined");
                l->x = ref2->x + (ref2->x - ref1->x);
                l->y = ref2->y + (ref2->y - ref1->y);
                l->loc_type = TYPE_AT;
            } break;
            default:
                printf("Error: should not happen\n");
                break;
        }
    } else {
        l = find_location_reverse(name);
        if (l != NULL) {
            if (debug) { printf("entry reverse: "); print_location(*l); }
            // only relevant for relative and between location specifications
            switch (l->loc_type) {
                case TYPE_REL: {
                        // construct route to origin and add new forward resolved location
                    #if 1
                        // Try reversing the relative movement
                        l->loc1 = l->name;
                        l->name = name;
                        l->rel_x = -l->rel_x;
                        l->rel_y = -l->rel_y;
                        if (debug) { printf("reversed a relative node "); print_location(*l); }
                        l = determine_at(l->name, NULL);
                    #else
                        if (debug) { printf("try reaching the origin of the node '%s' first ", l->name); print_location(*l); }
                        struct location *origin = determine_at(l->name, NULL);
                        locations[count_locations].name = name;
                        locations[count_locations].loc_type = TYPE_AT;
                        locations[count_locations].x = origin->x - l->rel_x;
                        locations[count_locations].y = origin->y - l->rel_y;
                        l = &locations[count_locations];
                        if (debug) { printf("Added "); print_location(*l); }
                        count_locations += 1;
                    #endif
                    } break;
                case TYPE_BETWEEN: {
                        //printf("Not implemented yet.\n");
                    #if 0
                        // convert location to an TYPE_EXTEND
                        if (strcmp(l->loc1, name) == 0) {
                            l->loc1 = l->loc2;
                            l->loc2 = l->name;
                            l->name = name;
                            l->loc_type = TYPE_EXTEND;
                        } else if (strcmp(l->loc2, name) == 0) {
                            l->loc2 = l->name;
                            l->name = name;
                            l->loc_type = TYPE_EXTEND;
                        } else {
                            printf("for a reverse location seach, '%s' should either be loc1 or loc2\n", name);
                        }
                        if (debug) { printf("converted between for to extend for '%s': ", l->name); print_location(*l); }
                        l = determine_at(l->name, NULL);
                    #else
                        struct location *middle = determine_at(l->name, NULL);
                        struct location *edge = NULL;
                        if (strcmp(l->loc1, name) == 0) {
                            edge = determine_at(l->loc2, NULL);
                        } else {
                            edge = determine_at(l->loc1, NULL);
                        }
                        assert((middle != NULL) && (edge != NULL) && "should be able to determine the middle and edge");
                        locations[count_locations].name = name;
                        locations[count_locations].loc_type = TYPE_AT;
                        locations[count_locations].visited = 0;
                        locations[count_locations].x = edge->x + 2 * (middle->x - edge->x);
                        locations[count_locations].y = edge->y + 2 * (middle->y - edge->y);
                        l = &locations[count_locations];
                        if (debug) { printf("Added "); print_location(*l); }
                        count_locations += 1;
                        
                    #endif
                    } break;
                default:
                    printf("should only be for 'relative' and 'between'\n");
                    break;
            }
        } else {
            printf("Error: can't find any location '%s'\n", name);
        }
    }
    if (debug) { printf("exit: "); print_location(*l); }
    return l;
}

int main(int argc, char *argv[]) {
    char *fname = "input.txt";
    setvbuf(stdout, NULL, _IONBF, 0);

    // when another input file is specified
    if (argc != 1) {
        fname = argv[1];
    }

    readData(fname);

    // TODO: implement algorithm
    mark_all_unvisited();
    struct location *shovel = find_location("SHOVEL");
    print_location(*shovel);
    shovel = determine_at("SHOVEL", NULL);
    printf("The calculated location of the shovel is %d,%d\n", shovel->x, shovel->y);

    printf("Info: the solution for the sample data should be %d,%d\n", 10185, 13797);
    printf("Info: the solution for the actual data should be %d,%d\n", 19811, 188790);
    return EXIT_SUCCESS;
}

