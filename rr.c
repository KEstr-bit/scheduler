#include <string.h>

#include "rr.h"

SchedStats rr_nonpreemptive(Process *procs, int count, int time_quantum,
                            int *log, int log_capacity) {
    ProcQueue *ready;
    int time = 0;
    int completed = 0;
    int context_switches = 0;
    int running = -1;
    int quantum_left = 0;
    int i;

    if (procs == NULL || count <= 0 || time_quantum <= 0) {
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
        /* допуск прибывших */
        for (i = 0; i < count; i++) {
            if (procs[i].arrival_time == time && procs[i].state == PROC_STATE_NEW) {
                procs[i].state = PROC_STATE_READY;
                queue_enqueue(ready, i);
            }
        }

        /* квант исчерпан - добровольная уступка */
        if (running >= 0 && quantum_left == 0) {
            procs[running].state = PROC_STATE_READY;
            queue_enqueue(ready, running);
            running = -1;
        }

        /* назначение */
        if (running == -1 && !is_queue_empty(ready)) {
            queue_dequeue(ready, &running);
            procs[running].state = PROC_STATE_RUNNING;
            quantum_left = time_quantum;
            if (procs[running].start_time == -1) {
                procs[running].start_time = time;
            }
            context_switches++;
        }

        scheduler_log_tick(log, log_capacity, time, running);

        /* исполнение одного такта */
        if (running >= 0) {
            quantum_left--;
            if (scheduler_execute_tick(&procs[running], time)) {
                completed++;
                running = -1;
                quantum_left = 0;
            }
        }

        time++;
    }

    free_queue(ready);
    return compute_stats(procs, count, time, context_switches);
}

SchedStats rr_preemptive(Process *procs, int count, int time_quantum,
                         int *log, int log_capacity) {
    ProcQueue *ready;
    int time = 0;
    int completed = 0;
    int context_switches = 0;
    int running = -1;
    int quantum_left = 0;
    int i;
    int arrived;

    /* Квант и прибытие нового процесса могут принудительно снять текущий */
    if (procs == NULL || count <= 0 || time_quantum <= 0) {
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

        /* допуск прибывших */
        for (i = 0; i < count; i++) {
            if (procs[i].arrival_time == time && procs[i].state == PROC_STATE_NEW) {
                procs[i].state = PROC_STATE_READY;
                queue_enqueue(ready, i);
                arrived = 1;
            }
        }

        /* квант исчерпан - принудительное снятие */
        if (running >= 0 && quantum_left == 0) {
            procs[running].state = PROC_STATE_READY;
            queue_enqueue(ready, running);
            running = -1;
        }

        /* вытеснение при прибытии нового процесса */
        if (running >= 0 && arrived) {
            procs[running].state = PROC_STATE_READY;
            queue_enqueue(ready, running);
            running = -1;
        }

        /* назначение */
        if (running == -1 && !is_queue_empty(ready)) {
            queue_dequeue(ready, &running);
            procs[running].state = PROC_STATE_RUNNING;
            quantum_left = time_quantum;
            if (procs[running].start_time == -1) {
                procs[running].start_time = time;
            }
            context_switches++;
        }

        scheduler_log_tick(log, log_capacity, time, running);

        /* исполнение одного такта */
        if (running >= 0) {
            quantum_left--;
            if (scheduler_execute_tick(&procs[running], time)) {
                completed++;
                running = -1;
                quantum_left = 0;
            }
        }

        time++;
    }

    free_queue(ready);
    return compute_stats(procs, count, time, context_switches);
}
