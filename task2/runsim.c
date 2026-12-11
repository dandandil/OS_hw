#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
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

static int collect_finished(void)
{
    int finished = 0;
    while (waitpid(-1, NULL, WNOHANG) > 0)
        finished++;
    return finished;
}

static int parse_limit(const char *text)
{
    char *end;
    long limit = strtol(text, &end, 10);
    if (*text == '\0' || *end != '\0' || limit <= 0 || limit > 10000)
        return -1;
    return (int)limit;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Использование: %s N\n", argv[0]);
        return 1;
    }

    int limit = parse_limit(argv[1]);
    if (limit < 0) {
        fprintf(stderr, "runsim: N должно быть положительным целым числом\n");
        return 1;
    }

    int running = 0;
    char line[MAX_LINE];

    while (fgets(line, sizeof line, stdin) != NULL) {
        running -= collect_finished();

        char *args[MAX_ARGS];
        split_args(line, args);
        if (args[0] == NULL)
            continue;

        if (running >= limit) {
            fprintf(stderr, "runsim: уже работает %d из %d команд, %s не запущена\n",
                    running, limit, args[0]);
            continue;
        }

        pid_t pid = fork();
        if (pid < 0) {
            fprintf(stderr, "runsim: fork: %s\n", strerror(errno));
            continue;
        }
        if (pid == 0) {
            execvp(args[0], args);
            fprintf(stderr, "runsim: не удалось запустить %s: %s\n", args[0], strerror(errno));
            _exit(127);
        }
        running++;
    }
    return 0;
}
