#include "common.h"

#include <errno.h>
#include <sys/ipc.h>
#include <sys/msg.h>

enum { DISH_MESSAGE = 1, FREE_PLACE_MESSAGE = 2 };

struct table_message {
    long type;
    struct dish dish;
};

static int queue;

static void send_message(long type, const struct dish *dish)
{
    struct table_message message = { .type = type };
    if (dish != NULL)
        message.dish = *dish;

    while (msgsnd(queue, &message, sizeof message.dish, 0) < 0) {
        if (errno != EINTR)
            die("msgsnd");
    }
}

static void receive_message(long type, struct dish *dish)
{
    struct table_message message;
    while (msgrcv(queue, &message, sizeof message.dish, type, 0) < 0) {
        if (errno != EINTR)
            die("msgrcv");
    }

    if (dish != NULL)
        *dish = message.dish;
}

static void put_on_table(const struct dish *dish)
{
    receive_message(FREE_PLACE_MESSAGE, NULL);
    send_message(DISH_MESSAGE, dish);
}

static void take_from_table(struct dish *dish)
{
    receive_message(DISH_MESSAGE, dish);
    send_message(FREE_PLACE_MESSAGE, NULL);
}

int main(int argc, char **argv)
{
    struct kitchen kitchen;
    load_kitchen(argc, argv, &kitchen);

    queue = msgget(IPC_PRIVATE, IPC_CREAT | 0600);
    if (queue < 0)
        die("msgget");

    for (int i = 0; i < kitchen.table_limit; i++)
        send_message(FREE_PLACE_MESSAGE, NULL);

    run_workers(&kitchen, put_on_table, take_from_table);

    msgctl(queue, IPC_RMID, NULL);
    return 0;
}
