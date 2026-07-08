#ifndef PROCESS_H
#define PROCESS_H

/* Состояние процесса */
typedef enum {
    PROC_STATE_NEW      = 0, /* процесс создан, ожидает допуска */
    PROC_STATE_READY    = 1, /* готов к исполнению */
    PROC_STATE_RUNNING  = 2, /* выполняется на процессоре */
    PROC_STATE_FINISHED = 3  /* завершён */
} ProcState;

/* Описание одного процесса */
typedef struct {
    int          pid;             /* уникальный идентификатор процесса */
    char         name[32];        /* имя процесса */
    int          priority;        /* приоритет (0 - наивысший) */

    int          arrival_time;    /* момент поступления в систему */
    int          burst_time;      /* полное время выполнения */
    int          remaining_time;  /* оставшееся время выполнения */

    int          start_time;      /* момент первого получения процессора */
    int          finish_time;     /* момент завершения */
    int          wait_time;       /* суммарное время ожидания */
    int          turnaround_time; /* время пребывания в системе */

    ProcState    state;           /* текущее состояние процесса */
} Process;

/*
 * Создание массива процессов заданного размера.
 * Возвращает указатель на массив или NULL при ошибке.
 */
Process *create_processes(int count);

/* Освобождение памяти, занятой массивом процессов */
void free_processes(Process *procs);

/* Инициализация одного процесса */
void process_init(Process *proc, int pid, const char *name,
                  int priority, int arrival_time, int burst_time);

#endif /* PROCESS_H */
