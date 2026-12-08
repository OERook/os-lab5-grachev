#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

static void wait_any_key(void) {
    struct termios old_tio, new_tio;
    if (isatty(STDIN_FILENO)) {
        tcgetattr(STDIN_FILENO, &old_tio);
        new_tio = old_tio;
        new_tio.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &new_tio);

        getc(stdin);

        tcsetattr(STDIN_FILENO, TCSANOW, &old_tio);
    } else {
        getc(stdin);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Использование: %s <имя_файла> <N_строк (0 - всё сразу)>\n", argv[0]);
        return 1;
    }

    char *endptr = NULL;
    long n_lines = strtol(argv[2], &endptr, 10);
    if (*endptr != '\0' || n_lines < 0) {
        fprintf(stderr, "Ошибка: N должно быть целым неотрицательным числом.\n");
        return 1;
    }

    FILE *fp = fopen(argv[1], "r");
    if (fp == NULL) {
        perror("Ошибка открытия файла");
        return 1;
    }

    int ch;
    long current_lines = 0;

    while ((ch = fgetc(fp)) != EOF) {
        if (putc(ch, stdout) == EOF) {
            perror("Ошибка вывода на экран");
            fclose(fp);
            return 1;
        }

        if (n_lines > 0 && ch == '\n') {
            current_lines++;
            if (current_lines == n_lines) {
                printf("--- Нажмите любую клавишу для продолжения ---");
                fflush(stdout);
                wait_any_key();
                printf("\r                                            \r");
                current_lines = 0;
            }
        }
    }

    if (ferror(fp)) {
        perror("Ошибка чтения файла");
        fclose(fp);
        return 1;
    }

    if (fclose(fp) == EOF) {
        perror("Ошибка закрытия файла");
        return 1;
    }

    return 0;
}
