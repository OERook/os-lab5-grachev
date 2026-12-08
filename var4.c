#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include <errno.h>
#include <limits.h>

typedef struct {
    char path[PATH_MAX];
    char name[NAME_MAX + 1];
    struct stat st;
} FileInfo;

typedef struct {
    FileInfo *items;
    size_t count;
    size_t capacity;
} FileList;

static int list_add(FileList *list, const char *path, const char *name, const struct stat *st) {
    if (list->count == list->capacity) {
        size_t new_cap = (list->capacity == 0) ? 64 : list->capacity * 2;
        FileInfo *tmp = realloc(list->items, new_cap * sizeof(FileInfo));
        if (tmp == NULL) {
            perror("Ошибка выделения памяти (realloc)");
            return -1;
        }
        list->items = tmp;
        list->capacity = new_cap;
    }

    FileInfo *item = &list->items[list->count++];
    snprintf(item->path, sizeof(item->path), "%s", path);
    snprintf(item->name, sizeof(item->name), "%s", name);
    item->st = *st;
    return 0;
}

static void collect_files(const char *dir_path, FileList *list) {
    DIR *dir = opendir(dir_path);
    if (dir == NULL) {
        fprintf(stderr, "Не удалось открыть каталог '%s': %s\n", dir_path, strerror(errno));
        return;
    }

    struct dirent *entry;
    while (1) {
        errno = 0;
        entry = readdir(dir);
        if (entry == NULL) {
            if (errno != 0) {
                fprintf(stderr, "Ошибка чтения каталога '%s': %s\n", dir_path, strerror(errno));
            }
            break;
        }

        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char full_path[PATH_MAX];
        int len = snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, entry->d_name);
        if (len < 0 || (size_t)len >= sizeof(full_path)) {
            fprintf(stderr, "Слишком длинный путь: %s/%s\n", dir_path, entry->d_name);
            continue;
        }

        struct stat st;
        if (lstat(full_path, &st) == -1) {
            fprintf(stderr, "Ошибка lstat для '%s': %s\n", full_path, strerror(errno));
            continue;
        }

        if (S_ISDIR(st.st_mode)) {
            collect_files(full_path, list);
        } else if (S_ISREG(st.st_mode)) {
            if (list_add(list, full_path, entry->d_name, &st) != 0) {
                break;
            }
        }
    }

    if (closedir(dir) == -1) {
        perror("Ошибка закрытия каталога");
    }
}

static int files_equal(const char *path1, const char *path2) {
    FILE *f1 = fopen(path1, "rb");
    if (f1 == NULL) {
        fprintf(stderr, "Не удалось открыть '%s': %s\n", path1, strerror(errno));
        return 0;
    }

    FILE *f2 = fopen(path2, "rb");
    if (f2 == NULL) {
        fprintf(stderr, "Не удалось открыть '%s': %s\n", path2, strerror(errno));
        fclose(f1);
        return 0;
    }

    unsigned char buf1[4096];
    unsigned char buf2[4096];
    int equal = 1;

    while (1) {
        size_t n1 = fread(buf1, 1, sizeof(buf1), f1);
        size_t n2 = fread(buf2, 1, sizeof(buf2), f2);

        if (n1 != n2 || memcmp(buf1, buf2, n1) != 0) {
            equal = 0;
            break;
        }
        if (n1 == 0) {
            break;
        }
    }

    if (ferror(f1) || ferror(f2)) {
        equal = 0;
    }

    fclose(f1);
    fclose(f2);
    return equal;
}

static void format_perms(mode_t mode, char out[10]) {
    out[0] = (mode & S_IRUSR) ? 'r' : '-';
    out[1] = (mode & S_IWUSR) ? 'w' : '-';
    out[2] = (mode & S_IXUSR) ? 'x' : '-';
    out[3] = (mode & S_IRGRP) ? 'r' : '-';
    out[4] = (mode & S_IWGRP) ? 'w' : '-';
    out[5] = (mode & S_IXGRP) ? 'x' : '-';
    out[6] = (mode & S_IROTH) ? 'r' : '-';
    out[7] = (mode & S_IWOTH) ? 'w' : '-';
    out[8] = (mode & S_IXOTH) ? 'x' : '-';
    out[9] = '\0';
}

static void print_file_info(FILE *stream, const char *label, const FileInfo *f) {
    char perms[10];
    format_perms(f->st.st_mode, perms);

    char date_str[64];
    struct tm *tm_info = localtime(&f->st.st_mtime);
    strftime(date_str, sizeof(date_str), "%Y-%m-%d %H:%M:%S", tm_info);

    fprintf(stream, "  [%s]\n", label);
    fprintf(stream, "    Имя:    %s (путь: %s)\n", f->name, f->path);
    fprintf(stream, "    Размер: %lld байт\n", (long long)f->st.st_size);
    fprintf(stream, "    Дата:   %s\n", date_str);
    fprintf(stream, "    Права:  %s (%04o)\n", perms, f->st.st_mode & 07777);
    fprintf(stream, "    Inode:  %lu\n", (unsigned long)f->st.st_ino);
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Использование: %s <каталог1> <каталог2> <файл_результата>\n", argv[0]);
        return 1;
    }

    FILE *out = fopen(argv[3], "w");
    if (out == NULL) {
        perror("Ошибка открытия файла результата");
        return 1;
    }

    FileList list1 = {NULL, 0, 0};
    FileList list2 = {NULL, 0, 0};

    collect_files(argv[1], &list1);
    collect_files(argv[2], &list2);

    size_t matches = 0;

    for (size_t i = 0; i < list1.count; i++) {
        for (size_t j = 0; j < list2.count; j++) {
            if (list1.items[i].st.st_size != list2.items[j].st.st_size) {
                continue;
            }

            if (files_equal(list1.items[i].path, list2.items[j].path)) {
                matches++;
                fprintf(stdout, "=== Совпадение #%zu ===\n", matches);
                print_file_info(stdout, "Каталог 1", &list1.items[i]);
                print_file_info(stdout, "Каталог 2", &list2.items[j]);
                fprintf(stdout, "\n");

                fprintf(out, "=== Совпадение #%zu ===\n", matches);
                print_file_info(out, "Каталог 1", &list1.items[i]);
                print_file_info(out, "Каталог 2", &list2.items[j]);
                fprintf(out, "\n");
            }
        }
    }

    if (matches == 0) {
        fprintf(stdout, "Совпадающих по содержимому файлов не найдено.\n");
        fprintf(out, "Совпадающих по содержимому файлов не найдено.\n");
    } else {
        fprintf(stdout, "Всего найдено совпадений: %zu. Результат сохранён в '%s'.\n", matches, argv[3]);
    }

    free(list1.items);
    free(list2.items);

    if (fclose(out) == EOF) {
        perror("Ошибка закрытия файла результата");
        return 1;
    }

    return 0;
}
