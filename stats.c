#define _CRT_SECURE_NO_WARNINGS

/**
 * @file stats.c
 * @brief Аналитический модуль статистики (этап 4).
 *
 * Все вычислительные функции работают с интерфейсом
 * (const double* data, int n) — массив передаётся вызывающей
 * функцией. Печать вынесена в stats_print(): вычисления и вывод
 * разделены. Сортировка для медианы построена на функциях
 * лабораторного модуля массива.
 */

#include "stats.h"
#include "arrays.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

double stats_mean(const double* data, int n)
{
    if (data == NULL || n <= 0)
    {
        return 0.0; /* деления на ноль нет */
    }

    /* суммирование — функция лабораторного модуля */
    return sum_array(data, n) / (double)n;
}

/* Сортировка выбором на функциях лабораторной:
 * findMinimum возвращает минимум в хвосте a[i..n-1],
 * find_element находит его индекс (сравнение с эпсилон),
 * после чего минимум меняется местами с a[i]. */
static void sort_q(double* a, int n)
{
    int i;

    for (i = 0; i < n - 1; i++)
    {
        double m = findMinimum(a + i, n - i);
        int j = find_element(a + i, n - i, m);
        double tmp;

        if (j < 0)
        {
            return; /* элемент не найден — защита от выхода за границы */
        }

        tmp = a[i];

        a[i] = a[i + j];
        a[i + j] = tmp;
    }
}

double stats_median(const double* data, int n)
{
    double* sorted;
    int window, i;
    double result = 0.0;

    if (data == NULL || n <= 0)
    {
        return 0.0; /* обращения к data[0] нет */
    }

    /* Окно Q[1..STAT_N] согласно варианту А25 */
    window = (n < STAT_N) ? n : STAT_N;

    sorted = (double*)malloc((size_t)window * sizeof(double));

    if (sorted == NULL)
    {
        return 0.0;
    }

    for (i = 0; i < window; i++)
    {
        sorted[i] = data[i];
    }

    sort_q(sorted, window);

    if (window % 2 == 1)
    {
        result = sorted[window / 2];
    }
    else
    {
        result = (sorted[window / 2 - 1] + sorted[window / 2]) / 2.0;
    }

    free(sorted);

    return result;
}

int stats_count_above(const double* data, int n, double ucl)
{
    int count = 0;
    int i;

    if (data == NULL || n <= 0)
    {
        return 0;
    }

    for (i = 0; i < n; i++)
    {
        if (data[i] > ucl)
        {
            count++;
        }
    }

    return count;
}

double stats_above_fraction(const double* data, int n, double ucl)
{
    if (data == NULL || n <= 0)
    {
        return 0.0; /* деления на ноль нет */
    }

    return (double)stats_count_above(data, n, ucl) / (double)n;
}

void stats_print(const double* data, int n, double ucl)
{
    int window, above;

    if (data == NULL || n <= 0)
    {
        printf("Ошибка: нет данных для статистики (n = %d).\n", n);
        return;
    }

    window = (n < STAT_N) ? n : STAT_N;
    above = stats_count_above(data, n, ucl);

    printf("\n=== Итоговая статистика ===\n");
    printf("Обработано измерений: %d\n", n);
    printf("Массив Q: ");
    print_array(data, n);
    printf("Среднее Q (по всем %d значениям): %.4f\n",
        n, stats_mean(data, n));
    printf("Медиана Q (по Q[1..%d]): %.4f\n",
        window, stats_median(data, n));
    printf("Значений выше UCL (%.2f): %d\n", ucl, above);
    printf("Доля значений выше UCL: %.2f (%.2f%%)\n",
        stats_above_fraction(data, n, ucl),
        stats_above_fraction(data, n, ucl) * 100.0);
}

/* Диагностика: все функции модуля массива из лабораторной
 * работают с накопленным Q. */
void stats_demo(const DynArray* q)
{
    double* copy;
    double y;
    int n, i, idx, res_size;
    double tmp[5];
    double* res;

    if (q == NULL || q->n == 0)
    {
        printf("Диагностика: массив Q пуст.\n");
        return;
    }

    n = q->n;

    printf("\n=== Диагностика модуля массива ===\n");

    printf("print_array: массив Q:\n");
    print_array(q->data, n);

    printf("sum_array: сумма Q = %.4f\n", sum_array(q->data, n));

    printf("findMinimum: минимум Q = %.4f\n", findMinimum(q->data, n));

    idx = find_last_negative_multiple_of_3(q->data, n);

    if (idx != -1)
    {
        printf("find_last_negative_multiple_of_3: индекс %d\n", idx);
    }
    else
    {
        printf("find_last_negative_multiple_of_3: отрицательных, кратных 3, нет\n");
    }

    y = findMinimum(q->data, n);
    res = copy_until_y(q->data, n, y, &res_size);

    if (res != NULL)
    {
        printf("copy_until_y (до первого %.4f):\n", y);
        print_array(res, res_size);
        printf("Размер результата: %d\n", res_size);
        free(res);
    }
    else
    {
        printf("copy_until_y: минимум в начале — серия пустая\n");
    }

    copy = (double*)malloc((size_t)n * sizeof(double));

    if (copy != NULL)
    {
        for (i = 0; i < n; i++)
        {
            copy[i] = q->data[i];
        }

        subtractMinimum(copy, n);
        printf("subtractMinimum: массив Q - min(Q):\n");
        print_array(copy, n);

        free(copy);
    }

    printf("input_array: введите 5 чисел:\n");

    if (input_array(tmp, 5))
    {
        printf("Введённый массив:\n");
        print_array(tmp, 5);
    }
    else
    {
        printf("Ошибка ввода.\n");
    }

    printf("find_element: введите искомое значение Q: ");

    if (scanf("%lf", &y) == 1)
    {
        idx = find_element(q->data, n, y);

        if (idx != -1)
        {
            printf("Найдено по индексу %d (номер измерения %d)\n",
                idx, idx + 1);
        }
        else
        {
            printf("Такого значения Q нет.\n");
        }
    }
}
