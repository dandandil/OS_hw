#include "common.h"

#include <unistd.h>

enum { READ_END, WRITE_END };

static int dishes_pipe[2];
static int free_places_pipe[2];

static void put_on_table(const struct dish *dish)
{
    char free_place;
    read_exactly(free_places_pipe[READ_END], &free_place, 1);
    write_exactly(dishes_pipe[WRITE_END], dish, sizeof *dish);
}

static void take_from_table(struct dish *dish)
{
    char free_place = 1;
    read_exactly(dishes_pipe[READ_END], dish, sizeof *dish);
    write_exactly(free_places_pipe[WRITE_END], &free_place, 1);
}

int main(int argc, char **argv)
{
    struct kitchen kitchen;
    load_kitchen(argc, argv, &kitchen);

    if (pipe(dishes_pipe) < 0 || pipe(free_places_pipe) < 0)
        die("pipe");

    char free_place = 1;
    for (int i = 0; i < kitchen.table_limit; i++)
        write_exactly(free_places_pipe[WRITE_END], &free_place, 1);

    run_workers(&kitchen, put_on_table, take_from_table);
    return 0;
}
