#define _CRT_SECURE_NO_WARNINGS

/**
 * @file arrays.c
 * @brief ћодуль "ƒинамический массив" (из лабораторной работы)
 *        + динамический накопитель DynArray дл€ проекта.
 */

#include "arrays.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <limits.h>
#include <stdint.h>

 /* ============ ‘ункции лабораторной работы ============ */

int input_array(double* a, int n)
{
    int i;

    if (a == NULL || n <= 0)
    {
        return 0;
    }

    for (i = 0; i < n; i++)
    {
        printf("a[%d] = ", i);

        if (scanf("%lf", &a[i]) != 1)
        {
            return 0;
        }
    }

    return 1;
}

void print_array(const double* a, int n)
{
    int i;

    if (a == NULL || n <= 0)
    {
        return;
    }

    for (i = 0; i < n; i++)
    {
        printf("%.4f ", a[i]);
    }

    printf("\n");
}

double sum_array(const double* a, int n)
{
    double sum = 0.0;
    int i;

    if (a == NULL || n <= 0)
    {
        return 0.0;
    }

    for (i = 0; i < n; i++)
    {
        sum += a[i];
    }

    return sum;
}

int find_element(const double* a, int n, double z)
{
    int i;

    if (a == NULL || n <= 0)
    {
        return -1;
    }

    for (i = 0; i < n; i++)
    {
        if (fabs(a[i] - z) < 1e-9)
        {
            return i;
        }
    }

    return -1;
}

int find_last_negative_multiple_of_3(const double* a, int n)
{
    int i;

    if (a == NULL || n <= 0)
    {
        return -1;
    }

    for (i = n - 1; i >= 0; i--)
    {
        if (a[i] < 0.0 && fmod(a[i], 3.0) == 0.0)
        {
            return i;
        }
    }

    return -1;
}

double findMinimum(const double* a, int n)
{
    double min;
    int i;

    if (a == NULL || n <= 0)
    {
        return 0.0; /* обращени€ к a[0] нет */
    }

    min = a[0];

    for (i = 1; i < n; i++)
    {
        if (a[i] < min)
        {
            min = a[i];
        }
    }

    return min;
}

double* subtractMinimum(double* a, int n)
{
    double min;
    int i;

    if (a == NULL || n <= 0)
    {
        return a;
    }

    min = findMinimum(a, n);

    for (i = 0; i < n; i++)
    {
        a[i] = a[i] - min;
    }

    return a;
}

double* copy_until_y(const double* a, int n, double y, int* result_size)
{
    double* result = NULL;
    int size = 0;
    int capacity = 0;
    int i;

    if (result_size == NULL)
    {
        return NULL;
    }

    *result_size = 0;

    if (a == NULL || n <= 0)
    {
        return NULL;
    }

    for (i = 0; i < n; i++)
    {
        if (a[i] == y)
        {
            break;
        }

        if (size == capacity)
        {
            int new_capacity = (capacity == 0) ? 1 : capacity * 2;
            double* temp;

            if ((size_t)new_capacity > SIZE_MAX / sizeof(double))
            {
                free(result);
                return NULL;
            }

            temp = realloc(result, (size_t)new_capacity * sizeof(double));

            if (temp == NULL)
            {
                free(result);
                return NULL;
            }

            result = temp;
            capacity = new_capacity;
        }

        result[size] = a[i];
        size++;
    }

    if (size == 0)
    {
        free(result);
        return NULL;
    }

    if (size < capacity)
    {
        double* temp = realloc(result, (size_t)size * sizeof(double));

        if (temp != NULL)
        {
            result = temp;
        }
    }

    *result_size = size;

    return result;
}

/* ============ DynArray: накопитель Q проекта ============ */

int dyn_init(DynArray* a)
{
    if (a == NULL)
    {
        return -1;
    }

    a->data = NULL;
    a->n = 0;
    a->cap = 0;

    return 0;
}

int dyn_push(DynArray* a, double v)
{
    int new_cap;
    double* temp;

    if (a == NULL)
    {
        return -1;
    }

    if (a->n == a->cap)
    {
        new_cap = (a->cap == 0) ? 8 : a->cap * 2;

        temp = realloc(a->data, (size_t)new_cap * sizeof(double));

        if (temp == NULL)
        {
            return -1;
        }

        a->data = temp;
        a->cap = new_cap;
    }

    a->data[a->n] = v;
    a->n++;

    return 0;
}

int dyn_get(const DynArray* a, int i, double* out)
{
    if (a == NULL || out == NULL || i < 0 || i >= a->n)
    {
        return -1;
    }

    *out = a->data[i];

    return 0;
}

int dyn_set(DynArray* a, int i, double v)
{
    if (a == NULL || i < 0 || i >= a->n)
    {
        return -1;
    }

    a->data[i] = v;

    return 0;
}

int dyn_size(const DynArray* a)
{
    if (a == NULL)
    {
        return -1;
    }

    return a->n;
}

void dyn_free(DynArray* a)
{
    if (a == NULL)
    {
        return;
    }

    free(a->data);
    a->data = NULL;
    a->n = 0;
    a->cap = 0;
}
