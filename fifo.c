#include <stdlib.h>
#include <string.h>

#include "fifo.h"

/* Запись индекса процесса в лог-массив */
static void log_tick(int *log, int log_capacity, int time, int proc_idx) {
    if (log != NULL && time >= 0 && time < log_capacity) {
        log[time] = proc_idx;
    }
}

/* Завершение процесса */
static void finish_process(Process *proc, int time) {
    proc->state = PROC_STATE_FINISHED;
    proc->finish_time = time;
    proc->turnaround_time = proc->finish_time - proc->arrival_time;
    proc->wait_time = proc->turnaround_time - proc->burst_time;
}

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
        log_tick(log, log_capacity, time, running);

        /* исполнение одного такта */
        if (running >= 0) {
            procs[running].remaining_time--;
            if (procs[running].remaining_time == 0) {
                finish_process(&procs[running], time + 1);
                completed++;
                running = -1;
            }
        }

        time++;
    }

    free_queue(ready);
    return compute_stats(procs, count, time, context_switches);
}

/*
 * При поступлении нового процесса текущий снимается с процессора
 * и помещается в конец очереди. Из головы берётся следующий.
 */
SchedStats fifo_preemptive(Process *procs, int count,
                           int *log, int log_capacity) {
    ProcQueue *ready;
    int time = 0;
    int completed = 0;
    int context_switches = 0;
    int running = -1;
    int i;
    int arrived;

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

        log_tick(log, log_capacity, time, running);

        /* исполнение одного такта */
        if (running >= 0) {
            procs[running].remaining_time--;
            if (procs[running].remaining_time == 0) {
                finish_process(&procs[running], time + 1);
                completed++;
                running = -1;
            }
        }

        time++;
    }

    free_queue(ready);
    return compute_stats(procs, count, time, context_switches);
}
