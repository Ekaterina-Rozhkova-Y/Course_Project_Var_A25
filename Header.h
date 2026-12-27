/**
 * @file Header.h
 * @brief Общие типы, константы и прототипы функций программы
 *        мониторинга реактора (вариант А25: температура сырья X, °C).
 *
 * Архитектура этапа 4: мониторинг накапливает значения Q в массиве
 * (DynArray из лабораторной "Динамический массив") и передаёт массив
 * и счётчик n вызывающей функции; статистические функции принимают
 * (const double* data, int n).
 */
#ifndef HEADER_H
#define HEADER_H

#include <stdio.h>
#include "arrays.h"

 /** Максимальное количество обрабатываемых измерений (N = 50). */
#define MAX_N 50

/**
 * @brief Состояние процесса по значению индикатора Q.
 */
typedef enum {
    STATE_OK = 0,        /**< Q не превышает UCL — в пределах нормы. */
    STATE_ABOVE_UCL = 1  /**< Q превышает UCL — сигнал "выше нормы". */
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

/* ---------------- Модуль настроек ---------------- */

void params_init(ControlParams* p);
void params_print(const ControlParams* p);
int  params_set_ucl(ControlParams* p);
int  params_set_borders(ControlParams* p);
int  params_set_range(ControlParams* p);

/* ---------------- Модуль мониторинга ---------------- */

float compute_q(float x, const ControlParams* p);
ProcessState check_control(float q, const ControlParams* p);
void print_measurement(int idx, float x, float q, float ucl, ProcessState state);
int  handle_measurement(float x, const ControlParams* p, DynArray* q, int idx);

/**
 * @brief Потоковая обработка измерений: читает поток, наполняет массив Q.
 *
 * Статистику не считает и не печатает: по завершении поток обязан
 * вернуть (через q) массив накопленных Q вызывающей функции.
 *
 * @return 0 при успехе (есть хотя бы одно корректное значение),
 *         -1 если корректных значений нет.
 */
int process_stream(FILE* in, const char* name, const ControlParams* p,
    DynArray* q, int* skipped);

int manual_input(const ControlParams* p, DynArray* q, int* skipped);
int process_file(const char* fname, const ControlParams* p,
    DynArray* q, int* skipped);

/* ---------------- Точка входа ---------------- */

int menu_select(void);

#endif /* HEADER_H */
