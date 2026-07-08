#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scheduler.h"

ProcQueue *create_queue(int capacity) {
    ProcQueue *q;

    if (capacity <= 0) {
        return NULL;
    }

    q = (ProcQueue *)malloc(sizeof(ProcQueue));
    if (q == NULL) {
        return NULL;
    }

    q->data = (int *)calloc((size_t)capacity, sizeof(int));
    if (q->data == NULL) {
        free(q);
        return NULL;
    }

    q->capacity = capacity;
    q->head = 0;
    q->tail = 0;
    q->size = 0;

    return q;
}

void free_queue(ProcQueue *q) {
    if (q == NULL) {
        return;
    }
    free(q->data);
    free(q);
}

int queue_enqueue(ProcQueue *q, int value) {
    if (q == NULL || q->size >= q->capacity) {
        return 0; /* переполнение */
    }

    q->data[q->tail] = value;
    q->tail = (q->tail + 1) % q->capacity;
    q->size++;
    return 1;
}

int queue_dequeue(ProcQueue *q, int *out_value) {
    if (q == NULL || q->size == 0) {
        return 0; /* очередь пуста */
    }

    if (out_value != NULL) {
        *out_value = q->data[q->head];
    }
    q->head = (q->head + 1) % q->capacity;
    q->size--;
    return 1;
}

int is_queue_empty(const ProcQueue *q) {
    if (q == NULL) {
        return 1;
    }
    return q->size == 0;
}

int get_queue_size(const ProcQueue *q) {
    if (q == NULL) {
        return 0;
    }
    return q->size;
}

SchedStats compute_stats(const Process *procs, int count, int total_time,
                         int context_switches) {
    SchedStats stats;
    int i;
    int busy_time = 0;

    memset(&stats, 0, sizeof(SchedStats));
    stats.total_processes = count;
    stats.total_time = total_time;
    stats.context_switches = context_switches;

    for (i = 0; i < count; i++) {
        if (procs[i].state == PROC_STATE_FINISHED) {
            stats.completed_processes++;
            stats.avg_wait_time += procs[i].wait_time;
            stats.avg_turnaround_time += procs[i].turnaround_time;
            busy_time += procs[i].burst_time;
        }
    }

    if (stats.completed_processes > 0) {
        stats.avg_wait_time /= stats.completed_processes;
        stats.avg_turnaround_time /= stats.completed_processes;
    }

    if (total_time > 0) {
        stats.cpu_utilization = 100.0 * (double)busy_time / (double)total_time;
    }

    return stats;
}
