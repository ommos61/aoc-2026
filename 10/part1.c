
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>

#define array_count(a) (sizeof(a)/sizeof(a[0]))
#define LINE_LENGTH 1024
#define MIN(a,b) (((a) < (b)) ? (a) : (b))
#define MAX(a,b) (((a) > (b)) ? (a) : (b))

// TODO: Global data information
int debug = 0; // 0 = no debug output, 1 = some extra debug output

#define MAX_LINES   50
#define MAX_REGIONS 5
struct region {
    char *lines[MAX_LINES];
    unsigned width, height;
} regions[MAX_REGIONS] = {0};
unsigned count_regions = 0;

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

        if (strlen(line) == 0) { count_regions += 1; continue; }
        char *tmp = malloc(strlen(line) + 1);
        strcpy(tmp, line);
        if (regions[count_regions].width == 0) {
            regions[count_regions].width = strlen(tmp);
        } else {
            assert((regions[count_regions].width == strlen(tmp)) && "lines in a region must be the same length");
        }
        regions[count_regions].lines[regions[count_regions].height] = tmp;
        regions[count_regions].height += 1;

        line_count++;
    }
    if (regions[count_regions].width != 0) {
        // there is not newline at the end of the file
        count_regions += 1;
    }

    printf("lines = %d\n", line_count);
    fclose(fin);
}

static void print_region(struct region *r) {
    printf("region dimensions: (%d, %d)\n", r->width, r->height);
    for (unsigned i = 0; i < r->height; i++) {
        printf("%s\n", r->lines[i]);
    }
}

struct point { unsigned x, y; };
struct dir {
    int dx, dy;
} dirs[] = {
    { 0, 1 },
    { 0, -1 },
    { 1, 0 },
    { -1, 0 },
};

int *visited = NULL;
int visited_width = 0;
#define GET_VISITED(x, y) (visited[(y) * visited_width + (x)])
#define SET_VISITED(x, y, val) (visited[(y) * visited_width + (x)] = (val))

static int find_shortest_path(struct region *r, struct point robot, struct point shelter, int steps) {
    (void)r; (void)robot; (void)shelter; (void)steps;
    if ((robot.x == shelter.x) && (robot.y == shelter.y)) {
        //if (debug) printf("found shelter in %d steps\n", steps);
        return steps;
    }
    if (visited == NULL) {
        visited = malloc(r->width * r->height * sizeof(int));
        visited_width = r->width;
        memset(visited, 0, r->width * r->height * sizeof(int));
    }

    SET_VISITED(robot.x, robot.y, 1);
    int pathlen = INT_MAX;
    for (unsigned d = 0; d < array_count(dirs); d++) {
        struct point new_robot = { robot.x + dirs[d].dx, robot.y + dirs[d].dy };
        char what = r->lines[new_robot.y][new_robot.x];
        if ((what != '.') && (what != 'S')) continue;
        if (GET_VISITED(new_robot.x, new_robot.y)) continue;
        //if (debug) printf("trying (%d, %d)\n", new_robot.x, new_robot.y);
        int new_steps = find_shortest_path(r, new_robot, shelter, steps + 1);
        if (new_steps != -1) {
            pathlen = MIN(pathlen, new_steps);
        }
    }
    SET_VISITED(robot.x, robot.y, 0);
    //printf("backtracking\n");

    return pathlen;
}

#define MAX_ROBOTS 20
static unsigned solve(struct region *r) {
    unsigned pathlen = 0;

    // first find the robots and shelters
    struct point robots[MAX_ROBOTS];
    struct point shelters[MAX_ROBOTS];
    unsigned count_robots = 0, count_shelters = 0;
    for (unsigned y = 0; y < r->height; y++) {
        for (unsigned x = 0; x < r->width; x++) {
            switch (r->lines[y][x]) {
                case '@': {
                    robots[count_robots].x = x;
                    robots[count_robots].y = y;
                    count_robots += 1;
                } break;
                case 'S': {
                    shelters[count_shelters].x = x;
                    shelters[count_shelters].y = y;
                    count_shelters += 1;
                } break;
            }
        }
        assert((count_robots <= MAX_ROBOTS) && "to many robots to handle");
        assert((count_shelters <= MAX_ROBOTS) && "to many shelters to handle");
    }
    if (debug) printf("There are %d robots and %d shelters\n", count_robots, count_shelters);
    assert((count_robots == count_shelters) && "we are not handling non-matching robot/shelter counts");

    // this determines the minimum for all permutation
    int **lengths = malloc(count_robots * sizeof(int *));
    for (unsigned i = 0; i < count_robots; i++) {
        lengths[i] = malloc(count_shelters * sizeof(int));
        for (unsigned j = 0; j < count_shelters; j++) {
            lengths[i][j] = find_shortest_path(r, robots[i], shelters[j], 0);
            free(visited); visited = NULL;
            if (lengths[i][j] == INT_MAX) {
                //if (debug) printf("no path found from %d:(%d, %d) to %d:(%d, %d)\n", i, robots[i].x, robots[i].y, j, shelters[j].x, shelters[j].y);
            }
        }
    }
    for (unsigned i = 0; i < count_robots; i++) {
        for (unsigned j = 0; j < count_shelters; j++) {
            if (debug) { if (lengths[i][j] != INT_MAX) printf("%10d ", lengths[i][j]); else printf("%10s ", "-"); }
            if (lengths[i][j] != INT_MAX) pathlen += lengths[i][j];
        }
        if (debug) printf("\n");
    }

    return pathlen;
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
    printf("There are %d regions\n", count_regions);
    unsigned long total_result = 1;
    for (unsigned i = 0; i < count_regions; i++) {
        if (debug) print_region(regions + i);
        unsigned result = solve(regions + i);
        if (debug) printf("result for this region is %d\n", result);
        total_result *= result;
    }
    printf("The calculated total result for all regions is %lu\n", total_result);

    printf("Info: the solution for the sample data should be %lu\n", 48384L);
    printf("Info: the solution for the actual data should be %lu\n", 69670379520L);
    return EXIT_SUCCESS;
}

