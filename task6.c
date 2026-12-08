#include <stdio.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <unistd.h>

static int list_directory(const char *path) {
    DIR *dir = opendir(path);
    if (dir == NULL) {
        perror("Ошибка открытия каталога");
        return -1;
    }

    printf("=== Содержимое каталога: %s ===\n", path);

    struct dirent *entry;
    while (1) {
        errno = 0;
        entry = readdir(dir);
        if (entry == NULL) {
            if (errno != 0) {
                perror("Ошибка чтения каталога");
                closedir(dir);
                return -1;
            }
            break;
        }
        printf("  %s\n", entry->d_name);
    }

    if (closedir(dir) == -1) {
        perror("Ошибка закрытия каталога");
        return -1;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Использование: %s <каталог>\n", argv[0]);
        return 1;
    }

    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("Ошибка получения текущего каталога (getcwd)");
        return 1;
    }

    int err = 0;
    if (list_directory(cwd) != 0) {
        err = 1;
    }

    printf("\n");

    if (list_directory(argv[1]) != 0) {
        err = 1;
    }

    return err;
}
