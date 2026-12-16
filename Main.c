/**
 * @file Main.c
 * @brief Точка входа: диспетчер меню и вызовы функций модуля.
 */
#define _CRT_SECURE_NO_WARNINGS
#include "Header.h"

int main(int argc, char* argv[])
{
    ControlParams params;
    int mode;

    setlocale(LC_ALL, "Russian");
    params_init(&params);

    printf("Программа мониторинга реактора: температура сырья\n");

    for (;;) {
        mode = menu_select();
        if (mode < 0) continue;

        switch (mode) {
        case 0:
            return 0;

        case 1:
            params_print(&params);
            break;

        case 2:
            printf("Введите измерения (для выхода введите: exit):\n");
            process_stream(stdin, "ручной ввод", &params);
            break;

        case 3: {
            const char* fname;
            FILE* f = NULL;

            if (argc >= 2) {
                fname = argv[1];
            }
            else {
                static char buf[256];
                printf("Имя файла (\"-\" для stdin): ");
                if (scanf("%255s", buf) != 1) {
                    fprintf(stderr, "Ошибка ввода!\n");
                    break;
                }
                {
                    int c;
                    while ((c = getchar()) != '\n' && c != EOF) {}
                }
                fname = buf;
            }

            if (strcmp(fname, "-") == 0) {
                process_stream(stdin, "stdin", &params);
                break;
            }

            f = fopen(fname, "rt");
            if (f == NULL) {
                fprintf(stderr, "Ошибка: не удалось открыть файл %s\n", fname);
                break;
            }
            process_stream(f, fname, &params);
            fclose(f);
            break;
        }

        case 4:
            params_set_ucl(&params);
            break;

        case 5:
            params_set_borders(&params);
            break;

        case 6:
            params_set_range(&params);
            break;

        default:
            fprintf(stderr, "Неверный пункт меню!\n");
            break;
        }
    }
}