#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

#define NAME_SIZE 32
#define MAX_TABLE_LIMIT 100
#define END_OF_WORK ""

struct dish {
    char name[NAME_SIZE];
};

struct dish_entry {
    char name[NAME_SIZE];
    int value;
};

struct dish_list {
    struct dish_entry *items;
    int count;
};

struct kitchen {
    struct dish_list wash_times;
    struct dish_list dry_times;
    struct dish_list dirty_dishes;
    int table_limit;
};

typedef void (*put_on_table_fn)(const struct dish *dish);
typedef void (*take_from_table_fn)(struct dish *dish);

void load_kitchen(int argc, char **argv, struct kitchen *kitchen);
void run_workers(const struct kitchen *kitchen, put_on_table_fn put, take_from_table_fn take);

void die(const char *what);
void read_exactly(int fd, void *buffer, size_t size);
void write_exactly(int fd, const void *buffer, size_t size);

#endif
