#define _CRT_SECURE_NO_WARNINGS

/**
 * @file Function.c
 * @brief Модули настроек и потокового мониторинга.
 *
 * Мониторинг только наполняет массив Q (DynArray из лабораторного
 * модуля) и возвращает его вызывающей функции; вычисление и вывод
 * статистики выполняются статистическим модулем по интерфейсу
 * (const double* data, int n).
 */

#include "Header.h"
#include "stats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

 /* ============================================================
  * Модуль настроек
  * ============================================================ */

void params_init(ControlParams* p)
{
    if (p == NULL)
    {
        return;
    }

    p->ucl = 64.32f;
    p->border_low = 25.0f;
    p->border_high = 45.0f;
    p->x_min = 10.0f;
    p->x_max = 70.0f;
}

void params_print(const ControlParams* p)
{
    if (p == NULL)
    {
        return;
    }

    printf("Текущие параметры контроля:\n");
    printf("  UCL          = %.2f\n", p->ucl);
    printf("  BORDER_LOW   = %.2f (граница нормы по X)\n", p->border_low);
    printf("  BORDER_HIGH  = %.2f (граница нормы по X)\n", p->border_high);
    printf("  X_MIN..X_MAX = %.2f..%.2f (допустимый диапазон X)\n",
        p->x_min, p->x_max);
}

int params_set_ucl(ControlParams* p)
{
    double v;

    if (p == NULL)
    {
        return 0;
    }

    printf("Введите новое значение UCL: ");

    if (scanf("%lf", &v) != 1)
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
        fprintf(stderr, "Ошибка: нечисловой ввод, UCL не изменён\n");
        return 0;
    }

    if (v <= 0.0)
    {
        fprintf(stderr, "Ошибка: UCL должен быть положительным\n");
        return 0;
    }

    p->ucl = (float)v;

    printf("UCL обновлён: %.2f\n", p->ucl);

    return 1;
}

int params_set_borders(ControlParams* p)
{
    double lo, hi;

    if (p == NULL)
    {
        return 0;
    }

    printf("Введите новые границы нормы BORDER_LOW и BORDER_HIGH: ");

    if (scanf("%lf %lf", &lo, &hi) != 2)
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
        fprintf(stderr, "Ошибка: нечисловой ввод, границы не изменены\n");
        return 0;
    }

    /* Связная проверка: границы нормы упорядочены и лежат внутри
     * диапазона X, иначе формула Q некорректна (корень из
     * отрицательного числа). */
    if (lo >= hi || lo < p->x_min || hi > p->x_max)
    {
        fprintf(stderr,
            "Ошибка: требуется BORDER_LOW < BORDER_HIGH и обе границы "
            "внутри [%.2f; %.2f]\n", p->x_min, p->x_max);
        return 0;
    }

    p->border_low = (float)lo;
    p->border_high = (float)hi;

    printf("Границы нормы обновлены: %.2f..%.2f\n", lo, hi);

    return 1;
}

int params_set_range(ControlParams* p)
{
    double mn, mx;

    if (p == NULL)
    {
        return 0;
    }

    printf("Введите новый диапазон X_MIN и X_MAX: ");

    if (scanf("%lf %lf", &mn, &mx) != 2)
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
        fprintf(stderr, "Ошибка: нечисловой ввод, диапазон не изменён\n");
        return 0;
    }

    /* Связная проверка: новый диапазон содержит текущие границы
     * нормы, чтобы формула Q оставалась корректной. */
    if (mn >= mx || mn > p->border_low || mx < p->border_high)
    {
        fprintf(stderr,
            "Ошибка: требуется X_MIN < X_MAX и диапазон содержит "
            "границы нормы [%.2f; %.2f]\n",
            p->border_low, p->border_high);
        return 0;
    }

    p->x_min = (float)mn;
    p->x_max = (float)mx;

    printf("Диапазон X обновлён: %.2f..%.2f\n", mn, mx);

    return 1;
}

/* ============================================================
 * Модуль мониторинга (потоковая обработка)
 * ============================================================ */

float compute_q(float x, const ControlParams* p)
{
    float lo = p->border_low;
    float hi = p->border_high;

    if (x < lo)
    {
        return 3.0f * (x - lo) + 10.0f;
    }

    if (x <= hi)
    {
        return 2.0f * sqrtf(x - lo) + 45.0f;
    }

    return (x - hi) * (x - hi) / 4.0f + 55.0f;
}

ProcessState check_control(float q, const ControlParams* p)
{
    return (q > p->ucl) ? STATE_ABOVE_UCL : STATE_OK;
}

void print_measurement(int idx, float x, float q, float ucl, ProcessState state)
{
    printf("N=%d | X = %8.2f | Q = %8.2f | UCL = %.2f | %s\n",
        idx, x, q, ucl,
        (state == STATE_ABOVE_UCL) ? "ВЫШЕ НОРМЫ" : "в пределах нормы");
}

int handle_measurement(float x, const ControlParams* p, DynArray* q, int idx)
{
    float cur_q;

    if (p == NULL || q == NULL)
    {
        return 0;
    }

    /* Значение вне диапазона пропускается (не участвует ни в Q,
     * ни в контроле, ни в статистике). */
    if (x < p->x_min || x > p->x_max)
    {
        fprintf(stderr, "Пропуск: X = %.2f вне диапазона [%.2f; %.2f]\n",
            x, p->x_min, p->x_max);
        return 0;
    }

    cur_q = compute_q(x, p);
    print_measurement(idx, x, cur_q, p->ucl, check_control(cur_q, p));

    /* Накопление Q в массиве (ёмкость растёт удвоением). */
    if (dyn_push(q, (double)cur_q) != 0)
    {
        fprintf(stderr, "Ошибка памяти: значение Q не добавлено в массив\n");
        return 0;
    }

    return 1;
}

int process_stream(FILE* in, const char* name, const ControlParams* p,
    DynArray* q, int* skipped)
{
    float x;
    int idx = 0;
    int skip = 0;

    if (in == NULL || p == NULL || q == NULL || skipped == NULL)
    {
        return -1;
    }

    if (name != NULL)
    {
        printf("Источник: %s\n", name);
    }

    /* Потоковое чтение: файл не загружается в память целиком,
     * числа читаются по одному до EOF или нечислового токена. */
    while (fscanf(in, "%f", &x) == 1)
    {
        if (idx >= MAX_N)
        {
            fprintf(stderr,
                "Достигнут предел количества измерений N=%d\n", MAX_N);
            break;
        }

        idx++;

        if (handle_measurement(x, p, q, idx))
        {
            continue;
        }

        skip++;
    }

    *skipped = skip;

    /* Мониторинг не печатает статистику: массив и n отдаются
     * вызывающей функции. */
    return (q->n > 0) ? 0 : -1;
}

int manual_input(const ControlParams* p, DynArray* q, int* skipped)
{
    char token[256];
    float x;
    int idx = 0;
    int skip = 0;

    if (p == NULL || q == NULL || skipped == NULL)
    {
        return -1;
    }

    printf("Ручной ввод: вводите измерения X по одному.\n");
    printf("Слово \"exit\" завершает ввод.\n");

    for (;;)
    {
        if (idx >= MAX_N)
        {
            fprintf(stderr,
                "Достигнут предел количества измерений N=%d\n", MAX_N);
            break;
        }

        printf("X (или exit): ");

        if (scanf("%255s", token) != 1)
        {
            break;
        }

        if (strcmp(token, "exit") == 0)
        {
            break;
        }

        if (sscanf(token, "%f", &x) != 1)
        {
            fprintf(stderr, "Предупреждение: \"%s\" — не число, пропущено\n",
                token);
            skip++;
            continue;
        }

        idx++;

        if (handle_measurement(x, p, q, idx))
        {
            continue;
        }

        skip++;
    }

    *skipped = skip;

    return (q->n > 0) ? 0 : -1;
}

int process_file(const char* fname, const ControlParams* p,
    DynArray* q, int* skipped)
{
    FILE* f;
    int rc;

    if (fname == NULL || p == NULL || q == NULL || skipped == NULL)
    {
        return -1;
    }

    if (strcmp(fname, "-") == 0)
    {
        return process_stream(stdin, "stdin", p, q, skipped);
    }

    f = fopen(fname, "r");

    if (f == NULL)
    {
        fprintf(stderr, "Ошибка: файл \"%s\" не открывается\n", fname);
        return -1;
    }

    rc = process_stream(f, fname, p, q, skipped);
    fclose(f);

    return rc;
}

int menu_select(void)
{
    int item;

    printf("\n===== Мониторинг реактора =====\n");
    printf("1 - Текущие параметры контроля\n");
    printf("2 - Ручной ввод измерений\n");
    printf("3 - Обработка файла измерений\n");
    printf("4 - Изменить UCL\n");
    printf("5 - Изменить границы нормы\n");
    printf("6 - Изменить диапазон X\n");
    printf("7 - Диагностика модуля массива\n");
    printf("0 - Выход\n");
    printf("Ваш выбор: ");

    if (scanf("%d", &item) != 1)
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
        fprintf(stderr, "Ошибка: неверный пункт меню\n");
        return -1;
    }

    return item;
}
