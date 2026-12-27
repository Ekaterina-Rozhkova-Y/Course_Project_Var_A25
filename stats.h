/**
 * @file stats.h
 * @brief Аналитический модуль статистики (этап 4).
 *
 * Интерфейс модуля — массив накопленных Q и количество элементов n:
 * все статистические функции принимают (const double* data, int n)
 * и обрабатывают n <= 0 (не читают data[0], не делят на ноль).
 */
#ifndef STATS_H
#define STATS_H

#include "arrays.h"

 /** Размер окна медианы Q[1..20] согласно варианту А25. */
#define STAT_N 20

/** Среднее арифметическое по всем n значениям массива. */
double stats_mean(const double* data, int n);

/**
 * Медиана по окну Q[1..STAT_N] (первые min(n, STAT_N) значений) —
 * по варианту А25. Сортировка копии выполняется выбором на функциях
 * лабораторного модуля массива (findMinimum + find_element).
 */
double stats_median(const double* data, int n);

/** Количество значений, строго превышающих ucl. */
int stats_count_above(const double* data, int n, double ucl);

/** Доля значений выше UCL: count(q > ucl) / n. */
double stats_above_fraction(const double* data, int n, double ucl);

/**
 * Печать итоговой статистики. Только вывод: значения вычисляются
 * вызовами функций выше; при n <= 0 печатает сообщение об ошибке.
 */
void stats_print(const double* data, int n, double ucl);

/** Диагностика: демонстрация всех функций модуля массива на накопленном Q. */
void stats_demo(const DynArray* q);

#endif /* STATS_H */
