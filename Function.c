/**
 * @file Function.c
 * @brief Реализация вычисления Q, контроля, статистики, настроек и потоков ввода.
 */
#define _CRT_SECURE_NO_WARNINGS
#include "Header.h"

void params_init(ControlParams* p)
{
    p->ucl = 64.32f;
    p->border_low = 25.0f;
    p->border_high = 45.0f;
    p->x_min = 10.0f;
    p->x_max = 70.0f;
}

void params_print(const ControlParams* p)
{
    printf("\nТекущие настройки:\n");
    printf("  Верхняя граница (UCL)                = %.2f\n", p->ucl);
    printf("  Нижняя граница нормы (BORDER_LOW)    = %.2f\n", p->border_low);
    printf("  Верхняя граница нормы (BORDER_HIGH)  = %.2f\n", p->border_high);
    printf("  Минимальная температура (X_MIN)      = %.2f\n", p->x_min);
    printf("  Максимальная температура (X_MAX)     = %.2f\n", p->x_max);
}

int params_set_ucl(ControlParams* p)
{
    float v;
    printf("Новое значение UCL: ");
    if (scanf("%f", &v) != 1) {
        fprintf(stderr, "Ошибка ввода!\n");
        while (getchar() != '\n' && !feof(stdin)) {}
        return 0;
    }
    if (v <= 0.0f) {
        fprintf(stderr, "Ошибка: UCL должен быть положительным!\n");
        return 0;
    }
    p->ucl = v;
    return 1;
}

int params_set_borders(ControlParams* p)
{
    float low, high;
    printf("Новая нижняя граница нормы (BORDER_LOW): ");
    if (scanf("%f", &low) != 1) {
        fprintf(stderr, "Ошибка ввода!\n");
        while (getchar() != '\n' && !feof(stdin)) {}
        return 0;
    }
    printf("Новая верхняя граница нормы (BORDER_HIGH): ");
    if (scanf("%f", &high) != 1) {
        fprintf(stderr, "Ошибка ввода!\n");
        while (getchar() != '\n' && !feof(stdin)) {}
        return 0;
    }
    if (low >= high) {
        fprintf(stderr, "Ошибка: BORDER_LOW должен быть меньше BORDER_HIGH!\n");
        return 0;
    }
    if (low < p->x_min || high > p->x_max) {
        fprintf(stderr, "Ошибка: границы нормы должны лежать внутри диапазона X!\n");
        return 0;
    }
    p->border_low = low;
    p->border_high = high;
    return 1;
}

int params_set_range(ControlParams* p)
{
    float mn, mx;
    printf("Новая минимальная температура (X_MIN): ");
    if (scanf("%f", &mn) != 1) {
        fprintf(stderr, "Ошибка ввода!\n");
        while (getchar() != '\n' && !feof(stdin)) {}
        return 0;
    }
    printf("Новая максимальная температура (X_MAX): ");
    if (scanf("%f", &mx) != 1) {
        fprintf(stderr, "Ошибка ввода!\n");
        while (getchar() != '\n' && !feof(stdin)) {}
        return 0;
    }
    if (mn >= mx) {
        fprintf(stderr, "Ошибка: X_MIN должен быть меньше X_MAX!\n");
        return 0;
    }
    if (p->border_low < mn || p->border_high > mx) {
        fprintf(stderr, "Ошибка: новый диапазон должен содержать границы нормы!\n");
        return 0;
    }
    p->x_min = mn;
    p->x_max = mx;
    return 1;
}

float compute_q(float x, const ControlParams* p)
{
    if (x < p->border_low) {
        return 3.0f * (x - p->border_low) + 10.0f;
    }
    else if (x <= p->border_high) {
        return 2.0f * (float)sqrt((double)(x - p->border_low)) + 45.0f;
    }
    else {
        float d = x - p->border_high;
        return d * d / 4.0f + 55.0f;
    }
}

ProcessState check_control(float q, const ControlParams* p)
{
    return (q > p->ucl) ? STATE_ABOVE_UCL : STATE_OK;
}

void stats_init(Stats* s)
{
    s->count = 0;
    s->above_ucl = 0;
    s->sum_q = 0.0;
    s->buf_n = 0;
}

void stats_add(Stats* s, float q, ProcessState st)
{
    s->count++;
    s->sum_q += q;
    if (st == STATE_ABOVE_UCL) s->above_ucl++;

    if (s->buf_n < STAT_N) s->buf[s->buf_n++] = q;
}

float stats_median(const Stats* s)
{
    float a[STAT_N];
    int n = s->buf_n, i, j;

    if (n == 0) return 0.0f;
    for (i = 0; i < n; i++) a[i] = s->buf[i];

    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if (a[j] > a[j + 1]) {
                float t = a[j];
                a[j] = a[j + 1];
                a[j + 1] = t;
            }
        }
    }

    return (n % 2 == 1) ? a[n / 2] : (a[n / 2 - 1] + a[n / 2]) / 2.0f;
}

void stats_print(const Stats* s)
{
    double mean = 0.0;
    double fraction = 0.0;

    if (s->count > 0) {
        mean = s->sum_q / s->count;
        fraction = (double)s->above_ucl / s->count;
    }

    printf("\nСтатистика (Q[1..%d]):\n", s->buf_n);
    printf("  Среднее арифметическое: %.2f\n", mean);
    printf("  Медиана:                %.2f\n", stats_median(s));
    printf("  Выше UCL:               %ld (%.2f%%)\n",
        s->above_ucl, fraction * 100.0);
}

void print_measurement(int idx, float x, float q, float ucl, ProcessState state)
{
    printf("Измерение %d: X=%.2f C, Q=%.2f, UCL=%.2f -> %s\n",
        idx, x, q, ucl,
        (state == STATE_ABOVE_UCL) ? "ВЫШЕ НОРМЫ" : "в пределах нормы");
}

int handle_measurement(float x, const ControlParams* p, Stats* st, int idx)
{
    float q;
    ProcessState state;

    if (x < p->x_min || x > p->x_max) {
        fprintf(stderr, "Пропуск: X=%.2f вне диапазона [%.2f;%.2f]\n",
            x, p->x_min, p->x_max);
        return 0;
    }

    q = compute_q(x, p);
    state = check_control(q, p);
    print_measurement(idx, x, q, p->ucl, state);
    stats_add(st, q, state);
    return 1;
}

int process_stream(FILE* in, const char* name, const ControlParams* p)
{
    Stats st;
    float x;
    int idx = 0;
    int skipped = 0;

    stats_init(&st);

    while (fscanf(in, "%f", &x) == 1) {
        if (idx >= MAX_N) {
            fprintf(stderr, "Достигнут предел N=%d измерений\n", MAX_N);
            break;
        }

        if (handle_measurement(x, p, &st, idx + 1)) {
            idx++;
        }
        else {
            skipped++;
        }
    }

    if (idx == 0) {
        fprintf(stderr, "Источник %s не содержит корректных значений\n", name);
        return -1;
    }

    stats_print(&st);

    if (skipped > 0) {
        printf("Пропущено записей (вне диапазона): %d\n", skipped);
    }

    return 0;
}

int manual_input(const ControlParams* p)
{
    Stats st;
    char buf[256];
    float x;
    int idx = 0;
    int skipped = 0;

    stats_init(&st);
    printf("Введите измерения (для выхода введите: exit):\n");

    while (scanf("%255s", buf) == 1) {
        if (strcmp(buf, "exit") == 0) {
            printf("Выход из режима ввода.\n");
            break;
        }

        if (sscanf(buf, "%f", &x) != 1) {
            fprintf(stderr, "Предупреждение: \"%s\" не является числом, запись пропущена.\n", buf);
            continue;
        }

        if (idx >= MAX_N) {
            fprintf(stderr, "Достигнут предел N=%d измерений\n", MAX_N);
            break;
        }

        if (handle_measurement(x, p, &st, idx + 1)) {
            idx++;
        }
        else {
            skipped++;
        }
    }

    if (idx == 0) {
        fprintf(stderr, "Не введено ни одного корректного значения\n");
        return -1;
    }

    stats_print(&st);

    if (skipped > 0) {
        printf("Пропущено записей (вне диапазона): %d\n", skipped);
    }

    return 0;
}

int process_file(const char* fname, const ControlParams* p)
{
    FILE* f;
    int res;

    if (strcmp(fname, "-") == 0) {
        return process_stream(stdin, "stdin", p);
    }

    f = fopen(fname, "rt");
    if (f == NULL) {
        fprintf(stderr, "Ошибка: не удалось открыть файл %s\n", fname);
        return -1;
    }

    res = process_stream(f, fname, p);
    fclose(f);
    return res;
}

int menu_select(void)
{
    int mode;
    printf("\n=== МЕНЮ ===\n");
    printf("1 - Показать текущие настройки\n");
    printf("2 - Ввести измерения вручную\n");
    printf("3 - Прочитать измерения из файла\n");
    printf("4 - Изменить верхнюю границу (UCL)\n");
    printf("5 - Изменить границы нормы (BORDER_LOW, BORDER_HIGH)\n");
    printf("6 - Изменить минимальную и максимальную температуру\n");
    printf("0 - Выход\n");
    printf("Выбор: ");

    if (scanf("%d", &mode) != 1) {
        fprintf(stderr, "Ошибка ввода!\n");
        while (getchar() != '\n' && !feof(stdin)) {}
        return -1;
    }
    if (mode < 0 || mode > 6) {
        fprintf(stderr, "Неверный пункт меню!\n");
        return -1;
    }
    return mode;
}
