#include <stdio.h>
#include <sys/stat.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Использование: %s <исходный_файл> <файл_назначения>\n", argv[0]);
        return 1;
    }

    struct stat st;
    if (stat(argv[1], &st) == -1) {
        perror("Ошибка stat для исходного файла");
        return 1;
    }

    FILE *src = fopen(argv[1], "rb");
    if (src == NULL) {
        perror("Ошибка открытия исходного файла");
        return 1;
    }

    FILE *dst = fopen(argv[2], "wb");
    if (dst == NULL) {
        perror("Ошибка создания файла назначения");
        fclose(src);
        return 1;
    }

    int ch;
    while ((ch = fgetc(src)) != EOF) {
        if (fputc(ch, dst) == EOF) {
            perror("Ошибка записи в файл назначения");
            fclose(src);
            fclose(dst);
            return 1;
        }
    }

    if (ferror(src)) {
        perror("Ошибка чтения исходного файла");
        fclose(src);
        fclose(dst);
        return 1;
    }

    if (fclose(src) == EOF) {
        perror("Ошибка закрытия исходного файла");
        fclose(dst);
        return 1;
    }

    if (fclose(dst) == EOF) {
        perror("Ошибка закрытия файла назначения");
        return 1;
    }

    if (chmod(argv[2], st.st_mode & 07777) == -1) {
        perror("Ошибка копирования прав доступа (chmod)");
        return 1;
    }

    printf("Файл '%s' успешно скопирован в '%s' с правами %04o.\n",
           argv[1], argv[2], st.st_mode & 07777);
    return 0;
}
