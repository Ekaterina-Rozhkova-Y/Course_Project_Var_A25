/**
 * @file Header.h
 * @brief Общие типы, константы и прототипы функций программы мониторинга реактора.
 *
 * Вариант 25: мониторинг температуры сырья (X, °C).
 * Контроль выполняется по верхней границе UCL = 64.32.
 */
#ifndef HEADER_H
#define HEADER_H

#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <math.h>
#include <string.h>
#include <ctype.h>

 /** Размер статистического окна Q[1..20] для медианы и среднего. */
#define STAT_N 20

/** Максимальное количество обрабатываемых измерений (N = 50). */
#define MAX_N 50

/**
 * @brief Состояние процесса по значению индикатора Q.
 */
typedef enum {
    STATE_OK = 0,        /**< Q не превышает UCL — в пределах нормы. */
    STATE_ABOVE_UCL = 1  /**< Q превышает UCL — сигнал «выше нормы». */
} ProcessState;

/**
 * @brief Настраиваемые параметры контроля и диапазоны.
 */
typedef struct {
    float ucl;         /**< Верхняя контрольная граница по Q (UCL). */
    float border_low;  /**< Нижняя граница штатного режима по X, °C. */
    float border_high; /**< Верхняя граница штатного режима по X, °C. */
    float x_min;       /**< Минимально допустимое значение X, °C. */
    float x_max;       /**< Максимально допустимое значение X, °C. */
} ControlParams;

/**
 * @brief Накопитель статистики по потоку измерений (без массивов X и Q).
 */
typedef struct {
    long   count;        /**< Всего обработано измерений. */
    long   above_ucl;    /**< Сколько измерений дали Q > UCL. */
    double sum_q;        /**< Сумма Q для среднего арифметического. */
    int    buf_n;        /**< Сколько значений уже в буфере медианы. */
    float  buf[STAT_N];  /**< Буфер первых STAT_N значений Q. */
} Stats;

/** @brief Заполняет параметры контроля значениями по умолчанию (вариант 25). */
void params_init(ControlParams* p);

/**
 * @brief Выводит текущие значения параметров контроля.
 * @param p Параметры контроля.
 */
void params_print(const ControlParams* p);

/**
 * @brief Запрашивает у пользователя и устанавливает новое значение UCL.
 * @param p Параметры контроля (изменяются).
 * @return 1 при успехе, 0 при ошибке ввода (значение не изменено).
 */
int params_set_ucl(ControlParams* p);

/**
 * @brief Запрашивает и устанавливает границы нормы BORDER_LOW / BORDER_HIGH.
 * @param p Параметры контроля (изменяются).
 * @return 1 при успехе, 0 при ошибке (значения сброшены на умолчания).
 */
int params_set_borders(ControlParams* p);

/**
 * @brief Запрашивает и устанавливает диапазон X_MIN / X_MAX.
 * @param p Параметры контроля (изменяются).
 * @return 1 при успехе, 0 при ошибке (значения сброшены на умолчания).
 */
int params_set_range(ControlParams* p);

/**
 * @brief Вычисляет индикатор процесса Q по температуре сырья X.
 *
 * Кусочно-заданная функция:
 *  - X < border_low:        Q = 3·(X − 25) + 10
 *  - border_low..high:      Q = 2·√(X − 25) + 45
 *  - X > border_high:       Q = (X − 45)² / 4 + 55
 *
 * @param x Температура сырья, °C.
 * @param p Параметры контроля.
 * @return Значение индикатора Q.
 */
float compute_q(float x, const ControlParams* p);

/**
 * @brief Проверяет состояние процесса по значению Q.
 * @param q Индикатор процесса.
 * @param p Параметры контроля (UCL).
 * @return STATE_ABOVE_UCL, если q > p->ucl, иначе STATE_OK.
 */
ProcessState check_control(float q, const ControlParams* p);

/** @brief Инициализирует накопитель статистики нулями. */
void stats_init(Stats* s);

/**
 * @brief Добавляет одно измерение в накопитель статистики.
 * @param s  Накопитель.
 * @param q  Значение Q.
 * @param st Состояние процесса.
 */
void stats_add(Stats* s, float q, ProcessState st);

/** @brief Среднее арифметическое Q по всем обработанным измерениям. */
double stats_mean(const Stats* s);

/** @brief Медиана Q по буферу первых STAT_N значений. */
float stats_median(const Stats* s);

/** @brief Доля измерений, у которых Q превысило UCL (0..1). */
double stats_fraction_above(const Stats* s);

/**
 * @brief Потоково обрабатывает входной поток измерений.
 *
 * Для каждой записи выполняет цепочку:
 * прочитать X → проверить диапазон → вычислить Q → контроль →
 * показать состояние → накопить статистику.
 * Ошибки (нечисловая запись, X вне диапазона, превышение MAX_N) выводятся
 * в stderr и пропускаются. В ручном режиме выход осуществляется вводом "exit".
 *
 * @param in   Открытый входной поток (файл или stdin).
 * @param name Имя источника для сообщений.
 * @param p    Параметры контроля.
 * @return 0 при успехе, -1 если не прочитано ни одного корректного значения.
 */
int process_stream(FILE* in, const char* name, const ControlParams* p);

/**
 * @brief Выводит меню и запрашивает у пользователя номер пункта.
 * @return Выбранный номер пункта (0..6), или -1 при ошибке ввода.
 */
int menu_select(void);

#endif /* HEADER_H */