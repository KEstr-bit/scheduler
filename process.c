#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "process.h"

Process *create_processes(int count) {
    Process *procs;

    if (count <= 0) {
        return NULL;
    }

    procs = (Process *)calloc((size_t)count, sizeof(Process));
    if (procs == NULL) {
        return NULL;
    }

    return procs;
}

void free_processes(Process *procs) {
    if (procs == NULL) {
        return;
    }
    free(procs);
}

void process_init(Process *proc, int pid, const char *name,
                  int priority, int arrival_time, int burst_time) {
    if (proc == NULL) {
        return;
    }

    memset(proc, 0, sizeof(Process));
    proc->pid = pid;
    if (name != NULL) {
        strncpy(proc->name, name, sizeof(proc->name) - 1);
        proc->name[sizeof(proc->name) - 1] = '\0';
    }
    proc->priority = priority;
    proc->arrival_time = arrival_time;
    proc->burst_time = burst_time;
    proc->remaining_time = burst_time;
    proc->start_time = -1;       /* ещё не начал выполнение */
    proc->finish_time = -1;
    proc->wait_time = 0;
    proc->turnaround_time = 0;
    proc->state = PROC_STATE_NEW;
}
