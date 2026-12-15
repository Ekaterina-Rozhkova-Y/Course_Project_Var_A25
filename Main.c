/**
 * @file Main.c
 * @brief Главное меню, настройки и запуск потоковой обработки.
 */
#define _CRT_SECURE_NO_WARNINGS
#include "Header.h"

 /** Глобальные параметры контроля, изменяемые через меню. */
static ControlParams g_params;

/**
 * @brief Выводит главное меню программы.
 */
static void print_menu(void)
{
    printf("\n=== МЕНЮ ===\n");
    printf("1 - Показать текущие настройки\n");
    printf("2 - Ввести измерения вручную\n");
    printf("3 - Прочитать измерения из файла\n");
    printf("4 - Изменить верхнюю границу (UCL)\n");
    printf("5 - Изменить границы нормы (BORDER_LOW, BORDER_HIGH)\n");
    printf("6 - Изменить минимальную и максимальную температуру\n");
    printf("0 - Выход\n");
    printf("Выбор: ");
}

/**
 * @brief Выводит текущие значения параметров контроля.
 */
static void print_params(void)
{
    printf("\nТекущие настройки:\n");
    printf("  Верхняя граница (UCL)                = %.2f\n", g_params.ucl);
    printf("  Нижняя граница нормы (BORDER_LOW)    = %.2f\n", g_params.border_low);
    printf("  Верхняя граница нормы (BORDER_HIGH)  = %.2f\n", g_params.border_high);
    printf("  Минимальная температура (X_MIN)      = %.2f\n", g_params.x_min);
    printf("  Максимальная температура (X_MAX)     = %.2f\n", g_params.x_max);
}

/**
 * @brief Точка входа программы.
 * @param argc Количество аргументов командной строки.
 * @param argv Массив аргументов; argv[1] может задавать имя файла.
 * @return 0 при нормальном завершении, 1 при ошибке ввода.
 */
int main(int argc, char* argv[])
{
    int mode;

    setlocale(LC_ALL, "Russian");
    params_init(&g_params);

    printf("Программа мониторинга реактора: температура сырья\n");

    for (;;) {
        print_menu();
        if (scanf("%d", &mode) != 1) {
            fprintf(stderr, "Ошибка ввода!\n");
            return 1;
        }

        {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
        }

        switch (mode) {
        case 0:
            return 0;

        case 1:
            print_params();
            break;

        case 2:
            printf("Введите измерения (для выхода введите: exit):\n");
            process_stream(stdin, "ручной ввод", &g_params);
            break;

        case 3: {
            const char* fname;
            FILE* f;

            if (argc >= 2) {
                fname = argv[1];
            }
            else {
                static char buf[256];
                printf("Имя файла: ");
                if (scanf("%255s", buf) != 1) {
                    fprintf(stderr, "Ошибка ввода!\n");
                    break;
                }
                fname = buf;
            }

            f = fopen(fname, "rt");
            if (f == NULL) {
                fprintf(stderr, "Ошибка: не удалось открыть файл %s\n", fname);
                break;
            }
            process_stream(f, fname, &g_params);
            fclose(f);
            break;
        }

        case 4:
            printf("Новое значение UCL: ");
            if (scanf("%f", &g_params.ucl) != 1)
                fprintf(stderr, "Ошибка ввода!\n");
            break;

        case 5:
            printf("Новая нижняя граница нормы (BORDER_LOW): ");
            if (scanf("%f", &g_params.border_low) != 1) {
                fprintf(stderr, "Ошибка ввода!\n");
                break;
            }
            printf("Новая верхняя граница нормы (BORDER_HIGH): ");
            if (scanf("%f", &g_params.border_high) != 1) {
                fprintf(stderr, "Ошибка ввода!\n");
                break;
            }
            if (g_params.border_low >= g_params.border_high) {
                fprintf(stderr, "Ошибка: BORDER_LOW должен быть меньше BORDER_HIGH!\n");
                params_init(&g_params);
            }
            break;

        case 6:
            printf("Новая минимальная температура: ");
            if (scanf("%f", &g_params.x_min) != 1) {
                fprintf(stderr, "Ошибка ввода!\n");
                break;
            }
            printf("Новая максимальная температура: ");
            if (scanf("%f", &g_params.x_max) != 1) {
                fprintf(stderr, "Ошибка ввода!\n");
                break;
            }
            if (g_params.x_min >= g_params.x_max) {
                fprintf(stderr, "Ошибка: X_MIN должен быть меньше X_MAX!\n");
                params_init(&g_params);
            }
            break;

        default:
            fprintf(stderr, "Неверный пункт меню!\n");
            break;
        }
    }
}