#include "common.h"

#include <sys/socket.h>

enum { WASHER_SIDE, DRYER_SIDE };

static int sockets[2];
static int free_places;

static void put_on_table(const struct dish *dish)
{
    if (free_places == 0) {
        char free_place;
        read_exactly(sockets[WASHER_SIDE], &free_place, 1);
        free_places++;
    }

    write_exactly(sockets[WASHER_SIDE], dish, sizeof *dish);
    free_places--;
}

static void take_from_table(struct dish *dish)
{
    char free_place = 1;
    read_exactly(sockets[DRYER_SIDE], dish, sizeof *dish);
    write_exactly(sockets[DRYER_SIDE], &free_place, 1);
}

int main(int argc, char **argv)
{
    struct kitchen kitchen;
    load_kitchen(argc, argv, &kitchen);

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) < 0)
        die("socketpair");
    free_places = kitchen.table_limit;

    run_workers(&kitchen, put_on_table, take_from_table);
    return 0;
}
