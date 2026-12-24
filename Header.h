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
 * Буфер медианы хранит первые STAT_N значений Q (Q[1..20]).
 */
typedef struct {
    long   count;        /**< Всего обработано измерений. */
    long   above_ucl;    /**< Сколько измерений дали Q > UCL. */
    double sum_q;        /**< Сумма Q для среднего арифметического. */
    int    buf_n;        /**< Сколько значений уже в буфере (0..STAT_N). */
    float  buf[STAT_N];  /**< Первые STAT_N значений Q. */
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
 *
 * Выполняется связная проверка: границы нормы должны быть упорядочены
 * (BORDER_LOW < BORDER_HIGH) и лежать внутри диапазона X, иначе при
 * вычислении Q возможно извлечение корня из отрицательного числа.
 *
 * @return 1 при успехе, 0 при ошибке (новые значения не применяются).
 */
int params_set_borders(ControlParams* p);

/**
 * @brief Запрашивает и устанавливает X_MIN / X_MAX.
 *
 * Выполняется связная проверка: новый диапазон должен содержать текущие
 * границы нормы, чтобы формула Q оставалась корректной при любых настройках.
 *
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

/** @brief Медиана Q по первым STAT_N значениям (Q[1..20]). */
float stats_median(const Stats* s);

/** @brief Выводит итоговую статистику в stdout. */
void stats_print(const Stats* s);

/**
 * @brief Выводит строку результата одного измерения в stdout.
 * @param idx   Номер измерения.
 * @param x     Температура сырья.
 * @param q     Значение индикатора Q.
 * @param ucl   Верхняя контрольная граница.
 * @param state Состояние процесса по данному измерению.
 */
void print_measurement(int idx, float x, float q, float ucl, ProcessState state);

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
 * @brief Потоково обрабатывает входной поток измерений (файл или stdin).
 *
 * Чтение — напрямую числами: while (fscanf(in, "%f", &x) == 1).
 * Нечисловой токен или конец потока завершают чтение.
 *
 * @param in   Открытый входной поток (файл или stdin).
 * @param name Имя источника для сообщений.
 * @param p    Параметры контроля.
 * @return 0 при успехе, -1 если не прочитано ни одного корректного значения.
 */
int process_stream(FILE* in, const char* name, const ControlParams* p);

/**
 * @brief Ручной режим ввода измерений с клавиатуры.
 *
 * Токены читаются через scanf("%255s"); слово "exit" завершает ввод,
 * нечисловой токен пропускается с предупреждением в stderr.
 *
 * @param p Параметры контроля.
 * @return 0 при успехе, -1 если не введено ни одного корректного значения.
 */
int manual_input(const ControlParams* p);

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
