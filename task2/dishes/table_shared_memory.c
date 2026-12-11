#include "common.h"
#include "semaphores.h"

#include <sys/ipc.h>
#include <sys/shm.h>

enum { FREE_PLACES, DISHES_ON_TABLE };

struct table {
    int size;
    int next_put;
    int next_take;
    struct dish places[];
};

static struct table *table;
static int semaphores;

static void put_on_table(const struct dish *dish)
{
    semaphore_wait(semaphores, FREE_PLACES);

    table->places[table->next_put] = *dish;
    table->next_put = (table->next_put + 1) % table->size;

    semaphore_post(semaphores, DISHES_ON_TABLE);
}

static void take_from_table(struct dish *dish)
{
    semaphore_wait(semaphores, DISHES_ON_TABLE);

    *dish = table->places[table->next_take];
    table->next_take = (table->next_take + 1) % table->size;

    semaphore_post(semaphores, FREE_PLACES);
}

int main(int argc, char **argv)
{
    struct kitchen kitchen;
    load_kitchen(argc, argv, &kitchen);

    size_t table_bytes = sizeof(struct table) + kitchen.table_limit * sizeof(struct dish);
    int memory = shmget(IPC_PRIVATE, table_bytes, IPC_CREAT | 0600);
    if (memory < 0)
        die("shmget");

    table = shmat(memory, NULL, 0);
    if (table == (void *)-1)
        die("shmat");
    table->size = kitchen.table_limit;
    table->next_put = 0;
    table->next_take = 0;

    semaphores = semaphores_create(2);
    semaphore_set(semaphores, FREE_PLACES, kitchen.table_limit);
    semaphore_set(semaphores, DISHES_ON_TABLE, 0);

    run_workers(&kitchen, put_on_table, take_from_table);

    semaphores_remove(semaphores);
    shmdt(table);
    shmctl(memory, IPC_RMID, NULL);
    return 0;
}
