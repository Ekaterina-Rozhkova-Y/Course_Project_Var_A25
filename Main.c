#define _CRT_SECURE_NO_WARNINGS

/**
 * @file Main.c
 * @brief Точка входа: диспетчер меню.
 *
 * Вызывающая функция владеет массивом накопленных Q: создаёт его,
 * передаёт в функции мониторинга, а после завершения прогона
 * передаёт массив и n статистическим функциям и освобождает память.
 */

#include "Header.h"
#include "stats.h"

#include <stdio.h>
#include <stdlib.h>
#include <locale.h>

 /* Вывод результатов прогона: вызывающая функция передаёт массив
  * и n статистическим функциям после завершения мониторинга. */
static void report_run(const DynArray* q, const ControlParams* p, int skipped)
{
    if (q->n == 0)
    {
        fprintf(stderr,
            "Корректных значений нет — статистика не вычисляется\n");
    }
    else
    {
        stats_print(q->data, q->n, (double)p->ucl);
    }

    if (skipped > 0)
    {
        printf("Пропущено записей (вне диапазона): %d\n", skipped);
    }
}

int main(int argc, char* argv[])
{
    ControlParams params;
    DynArray q;
    int mode;

    setlocale(LC_ALL, "Russian");
    params_init(&params);
    dyn_init(&q);

    printf("Программа мониторинга реактора: температура сырья\n");

    for (;;)
    {
        mode = menu_select();

        if (mode < 0)
        {
            continue;
        }

        switch (mode)
        {
        case 0:
            dyn_free(&q);
            return 0;

        case 1:
            params_print(&params);
            break;

        case 2: {
            int skipped = 0;
            q.n = 0;
            manual_input(&params, &q, &skipped);
            report_run(&q, &params, skipped);
            break;
        }

        case 3: {
            char buf[256];
            const char* fname;
            int skipped = 0;
            q.n = 0;

            if (argc >= 2)
            {
                fname = argv[1];
            }
            else
            {
                printf("Имя файла (\"-\" для stdin): ");

                if (scanf("%255s", buf) != 1)
                {
                    fprintf(stderr, "Ошибка ввода!\n");
                    break;
                }

                fname = buf;
            }

            process_file(fname, &params, &q, &skipped);
            report_run(&q, &params, skipped);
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

        case 7:
            stats_demo(&q);
            break;

        default:
            fprintf(stderr, "Неверный пункт меню!\n");
            break;
        }
    }
}
