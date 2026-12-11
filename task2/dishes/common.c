#include "common.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static time_t start_time;

void die(const char *what)
{
    perror(what);
    exit(1);
}

void read_exactly(int fd, void *buffer, size_t size)
{
    char *position = buffer;
    while (size > 0) {
        ssize_t received = read(fd, position, size);
        if (received < 0 && errno == EINTR)
            continue;
        if (received <= 0)
            die("read");
        position += received;
        size -= received;
    }
}

void write_exactly(int fd, const void *buffer, size_t size)
{
    const char *position = buffer;
    while (size > 0) {
        ssize_t sent = write(fd, position, size);
        if (sent < 0 && errno == EINTR)
            continue;
        if (sent <= 0)
            die("write");
        position += sent;
        size -= sent;
    }
}

static void load_list(const char *path, struct dish_list *list)
{
    FILE *file = fopen(path, "r");
    if (file == NULL)
        die(path);

    list->items = NULL;
    list->count = 0;

    struct dish_entry entry;
    int fields;
    memset(&entry, 0, sizeof entry);

    while ((fields = fscanf(file, "%31s %d", entry.name, &entry.value)) == 2) {
        if (entry.value < 0) {
            fprintf(stderr, "%s: запись %d: число не может быть отрицательным\n", path, list->count + 1);
            exit(1);
        }
        list->items = realloc(list->items, (list->count + 1) * sizeof *list->items);
        if (list->items == NULL)
            die("realloc");
        list->items[list->count++] = entry;
        memset(&entry, 0, sizeof entry);
    }

    if (fields != EOF) {
        fprintf(stderr, "%s: запись %d: ожидается «тип_посуды число»\n", path, list->count + 1);
        exit(1);
    }
    fclose(file);
}

static int read_table_limit(void)
{
    const char *text = getenv("TABLE_LIMIT");
    if (text == NULL) {
        fprintf(stderr, "Не задана переменная окружения TABLE_LIMIT\n");
        exit(1);
    }

    char *end;
    long limit = strtol(text, &end, 10);
    if (*text == '\0' || *end != '\0' || limit <= 0 || limit > MAX_TABLE_LIMIT) {
        fprintf(stderr, "TABLE_LIMIT должна быть целым числом от 1 до %d\n", MAX_TABLE_LIMIT);
        exit(1);
    }
    return (int)limit;
}

void load_kitchen(int argc, char **argv, struct kitchen *kitchen)
{
    if (argc != 4) {
        fprintf(stderr, "Использование: TABLE_LIMIT=N %s <время_мытья> <время_вытирания> <грязная_посуда>\n",
                argv[0]);
        exit(1);
    }

    kitchen->table_limit = read_table_limit();
    load_list(argv[1], &kitchen->wash_times);
    load_list(argv[2], &kitchen->dry_times);
    load_list(argv[3], &kitchen->dirty_dishes);

    setvbuf(stdout, NULL, _IOLBF, 0);
    start_time = time(NULL);
}

static int find_seconds(const struct dish_list *times, const char *name)
{
    for (int i = 0; i < times->count; i++) {
        if (strcmp(times->items[i].name, name) == 0)
            return times->items[i].value;
    }
    return -1;
}

static void say(const char *who, const char *format, ...)
{
    char message[256];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof message, format, args);
    va_end(args);

    printf("[%3lds] %s %s\n", (long)(time(NULL) - start_time), who, message);
}

static void washer(const struct kitchen *kitchen, put_on_table_fn put_on_table)
{
    for (int i = 0; i < kitchen->dirty_dishes.count; i++) {
        const struct dish_entry *batch = &kitchen->dirty_dishes.items[i];
        int wash_seconds = find_seconds(&kitchen->wash_times, batch->name);

        if (wash_seconds < 0 || find_seconds(&kitchen->dry_times, batch->name) < 0) {
            say("Мойщик:", "не знает времени для «%s», пропускает %d шт.", batch->name, batch->value);
            continue;
        }

        for (int n = 0; n < batch->value; n++) {
            struct dish dish = { 0 };
            strcpy(dish.name, batch->name);

            say("Мойщик:", "моет %s", dish.name);
            sleep(wash_seconds);
            say("Мойщик:", "вымыл %s", dish.name);
            put_on_table(&dish);
            say("Мойщик:", "поставил %s на стол", dish.name);
        }
    }

    struct dish end = { END_OF_WORK };
    put_on_table(&end);
    say("Мойщик:", "вся посуда вымыта");
}

static void dryer(const struct kitchen *kitchen, take_from_table_fn take_from_table)
{
    for (;;) {
        struct dish dish;
        take_from_table(&dish);
        if (strcmp(dish.name, END_OF_WORK) == 0)
            break;

        say("Вытиральщик:", "взял со стола %s, вытирает", dish.name);
        sleep(find_seconds(&kitchen->dry_times, dish.name));
        say("Вытиральщик:", "вытер %s", dish.name);
    }
    say("Вытиральщик:", "вся посуда вытерта");
}

void run_workers(const struct kitchen *kitchen, put_on_table_fn put, take_from_table_fn take)
{
    say("Ресторан:", "на столе помещается %d предм.", kitchen->table_limit);

    pid_t washer_pid = fork();
    if (washer_pid < 0)
        die("fork");
    if (washer_pid == 0) {
        washer(kitchen, put);
        exit(0);
    }

    pid_t dryer_pid = fork();
    if (dryer_pid < 0)
        die("fork");
    if (dryer_pid == 0) {
        dryer(kitchen, take);
        exit(0);
    }

    waitpid(washer_pid, NULL, 0);
    waitpid(dryer_pid, NULL, 0);
}
