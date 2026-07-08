#ifndef MLFQ_H
#define MLFQ_H

#include "process.h"
#include "scheduler.h"

/* Максимальное число уровней приоритетных очередей*/
#define MLFQ_MAX_LEVELS 8

/*
 * Приоритетное планирование с очередями:
 *   num_levels очередей с приоритетами от 0 (наивысший)
 *   до num_levels-1. Каждый уровень имеет свой квант
 *   времени level_quanta[i]. При исчерпании кванта на
 *   уровне i процесс понижается на уровень i+1.
 *
 * Невытесняющий вариант:
 *   Прибытие нового процесса НЕ прерывает текущий.
 *   Переключение происходит только при исчерпании кванта
 *   или завершении текущего процесса.
 *
 * Вытесняющий вариант:
 *   При прибытии нового процесса с более высоким приоритетом
 *   текущий снимается с процессора и возвращается в свою очередь.
 *
 * Параметры:
 *   procs        - массив процессов;
 *   count        - число процессов;
 *   num_levels   - число уровней (от 1 до MLFQ_MAX_LEVELS);
 *   level_quanta - массив квантов для каждого уровня;
 *   log          - массив для записи индекса процесса в каждый такт;
 *   log_capacity - вместимость массива log.
 *
 * Возвращает структуру SchedStats с итоговой статистикой.
 */
SchedStats mlfq_nonpreemptive(Process *procs, int count,
                              int num_levels, const int *level_quanta,
                              int *log, int log_capacity);

SchedStats mlfq_preemptive(Process *procs, int count,
                           int num_levels, const int *level_quanta,
                           int *log, int log_capacity);

#endif /* MLFQ_H */
