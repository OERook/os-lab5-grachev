#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

#define CTRL_F 6

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Использование: %s <имя_файла>\n", argv[0]);
        return 1;
    }

    FILE *fp = fopen(argv[1], "w");
    if (fp == NULL) {
        perror("Ошибка открытия файла");
        return 1;
    }

    struct termios old_tio, new_tio;
    int is_tty = isatty(STDIN_FILENO);
    if (is_tty) {
        tcgetattr(STDIN_FILENO, &old_tio);
        new_tio = old_tio;
        new_tio.c_lflag &= ~ICANON;
        tcsetattr(STDIN_FILENO, TCSANOW, &new_tio);
    }

    printf("Вводите текст. Для сохранения и выхода нажмите Ctrl+F:\n");

    int ch;
    while ((ch = getc(stdin)) != EOF) {
        if (ch == CTRL_F) {
            break;
        }
        if (fputc(ch, fp) == EOF) {
            perror("\nОшибка записи в файл");
            if (is_tty) tcsetattr(STDIN_FILENO, TCSANOW, &old_tio);
            fclose(fp);
            return 1;
        }
    }

    if (is_tty) {
        tcsetattr(STDIN_FILENO, TCSANOW, &old_tio);
    }

    if (ferror(stdin)) {
        perror("\nОшибка чтения со стандартного ввода");
        fclose(fp);
        return 1;
    }

    if (fclose(fp) == EOF) {
        perror("\nОшибка закрытия файла");
        return 1;
    }

    printf("\nТекст успешно записан в '%s'.\n", argv[1]);
    return 0;
}
