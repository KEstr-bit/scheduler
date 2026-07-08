#include <stdlib.h>
#include <string.h>

#include "mlfq.h"

static void log_tick(int *log, int log_capacity, int time, int proc_idx) {
    if (log != NULL && time >= 0 && time < log_capacity) {
        log[time] = proc_idx;
    }
}

static void finish_process(Process *proc, int time) {
    proc->state = PROC_STATE_FINISHED;
    proc->finish_time = time;
    proc->turnaround_time = proc->finish_time - proc->arrival_time;
    proc->wait_time = proc->turnaround_time - proc->burst_time;
}

/*
 * Поиск наиболее приоритетной непустой очереди.
 * Возвращает номер уровня или -1, если все пусты.
 */
static int find_best_level(ProcQueue **queues, int num_levels) {
    int lv;
    for (lv = 0; lv < num_levels; lv++) {
        if (!is_queue_empty(queues[lv])) {
            return lv;
        }
    }
    return -1;
}

/* Инициализация массива уровней для каждого процесса по его приоритету */
static void init_proc_levels(int *proc_level, const Process *procs,
                             int count, int num_levels) {
    int i;
    for (i = 0; i < count; i++) {
        proc_level[i] = procs[i].priority;
        if (proc_level[i] >= num_levels) {
            proc_level[i] = num_levels - 1;
        }
        if (proc_level[i] < 0) {
            proc_level[i] = 0;
        }
    }
}

/* Выделение массива очередей. Возвращает NULL при ошибке */
static ProcQueue **create_level_queues(int num_levels, int queue_cap) {
    ProcQueue **queues;
    int lv, i;

    queues = (ProcQueue **)malloc((size_t)num_levels * sizeof(ProcQueue *));
    if (queues == NULL) {
        return NULL;
    }

    for (lv = 0; lv < num_levels; lv++) {
        queues[lv] = create_queue(queue_cap);
        if (queues[lv] == NULL) {
            for (i = 0; i < lv; i++) {
                free_queue(queues[i]);
            }
            free(queues);
            return NULL;
        }
    }

    return queues;
}

static void free_level_queues(ProcQueue **queues, int num_levels) {
    int lv;
    if (queues == NULL) {
        return;
    }
    for (lv = 0; lv < num_levels; lv++) {
        free_queue(queues[lv]);
    }
    free(queues);
}

SchedStats mlfq_nonpreemptive(Process *procs, int count,
                              int num_levels, const int *level_quanta,
                              int *log, int log_capacity) {
    ProcQueue **queues;
    int *proc_level;
    int time = 0;
    int completed = 0;
    int context_switches = 0;
    int running = -1;
    int running_level = -1;
    int quantum_left = 0;
    int i, best;

    if (procs == NULL || count <= 0 || num_levels <= 0 ||
        num_levels > MLFQ_MAX_LEVELS || level_quanta == NULL) {
        SchedStats empty;
        memset(&empty, 0, sizeof(SchedStats));
        return empty;
    }

    queues = create_level_queues(num_levels, count + 1);
    if (queues == NULL) {
        SchedStats empty;
        memset(&empty, 0, sizeof(SchedStats));
        return empty;
    }

    proc_level = (int *)calloc((size_t)count, sizeof(int));
    if (proc_level == NULL) {
        free_level_queues(queues, num_levels);
        {
            SchedStats empty;
            memset(&empty, 0, sizeof(SchedStats));
            return empty;
        }
    }

    init_proc_levels(proc_level, procs, count, num_levels);

    while (completed < count) {
        /* допуск прибывших */
        for (i = 0; i < count; i++) {
            if (procs[i].arrival_time == time && procs[i].state == PROC_STATE_NEW) {
                procs[i].state = PROC_STATE_READY;
                queue_enqueue(queues[proc_level[i]], i);
            }
        }

        /* квант исчерпан - понижение и уступка */
        if (running >= 0 && quantum_left == 0) {
            if (running_level < num_levels - 1) {
                proc_level[running] = running_level + 1;
            }
            procs[running].state = PROC_STATE_READY;
            queue_enqueue(queues[proc_level[running]], running);
            running = -1;
            running_level = -1;
        }

        /* назначение из наиболее приоритетной непустой очереди */
        if (running == -1) {
            best = find_best_level(queues, num_levels);
            if (best >= 0) {
                queue_dequeue(queues[best], &running);
                running_level = best;
                quantum_left = level_quanta[best];
                procs[running].state = PROC_STATE_RUNNING;
                if (procs[running].start_time == -1) {
                    procs[running].start_time = time;
                }
                context_switches++;
            }
        }

        log_tick(log, log_capacity, time, running);

        /* исполнение одного такта */
        if (running >= 0) {
            procs[running].remaining_time--;
            quantum_left--;

            if (procs[running].remaining_time == 0) {
                finish_process(&procs[running], time + 1);
                completed++;
                running = -1;
                running_level = -1;
                quantum_left = 0;
            }
        }

        time++;
    }

    free(proc_level);
    free_level_queues(queues, num_levels);
    return compute_stats(procs, count, time, context_switches);
}

SchedStats mlfq_preemptive(Process *procs, int count,
                           int num_levels, const int *level_quanta,
                           int *log, int log_capacity) {
    ProcQueue **queues;
    int *proc_level;
    int time = 0;
    int completed = 0;
    int context_switches = 0;
    int running = -1;
    int running_level = -1;
    int quantum_left = 0;
    int i, best;
    int need_preempt;

    if (procs == NULL || count <= 0 || num_levels <= 0 ||
        num_levels > MLFQ_MAX_LEVELS || level_quanta == NULL) {
        SchedStats empty;
        memset(&empty, 0, sizeof(SchedStats));
        return empty;
    }

    queues = create_level_queues(num_levels, count + 1);
    if (queues == NULL) {
        SchedStats empty;
        memset(&empty, 0, sizeof(SchedStats));
        return empty;
    }

    proc_level = (int *)calloc((size_t)count, sizeof(int));
    if (proc_level == NULL) {
        free_level_queues(queues, num_levels);
        {
            SchedStats empty;
            memset(&empty, 0, sizeof(SchedStats));
            return empty;
        }
    }

    init_proc_levels(proc_level, procs, count, num_levels);

    while (completed < count) {
        need_preempt = 0;

        /* допуск прибывших */
        for (i = 0; i < count; i++) {
            if (procs[i].arrival_time == time && procs[i].state == PROC_STATE_NEW) {
                procs[i].state = PROC_STATE_READY;
                queue_enqueue(queues[proc_level[i]], i);
                /* проверка: прибывший имеет более высокий приоритет? */
                if (running >= 0 && proc_level[i] < running_level) {
                    need_preempt = 1;
                }
            }
        }

        /* квант исчерпан - понижение */
        if (running >= 0 && quantum_left == 0) {
            if (running_level < num_levels - 1) {
                proc_level[running] = running_level + 1;
            }
            procs[running].state = PROC_STATE_READY;
            queue_enqueue(queues[proc_level[running]], running);
            running = -1;
            running_level = -1;
        }

        /* вытеснение по приоритету */
        if (running >= 0 && need_preempt) {
            procs[running].state = PROC_STATE_READY;
            queue_enqueue(queues[proc_level[running]], running);
            running = -1;
            running_level = -1;
        }

        /* назначение */
        if (running == -1) {
            best = find_best_level(queues, num_levels);
            if (best >= 0) {
                queue_dequeue(queues[best], &running);
                running_level = best;
                quantum_left = level_quanta[best];
                procs[running].state = PROC_STATE_RUNNING;
                if (procs[running].start_time == -1) {
                    procs[running].start_time = time;
                }
                context_switches++;
            }
        }

        log_tick(log, log_capacity, time, running);

        /* исполнение одного такта */
        if (running >= 0) {
            procs[running].remaining_time--;
            quantum_left--;

            if (procs[running].remaining_time == 0) {
                finish_process(&procs[running], time + 1);
                completed++;
                running = -1;
                running_level = -1;
                quantum_left = 0;
            }
        }

        time++;
    }

    free(proc_level);
    free_level_queues(queues, num_levels);
    return compute_stats(procs, count, time, context_switches);
}
