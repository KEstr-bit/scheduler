#include <string.h>

#include "fifo.h"

SchedStats fifo_nonpreemptive(Process *procs, int count,
                              int *log, int log_capacity) {
    ProcQueue *ready;
    int time = 0;
    int completed = 0;
    int context_switches = 0;
    int running = -1;
    int i;

    if (procs == NULL || count <= 0) {
        SchedStats empty;
        memset(&empty, 0, sizeof(SchedStats));
        return empty;
    }

    ready = create_queue(count);
    if (ready == NULL) {
        SchedStats empty;
        memset(&empty, 0, sizeof(SchedStats));
        return empty;
    }

    while (completed < count) {
        /* допуск прибывших процессов */
        for (i = 0; i < count; i++) {
            if (procs[i].arrival_time == time && procs[i].state == PROC_STATE_NEW) {
                procs[i].state = PROC_STATE_READY;
                queue_enqueue(ready, i);
            }
        }

        /* назначение, если процессор свободен */
        if (running == -1 && !is_queue_empty(ready)) {
            queue_dequeue(ready, &running);
            procs[running].state = PROC_STATE_RUNNING;
            if (procs[running].start_time == -1) {
                procs[running].start_time = time;
            }
            context_switches++;
        }

        /* запись в лог */
        scheduler_log_tick(log, log_capacity, time, running);

        /* общий для всех алгоритмов шаг исполнения процесса */
        if (running >= 0 && scheduler_execute_tick(&procs[running], time)) {
            completed++;
            running = -1;
        }

        time++;
    }

    free_queue(ready);
    return compute_stats(procs, count, time, context_switches);
}

SchedStats fifo_preemptive(Process *procs, int count,
                           int *log, int log_capacity) {
    ProcQueue *ready;
    int time = 0;
    int completed = 0;
    int context_switches = 0;
    int running = -1;
    int i;
    int arrived;

    /* Прибытие нового процесса снимает текущий и отправляет его в конец очереди */
    if (procs == NULL || count <= 0) {
        SchedStats empty;
        memset(&empty, 0, sizeof(SchedStats));
        return empty;
    }

    ready = create_queue(count + 1);
    if (ready == NULL) {
        SchedStats empty;
        memset(&empty, 0, sizeof(SchedStats));
        return empty;
    }

    while (completed < count) {
        arrived = 0;

        /* допуск прибывших процессов */
        for (i = 0; i < count; i++) {
            if (procs[i].arrival_time == time && procs[i].state == PROC_STATE_NEW) {
                procs[i].state = PROC_STATE_READY;
                queue_enqueue(ready, i);
                arrived = 1;
            }
        }

        /* вытеснение текущего процесса при прибытии новых */
        if (running >= 0 && arrived) {
            procs[running].state = PROC_STATE_READY;
            queue_enqueue(ready, running);
            running = -1;
        }

        /* назначение из головы очереди */
        if (running == -1 && !is_queue_empty(ready)) {
            queue_dequeue(ready, &running);
            procs[running].state = PROC_STATE_RUNNING;
            if (procs[running].start_time == -1) {
                procs[running].start_time = time;
            }
            context_switches++;
        }

        scheduler_log_tick(log, log_capacity, time, running);

        /* общий для всех алгоритмов шаг исполнения процесса */
        if (running >= 0 && scheduler_execute_tick(&procs[running], time)) {
            completed++;
            running = -1;
        }

        time++;
    }

    free_queue(ready);
    return compute_stats(procs, count, time, context_switches);
}
