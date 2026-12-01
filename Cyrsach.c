#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <math.h>


#define MAX_N 50
#define STAT_N 20

#define UCL 64.32

#define BORDER_LOW 25.0
#define BORDER_HIGH 45.0

#define X_MIN 10.0
#define X_MAX 70.0

int read_data(int* n, float x[]);
float compute_q(float x);
int check_control(float q);
float compute_mean(float q[], int n);
float compute_median(float q[], int n);
int count_above(float q[], int n);

int main()
{
    setlocale(LC_ALL, "Russian");

    int n;
    int i;
    int state;
    int count;
    int stat_n;

    float x[MAX_N];
    float q[MAX_N];

    float mean;
    float median;
    float fraction;

    printf("Программа мониторинга реактора: температура сырья\n\n");

    if (read_data(&n, x) == 0)
    {
        printf("Ошибка ввода данных!\n");
        return 1;
    }

    printf("\nРезультаты измерений:\n");

    for (i = 0; i < n; i++)
    {
        q[i] = compute_q(x[i]);

        state = check_control(q[i]);

        printf("\nИзмерение %d:\n", i + 1);
        printf("Температура: %.2f C\n", x[i]);
        printf("Значение Q: %.2f\n", q[i]);

        if (state == 1)
        {
            printf("Состояние: сигнал — выше нормы\n");
        }
        else
        {
            printf("Состояние: в пределах нормы\n");
        }
    }

    stat_n = (n < STAT_N) ? n : STAT_N;

    mean = compute_mean(q, stat_n);
    median = compute_median(q, stat_n);
    count = count_above(q, n);

    fraction = (float)count / n;

    printf("\nСтатистические результаты (интервал Q[1..%d]):\n", stat_n);

    printf("Среднее арифметическое: %.2f\n", mean);
    printf("Медиана: %.2f\n", median);
    printf("Количество значений выше UCL: %d\n", count);
    printf("Доля значений выше UCL: %.2f\n", fraction);
    printf("Доля в процентах: %.2f%%\n", fraction * 100);

    return 0;
}

int read_data(int* n, float x[])
{
    int i;

    printf("Введите количество измерений (1-%d): ", MAX_N);

    if (scanf("%d", n) != 1)
    {
        return 0;
    }

    if (*n < 1 || *n > MAX_N)
    {
        return 0;
    }

    for (i = 0; i < *n; i++)
    {
        printf("Введите температуру %d: ", i + 1);

        if (scanf("%f", &x[i]) != 1)
        {
            return 0;
        }

        if (x[i] < X_MIN || x[i] > X_MAX)
        {
            return 0;
        }
    }

    return 1;
}

float compute_q(float x)
{
    if (x < BORDER_LOW)
    {
        return 3.0 * (x - 25.0) + 10.0;
    }
    else if (x <= BORDER_HIGH)
    {
        return 2.0 * sqrt(x - 25.0) + 45.0;
    }
    else
    {
        return (x - 45.0) * (x - 45.0) / 4.0 + 55.0;
    }
}

int check_control(float q)
{
    if (q > UCL)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

float compute_mean(float q[], int n)
{
    int i;
    float sum = 0;

    for (i = 0; i < n; i++)
    {
        sum = sum + q[i];
    }

    return sum / n;
}

float compute_median(float q[], int n)
{
    int i;
    int j;
    float temp;
    float a[MAX_N];

    for (i = 0; i < n; i++)
    {
        a[i] = q[i];
    }

    for (i = 0; i < n - 1; i++)
    {
        for (j = 0; j < n - 1 - i; j++)
        {
            if (a[j] > a[j + 1])
            {
                temp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = temp;
            }
        }
    }

    if (n % 2 == 1)
    {
        return a[n / 2];
    }
    else
    {
        return (a[n / 2 - 1] + a[n / 2]) / 2;
    }
}

int count_above(float q[], int n)
{
    int i;
    int count = 0;

    for (i = 0; i < n; i++)
    {
        if (q[i] > UCL)
        {
            count++;
        }
    }

    return count;
}
