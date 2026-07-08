#ifndef RR_H
#define RR_H

#include "process.h"
#include "scheduler.h"

/*
 * Round Robin
 *
 * Невытесняющий вариант:
 *   Каждому процессу выделяется квант. По его исчерпании процесс
 *   ДОБРОВОЛЬНО уступает процессор и переходит в конец очереди.
 *   Прибытие новых процессов не прерывает текущий.
 *
 * Вытесняющий вариант:
 *   Аналогично, но при поступлении нового процесса текущий
 *   принудительно снимается с процессора и помещается в конец очереди.
 *
 * Параметры:
 *   procs        - массив процессов;
 *   count        - число процессов;
 *   time_quantum - размер кванта (в тактах);
 *   log          - массив для записи индекса процесса в каждый такт;
 *   log_capacity - вместимость массива log.
 *
 * Возвращает структуру SchedStats с итоговой статистикой.
 */
SchedStats rr_nonpreemptive(Process *procs, int count, int time_quantum,
                            int *log, int log_capacity);

SchedStats rr_preemptive(Process *procs, int count, int time_quantum,
                         int *log, int log_capacity);

#endif /* RR_H */
