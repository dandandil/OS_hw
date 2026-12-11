#include "common.h"
#include "semaphores.h"

#include <fcntl.h>
#include <unistd.h>

#define TABLE_FILE "table.dat"

enum { FREE_PLACES, DISHES_ON_TABLE };

static int table_fd;
static int table_size;
static int semaphores;
static int next_put;
static int next_take;

static off_t place_offset(int place)
{
    return (off_t)place * sizeof(struct dish);
}

static void put_on_table(const struct dish *dish)
{
    semaphore_wait(semaphores, FREE_PLACES);

    if (pwrite(table_fd, dish, sizeof *dish, place_offset(next_put)) != sizeof *dish)
        die("pwrite");
    next_put = (next_put + 1) % table_size;

    semaphore_post(semaphores, DISHES_ON_TABLE);
}

static void take_from_table(struct dish *dish)
{
    semaphore_wait(semaphores, DISHES_ON_TABLE);

    if (pread(table_fd, dish, sizeof *dish, place_offset(next_take)) != sizeof *dish)
        die("pread");
    next_take = (next_take + 1) % table_size;

    semaphore_post(semaphores, FREE_PLACES);
}

int main(int argc, char **argv)
{
    struct kitchen kitchen;
    load_kitchen(argc, argv, &kitchen);

    table_fd = open(TABLE_FILE, O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (table_fd < 0)
        die(TABLE_FILE);
    table_size = kitchen.table_limit;

    semaphores = semaphores_create(2);
    semaphore_set(semaphores, FREE_PLACES, table_size);
    semaphore_set(semaphores, DISHES_ON_TABLE, 0);

    run_workers(&kitchen, put_on_table, take_from_table);

    semaphores_remove(semaphores);
    close(table_fd);
    unlink(TABLE_FILE);
    return 0;
}
