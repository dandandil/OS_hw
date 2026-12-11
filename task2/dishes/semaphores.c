#include "semaphores.h"
#include "common.h"

#include <errno.h>
#include <sys/ipc.h>
#include <sys/sem.h>

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

int semaphores_create(int count)
{
    int set = semget(IPC_PRIVATE, count, IPC_CREAT | 0600);
    if (set < 0)
        die("semget");
    return set;
}

void semaphore_set(int set, int number, int value)
{
    union semun argument = { .val = value };
    if (semctl(set, number, SETVAL, argument) < 0)
        die("semctl");
}

static void semaphore_change(int set, int number, int delta)
{
    struct sembuf operation = { .sem_num = number, .sem_op = delta, .sem_flg = 0 };
    while (semop(set, &operation, 1) < 0) {
        if (errno != EINTR)
            die("semop");
    }
}

void semaphore_wait(int set, int number)
{
    semaphore_change(set, number, -1);
}

void semaphore_post(int set, int number)
{
    semaphore_change(set, number, +1);
}

void semaphores_remove(int set)
{
    semctl(set, 0, IPC_RMID);
}
