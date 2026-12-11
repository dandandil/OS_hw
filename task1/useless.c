#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAX_LINE 1024
#define MAX_ARGS 64

static void split_args(char *command, char **args)
{
    int count = 0;
    char *word = strtok(command, " \t\n");

    while (word != NULL && count < MAX_ARGS - 1) {
        args[count++] = word;
        word = strtok(NULL, " \t\n");
    }
    args[count] = NULL;
}

static int is_blank(const char *line)
{
    for (; *line != '\0'; line++) {
        if (*line != ' ' && *line != '\t' && *line != '\n')
            return 0;
    }
    return 1;
}

static void run_later(int delay, char *command, time_t start)
{
    char *args[MAX_ARGS];
    split_args(command, args);

    int seconds_left = delay - (int)(time(NULL) - start);
    if (seconds_left > 0)
        sleep(seconds_left);

    printf("useless: [%2ds] запуск: %s\n", delay, args[0]);
    fflush(stdout);

    execvp(args[0], args);
    fprintf(stderr, "useless: не удалось запустить %s: %s\n", args[0], strerror(errno));
    _exit(127);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Использование: %s <файл_с_расписанием>\n", argv[0]);
        return 1;
    }

    FILE *schedule = fopen(argv[1], "r");
    if (schedule == NULL) {
        fprintf(stderr, "useless: %s: %s\n", argv[1], strerror(errno));
        return 1;
    }

    time_t start = time(NULL);
    char line[MAX_LINE];
    int line_number = 0;

    while (fgets(line, sizeof line, schedule) != NULL) {
        line_number++;
        if (is_blank(line))
            continue;

        int delay;
        int command_start;
        if (sscanf(line, "%d %n", &delay, &command_start) != 1 || delay < 0
            || is_blank(line + command_start)) {
            fprintf(stderr, "useless: строка %d: ожидается «задержка команда»\n", line_number);
            continue;
        }

        pid_t pid = fork();
        if (pid < 0) {
            fprintf(stderr, "useless: fork: %s\n", strerror(errno));
            continue;
        }
        if (pid == 0)
            run_later(delay, line + command_start, start);
    }
    fclose(schedule);

    while (wait(NULL) > 0)
        ;
    return 0;
}
