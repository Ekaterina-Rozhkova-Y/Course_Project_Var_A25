/**
 * @file Function.c
 * @brief Реализация вычисления Q, контроля, статистики, настроек и потока.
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

static void flush_line(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

int params_set_ucl(ControlParams* p)
{
    float v;
    printf("Новое значение UCL: ");
    if (scanf("%f", &v) != 1) {
        flush_line();
        fprintf(stderr, "Ошибка ввода!\n");
        return 0;
    }
    flush_line();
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
        flush_line();
        fprintf(stderr, "Ошибка ввода!\n");
        return 0;
    }
    printf("Новая верхняя граница нормы (BORDER_HIGH): ");
    if (scanf("%f", &high) != 1) {
        flush_line();
        fprintf(stderr, "Ошибка ввода!\n");
        return 0;
    }
    flush_line();
    if (low >= high) {
        fprintf(stderr, "Ошибка: BORDER_LOW должен быть меньше BORDER_HIGH!\n");
        params_init(p);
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
        flush_line();
        fprintf(stderr, "Ошибка ввода!\n");
        return 0;
    }
    printf("Новая максимальная температура (X_MAX): ");
    if (scanf("%f", &mx) != 1) {
        flush_line();
        fprintf(stderr, "Ошибка ввода!\n");
        return 0;
    }
    flush_line();
    if (mn >= mx) {
        fprintf(stderr, "Ошибка: X_MIN должен быть меньше X_MAX!\n");
        params_init(p);
        return 0;
    }
    p->x_min = mn;
    p->x_max = mx;
    return 1;
}

float compute_q(float x, const ControlParams* p)
{
    if (x < p->border_low) {
        return 3.0f * (x - 25.0f) + 10.0f;
    }
    else if (x <= p->border_high) {
        return 2.0f * (float)sqrt((double)(x - 25.0f)) + 45.0f;
    }
    else {
        float d = x - 45.0f;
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

double stats_mean(const Stats* s)
{
    return (s->count > 0) ? s->sum_q / (double)s->count : 0.0;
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

double stats_fraction_above(const Stats* s)
{
    return (s->count > 0) ? (double)s->above_ucl / (double)s->count : 0.0;
}

static int is_exit_command(const char* s)
{
    char buf[32];
    int i = 0;
    while (*s && isspace((unsigned char)*s)) s++;
    while (*s && !isspace((unsigned char)*s) && i < 31)
        buf[i++] = (char)tolower((unsigned char)*s++);
    buf[i] = '\0';
    return (strcmp(buf, "exit") == 0);
}

int process_stream(FILE* in, const char* name, const ControlParams* p)
{
    Stats st;
    char line[256];
    int idx = 0, skipped = 0, over_limit = 0;

    stats_init(&st);

    while (fgets(line, sizeof(line), in) != NULL) {
        char* endptr;
        float x;
        float q;
        ProcessState state;

        if (is_exit_command(line)) {
            printf("Выход из режима ввода.\n");
            break;
        }

        x = (float)strtod(line, &endptr);
        if (endptr == line || (*endptr != '\0' && *endptr != '\n' && *endptr != '\r')) {
            fprintf(stderr, "Пропуск: \"%s\" не является числом\n", line);
            skipped++;
            continue;
        }

        if (x < p->x_min || x > p->x_max) {
            fprintf(stderr, "Пропуск: X=%.2f вне диапазона [%.2f;%.2f]\n",
                x, p->x_min, p->x_max);
            skipped++;
            continue;
        }

        if (idx >= MAX_N) {
            over_limit++;
            continue;
        }

        idx++;
        q = compute_q(x, p);
        state = check_control(q, p);

        printf("Измерение %d: X=%.2f C, Q=%.2f, UCL=%.2f -> %s\n",
            idx, x, q, p->ucl,
            (state == STATE_ABOVE_UCL) ? "ВЫШЕ НОРМЫ" : "в пределах нормы");

        stats_add(&st, q, state);
    }

    if (over_limit > 0) {
        fprintf(stderr, "Достигнут предел N=%d измерений: пропущено %d записей\n",
            MAX_N, over_limit);
    }

    if (idx == 0) {
        fprintf(stderr, "Источник %s не содержит корректных значений\n", name);
        return -1;
    }

    printf("\nСтатистика (Q[1..%d]):\n", st.buf_n);
    printf("  Среднее арифметическое: %.2f\n", stats_mean(&st));
    printf("  Медиана:                %.2f\n", stats_median(&st));
    printf("  Выше UCL:               %ld (%.2f%%)\n",
        st.above_ucl, stats_fraction_above(&st) * 100.0);

    if (skipped > 0)
        fprintf(stderr, "Пропущено записей: %d\n", skipped);

    return 0;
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
        flush_line();
        fprintf(stderr, "Ошибка ввода!\n");
        return -1;
    }
    flush_line();
    return mode;
}