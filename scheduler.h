#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

/* Статистика работы планировщика */
typedef struct {
    int   total_processes;       /* общее число процессов */
    int   completed_processes;   /* число завершённых процессов */
    int   total_time;            /* общее затраченное время */
    double avg_wait_time;        /* среднее время ожидания */
    double avg_turnaround_time;  /* среднее время пребывания в системе */
    double cpu_utilization;      /* утилизация процессора (%) */
    int   context_switches;      /* число переключений контекста */
} SchedStats;

/* Очередь процессов */
typedef struct {
    int *data;      /* массив индексов процессов */
    int  capacity;  /* вместимость очереди */
    int  head;      /* индекс начала */
    int  tail;      /* индекс конца */
    int  size;      /* текущее число элементов */
} ProcQueue;

/*
 * Создание очереди заданной вместимости.
 * Возвращает указатель на ProcQueue или NULL при ошибке.
 */
ProcQueue *create_queue(int capacity);

/* Освобождение памяти очереди */
void free_queue(ProcQueue *q);

/* Добавление элемента в конец очереди. Возвращает 1 при успехе, 0 при переполнении */
int queue_enqueue(ProcQueue *q, int value);

/* Извлечение элемента из головы очереди. Возвращает 1 при успехе, 0 если пуста */
int queue_dequeue(ProcQueue *q, int *out_value);

/* Проверка очереди на пустоту */
int is_queue_empty(const ProcQueue *q);

/* Текущее число элементов в очереди */
int get_queue_size(const ProcQueue *q);

/* Запись индекса работающего процесса в лог за один такт */
void scheduler_log_tick(int *log, int log_capacity, int time, int proc_idx);

/* Завершение процесса и вычисление его временных показателей */
void scheduler_finish_process(Process *proc, int time);

/* Выполнение одного такта. Возвращает 1, если процесс завершился */
int scheduler_execute_tick(Process *proc, int time);

/*
 * Вычисление итоговой статистики по массиву процессов.
 * Все процессы должны быть в состоянии PROC_STATE_FINISHED.
 */
SchedStats compute_stats(const Process *procs, int count, int total_time,
                         int context_switches);

#endif /* SCHEDULER_H */
