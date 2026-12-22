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

 /** Размер статистического окна Q[1..20] для медианы. */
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
 * @brief Накопитель статистики по потоку измерений.
 *
 * Буфер медианы — кольцевой: хранит последние STAT_N значений Q.
 */
typedef struct {
    long   count;        /**< Всего обработано измерений. */
    long   above_ucl;    /**< Сколько измерений дали Q > UCL. */
    double sum_q;        /**< Сумма Q для среднего арифметического. */
    int    buf_n;        /**< Сколько значений сейчас в буфере (0..STAT_N). */
    int    buf_pos;      /**< Позиция для следующей записи (кольцевой буфер). */
    float  buf[STAT_N];  /**< Кольцевой буфер последних STAT_N значений Q. */
} Stats;

/** @brief Заполняет параметры контроля значениями по умолчанию. */
void params_init(ControlParams* p);

/** @brief Выводит текущие значения параметров контроля. */
void params_print(const ControlParams* p);

/**
 * @brief Запрашивает и устанавливает новое значение UCL.
 * @return 1 при успехе, 0 при ошибке (значение не изменено).
 */
int params_set_ucl(ControlParams* p);

/**
 * @brief Запрашивает и устанавливает BORDER_LOW / BORDER_HIGH.
 * @return 1 при успехе, 0 при ошибке (новые значения не применяются).
 */
int params_set_borders(ControlParams* p);

/**
 * @brief Запрашивает и устанавливает X_MIN / X_MAX.
 * @return 1 при успехе, 0 при ошибке (новые значения не применяются).
 */
int params_set_range(ControlParams* p);

/**
 * @brief Вычисляет индикатор процесса Q по температуре сырья X.
 *
 * Формула использует настраиваемые границы p->border_low и p->border_high,
 * поэтому изменение настроек меняет и результат расчёта.
 *
 * @param x Температура сырья, °C.
 * @param p Параметры контроля.
 * @return Значение индикатора Q.
 */
float compute_q(float x, const ControlParams* p);

/**
 * @brief Проверяет состояние процесса по значению Q.
 * @return STATE_ABOVE_UCL, если q > p->ucl, иначе STATE_OK.
 */
ProcessState check_control(float q, const ControlParams* p);

/** @brief Инициализирует накопитель статистики нулями. */
void stats_init(Stats* s);

/** @brief Добавляет одно измерение в накопитель статистики. */
void stats_add(Stats* s, float q, ProcessState st);

/** @brief Среднее арифметическое Q. */
double stats_mean(const Stats* s);

/** @brief Медиана Q по последним STAT_N значениям (кольцевой буфер). */
float stats_median(const Stats* s);

/** @brief Доля измерений с Q > UCL (0..1). */
double stats_fraction_above(const Stats* s);

/** @brief Выводит итоговую статистику в stdout. */
void stats_print(const Stats* s);

/**
 * @brief Обрабатывает одно измерение: проверка диапазона, Q, контроль,
 * вывод строки, накопление статистики.
 * @param x   Температура сырья.
 * @param p   Параметры контроля.
 * @param st  Накопитель статистики.
 * @param idx Номер измерения (для вывода).
 * @return 1 если измерение обработано, 0 если пропущено.
 */
int handle_measurement(float x, const ControlParams* p, Stats* st, int idx);

/**
 * @brief Потоково обрабатывает входной поток измерений.
 *
 * Чтение — через fscanf("%255s") и sscanf("%f").
 * Выход из ввода — слово "exit". Нечисловой токен — аварийный выход.
 *
 * @param in   Открытый входной поток (файл или stdin).
 * @param name Имя источника для сообщений.
 * @param p    Параметры контроля.
 * @return 0 при успехе, -1 если не прочитано ни одного корректного значения.
 */
int process_stream(FILE* in, const char* name, const ControlParams* p);

/**
 * @brief Открывает файл (или stdin для "-") и запускает process_stream.
 * @param fname Имя файла; "-" — читать stdin.
 * @param p     Параметры контроля.
 * @return 0 при успехе, -1 при ошибке открытия/чтения.
 */
int process_file(const char* fname, const ControlParams* p);

/**
 * @brief Выводит меню и запрашивает у пользователя номер пункта.
 * @return Выбранный номер пункта (0..6), или -1 при ошибке ввода.
 */
int menu_select(void);

#endif /* HEADER_H */