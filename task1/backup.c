#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int copied_count = 0;
static int error_count = 0;
static struct stat target_root;

static void report_error(const char *path, const char *action, int error)
{
    fprintf(stderr, "backup: %s: %s: %s\n", path, action, strerror(error));
    error_count++;
}

static int make_path(char *result, const char *dir, const char *name)
{
    int length = snprintf(result, PATH_MAX, "%s/%s", dir, name);
    if (length >= PATH_MAX) {
        report_error(result, "слишком длинный путь", ENAMETOOLONG);
        return -1;
    }
    return 0;
}

static int ensure_directory(const char *path, mode_t mode)
{
    if (mkdir(path, mode) == 0)
        return 0;
    if (errno != EEXIST) {
        report_error(path, "не удалось создать каталог", errno);
        return -1;
    }

    struct stat info;
    if (stat(path, &info) < 0 || !S_ISDIR(info.st_mode)) {
        report_error(path, "существует, но не является каталогом", ENOTDIR);
        return -1;
    }
    return 0;
}

static int is_backup_fresh(const char *compressed_path, const struct stat *source)
{
    struct stat backup;
    if (stat(compressed_path, &backup) < 0)
        return 0;
    return backup.st_mtime == source->st_mtime;
}

static int copy_file(const char *source_path, const char *target_path, const struct stat *source)
{
    int input = open(source_path, O_RDONLY);
    if (input < 0) {
        report_error(source_path, "не удалось открыть для чтения", errno);
        return -1;
    }

    int output = open(target_path, O_WRONLY | O_CREAT | O_TRUNC, source->st_mode & 0777);
    if (output < 0) {
        report_error(target_path, "не удалось создать копию", errno);
        close(input);
        return -1;
    }

    char buffer[64 * 1024];
    ssize_t bytes_read;
    int result = 0;

    while ((bytes_read = read(input, buffer, sizeof buffer)) > 0) {
        if (write(output, buffer, bytes_read) != bytes_read) {
            report_error(target_path, "ошибка записи", errno);
            result = -1;
            break;
        }
    }
    if (bytes_read < 0) {
        report_error(source_path, "ошибка чтения", errno);
        result = -1;
    }

    struct timespec times[2] = { source->st_atim, source->st_mtim };
    if (result == 0 && futimens(output, times) < 0) {
        report_error(target_path, "не удалось установить время изменения", errno);
        result = -1;
    }

    close(input);
    close(output);
    if (result < 0)
        unlink(target_path);
    return result;
}

static int compress(const char *path)
{
    pid_t pid = fork();
    if (pid < 0) {
        report_error(path, "fork", errno);
        return -1;
    }
    if (pid == 0) {
        execlp("gzip", "gzip", "-f", path, (char *)NULL);
        fprintf(stderr, "backup: не удалось запустить gzip: %s\n", strerror(errno));
        _exit(127);
    }

    int status;
    if (waitpid(pid, &status, 0) < 0) {
        report_error(path, "waitpid", errno);
        return -1;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "backup: %s: gzip завершился с ошибкой\n", path);
        error_count++;
        unlink(path);
        return -1;
    }
    return 0;
}

static void backup_file(const char *source_path, const char *target_path, const struct stat *source)
{
    char compressed_path[PATH_MAX];
    if (snprintf(compressed_path, sizeof compressed_path, "%s.gz", target_path) >= PATH_MAX) {
        report_error(target_path, "слишком длинный путь", ENAMETOOLONG);
        return;
    }

    if (is_backup_fresh(compressed_path, source))
        return;

    if (copy_file(source_path, target_path, source) < 0)
        return;
    if (compress(target_path) < 0)
        return;

    printf("скопирован: %s -> %s\n", source_path, compressed_path);
    copied_count++;
}

static int is_target_root(const struct stat *info)
{
    return info->st_dev == target_root.st_dev && info->st_ino == target_root.st_ino;
}

static void backup_directory(const char *source_dir, const char *target_dir, mode_t mode)
{
    if (ensure_directory(target_dir, mode) < 0)
        return;

    DIR *dir = opendir(source_dir);
    if (dir == NULL) {
        report_error(source_dir, "не удалось открыть каталог", errno);
        return;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        char source_path[PATH_MAX];
        char target_path[PATH_MAX];
        if (make_path(source_path, source_dir, entry->d_name) < 0
            || make_path(target_path, target_dir, entry->d_name) < 0)
            continue;

        struct stat info;
        if (lstat(source_path, &info) < 0) {
            report_error(source_path, "stat", errno);
            continue;
        }

        if (is_target_root(&info))
            continue;

        if (S_ISDIR(info.st_mode))
            backup_directory(source_path, target_path, info.st_mode & 0777);
        else if (S_ISREG(info.st_mode))
            backup_file(source_path, target_path, &info);
    }
    closedir(dir);
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Использование: %s <исходный_каталог> <каталог_назначения>\n", argv[0]);
        return 1;
    }
    const char *source_dir = argv[1];
    const char *target_dir = argv[2];

    struct stat source;
    if (stat(source_dir, &source) < 0) {
        report_error(source_dir, "исходный каталог недоступен", errno);
        return 1;
    }
    if (!S_ISDIR(source.st_mode)) {
        report_error(source_dir, "исходный путь не является каталогом", ENOTDIR);
        return 1;
    }
    if (ensure_directory(target_dir, 0755) < 0 || stat(target_dir, &target_root) < 0)
        return 1;

    backup_directory(source_dir, target_dir, source.st_mode & 0777);

    printf("Скопировано файлов: %d, ошибок: %d\n", copied_count, error_count);
    return error_count == 0 ? 0 : 1;
}
