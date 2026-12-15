/**
 * @file Function.c
 * @brief Реализация вычисления Q, контроля и потоковой статистики.
 */
#define _CRT_SECURE_NO_WARNINGS
#include "Header.h"

 /**
  * @brief Заполняет параметры контроля значениями по умолчанию.
  * @param p Указатель на структуру параметров.
  */
void params_init(ControlParams* p)
{
    p->ucl = 64.32f;
    p->border_low = 25.0f;
    p->border_high = 45.0f;
    p->x_min = 10.0f;
    p->x_max = 70.0f;
}

/**
 * @brief Вычисляет индикатор процесса Q по температуре сырья X.
 * @param x Температура сырья, °C.
 * @param p Параметры контроля.
 * @return Значение Q.
 */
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

/**
 * @brief Проверяет состояние процесса по значению Q.
 * @param q Индикатор процесса.
 * @param p Параметры контроля (UCL).
 * @return STATE_ABOVE_UCL, если q > p->ucl, иначе STATE_OK.
 */
ProcessState check_control(float q, const ControlParams* p)
{
    return (q > p->ucl) ? STATE_ABOVE_UCL : STATE_OK;
}

/**
 * @brief Инициализирует накопитель статистики.
 * @param s Указатель на накопитель.
 */
void stats_init(Stats* s)
{
    s->count = 0;
    s->above_ucl = 0;
    s->sum_q = 0.0;
    s->buf_n = 0;
}

/**
 * @brief Добавляет одно измерение в накопитель.
 * @param s  Накопитель.
 * @param q  Значение Q.
 * @param st Состояние процесса.
 */
void stats_add(Stats* s, float q, ProcessState st)
{
    s->count++;
    s->sum_q += q;
    if (st == STATE_ABOVE_UCL) s->above_ucl++;
    if (s->buf_n < STAT_N) s->buf[s->buf_n++] = q;
}

/**
 * @brief Среднее арифметическое Q по всем измерениям.
 * @param s Накопитель.
 * @return Среднее значение Q.
 */
double stats_mean(const Stats* s)
{
    return (s->count > 0) ? s->sum_q / (double)s->count : 0.0;
}

/**
 * @brief Медиана Q по буферу первых STAT_N значений.
 * @param s Накопитель.
 * @return Медиана Q.
 */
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

/**
 * @brief Доля измерений, у которых Q превысило UCL.
 * @param s Накопитель.
 * @return Доля в диапазоне 0..1.
 */
double stats_fraction_above(const Stats* s)
{
    return (s->count > 0) ? (double)s->above_ucl / (double)s->count : 0.0;
}

/**
 * @brief Проверяет, является ли строка командой выхода из ручного ввода.
 * @param s Строка, введённая пользователем.
 * @return 1, если строка равна "exit" (без учёта регистра и пробелов), иначе 0.
 */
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

/**
 * @brief Потоково обрабатывает входной поток измерений.
 * @param in   Открытый входной поток.
 * @param name Имя источника для сообщений.
 * @param p    Параметры контроля.
 * @return 0 при успехе, -1 если не прочитано ни одного корректного значения.
 */
int process_stream(FILE* in, const char* name, const ControlParams* p)
{
    Stats st;
    char line[256];
    int idx = 0, skipped = 0;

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

        idx++;
        q = compute_q(x, p);
        state = check_control(q, p);

        printf("Измерение %d: X=%.2f C, Q=%.2f, UCL=%.2f -> %s\n",
            idx, x, q, p->ucl,
            (state == STATE_ABOVE_UCL) ? "ВЫШЕ НОРМЫ" : "в пределах нормы");

        stats_add(&st, q, state);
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