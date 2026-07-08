#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "process.h"
#include "scheduler.h"
#include "fifo.h"
#include "rr.h"
#include "mlfq.h"

#define LOG_SIZE 256

/*
 * Глубокое копирование массива процессов.
 * Необходимо для прогона одного набора данных через разные алгоритмы.
 */
static Process *clone_processes(const Process *src, int count) {
    Process *dst;
    if (src == NULL || count <= 0) {
        return NULL;
    }
    dst = create_processes(count);
    if (dst == NULL) {
        return NULL;
    }
    memcpy(dst, src, (size_t)count * sizeof(Process));
    return dst;
}

/* Печать таблицы всех процессов */
static void print_process_table(const Process *procs, int count) {
    int i;
    const char *state_str;

    if (procs == NULL || count <= 0) {
        return;
    }

    printf("+------+-----------+----------+-----------+----------+------------+----------+-----------+---------+------+-----------+\n");
    printf("| PID  | Имя       | Приор.   | Прибытие  |  Длинна  | Остаток    | Старт    |Завершение |Ожидание | Цикл | Состояние |\n");
    printf("+------+-----------+----------+-----------+----------+------------+----------+-----------+---------+------+-----------+\n");

    for (i = 0; i < count; i++) {
        switch (procs[i].state) {
            case PROC_STATE_NEW:      state_str = "НОВЫЙ";    break;
            case PROC_STATE_READY:    state_str = "ГОТОВ";    break;
            case PROC_STATE_RUNNING:  state_str = "РАБОТА";   break;
            case PROC_STATE_FINISHED: state_str = "ЗАВЕРШЕН"; break;
            default:                  state_str = "?";        break;
        }

        printf("| %-4d | %-11s | %-8d | %-9d | %-8d | %-10d | %-8d | %-9d | %-7d | %-4d | %-10s |\n",
               procs[i].pid, procs[i].name, procs[i].priority,
               procs[i].arrival_time, procs[i].burst_time,
               procs[i].remaining_time,
               procs[i].start_time, procs[i].finish_time,
               procs[i].wait_time, procs[i].turnaround_time,
               state_str);
    }

    printf("+------+-----------+----------+-----------+----------+------------+----------+-----------+---------+------+-----------+\n");
}

/* Печать статистики планировщика */
static void print_stats(const SchedStats *stats, const char *algo_name) {
    if (stats == NULL) {
        return;
    }

    printf("\n===== Статистика: %s =====\n", algo_name ? algo_name : "Н/Д");
    printf("Всего процессов:            %d\n", stats->total_processes);
    printf("Завершено процессов:        %d\n", stats->completed_processes);
    printf("Общее время:                %d\n", stats->total_time);
    printf("Переключений контекста:     %d\n", stats->context_switches);
    printf("Среднее время ожидания:     %.2f\n", stats->avg_wait_time);
    printf("Среднее время цикла:        %.2f\n", stats->avg_turnaround_time);
    printf("Утилизация процессора:      %.1f%%\n", stats->cpu_utilization);
    printf("========================================\n");
}

/*
 * Потактовая трассировка: для каждого такта показывает состояние
 * каждого процесса - работает, ожидает, завершен и тд.
 */
static void print_trace(const int *log, int total_time,
                        const Process *orig, int count) {
    int t, i;
    int *remaining;
    int *arrived;
    int *done;

    if (log == NULL || total_time <= 0 || orig == NULL || count <= 0) {
        return;
    }

    remaining = (int *)malloc((size_t)count * sizeof(int));
    arrived   = (int *)malloc((size_t)count * sizeof(int));
    done      = (int *)malloc((size_t)count * sizeof(int));
    if (remaining == NULL || arrived == NULL || done == NULL) {
        free(remaining); free(arrived); free(done);
        return;
    }

    for (i = 0; i < count; i++) {
        remaining[i] = orig[i].burst_time;
        arrived[i]   = 0;
        done[i]      = 0;
    }

    /* заголовок */
    printf("\n  t  |");
    for (i = 0; i < count; i++) {
        printf(" %-10s |", orig[i].name);
    }
    printf("\n-----+");
    for (i = 0; i < count; i++) {
        printf("-----------+");
    }
    printf("\n");

    for (t = 0; t < total_time; t++) {
        /* отмечаем прибытие */
        for (i = 0; i < count; i++) {
            if (orig[i].arrival_time <= t) {
                arrived[i] = 1;
            }
        }

        printf(" %3d |", t);

        for (i = 0; i < count; i++) {
            if (done[i]) {
                printf(" завершен  |");
            } else if (!arrived[i]) {
                printf("    --     |");
            } else if (log[t] == i) {
                printf(" РАБОТА[%d] |", remaining[i]);
            } else {
                printf(" ожидание  |");
            }
        }
        printf("\n");

        /* обновляем остаток для процесса на ЦП */
        if (log[t] >= 0 && log[t] < count) {
            remaining[log[t]]--;
            if (remaining[log[t]] == 0) {
                done[log[t]] = 1;
            }
        }
    }

    printf("-----+");
    for (i = 0; i < count; i++) {
        printf("-----------+");
    }
    printf("\n");

    free(remaining);
    free(arrived);
    free(done);
}

/* Краткая строка статистики для сравнительной таблицы */
static void print_stats_line(const char *label, const SchedStats *s) {
    printf("%s | %12.2f | %12.2f | %10.1f%% | %8d\n",
           label, s->avg_wait_time, s->avg_turnaround_time,
           s->cpu_utilization, s->context_switches);
}

/* Наборы тестовых процессов */
static void init_set_A(Process *procs) {
    process_init(&procs[0], 1, "П1", 0, 0,  6);
    process_init(&procs[1], 2, "П2", 0, 2,  4);
    process_init(&procs[2], 3, "П3", 0, 4,  2);
    process_init(&procs[3], 4, "П4", 0, 6,  3);
}

static void init_set_B(Process *procs) {
    process_init(&procs[0], 1, "П1", 0, 0,  8);
    process_init(&procs[1], 2, "П2", 0, 1,  4);
    process_init(&procs[2], 3, "П3", 0, 2,  9);
    process_init(&procs[3], 4, "П4", 0, 3,  5);
    process_init(&procs[4], 5, "П5", 0, 4,  2);
}

/* Набор с разными приоритетами для MLFQ */
static void init_set_C(Process *procs) {
    process_init(&procs[0], 1, "П1", 0, 0,  5);  /* высокий приоритет */
    process_init(&procs[1], 2, "П2", 1, 1,  3);  /* средний */
    process_init(&procs[2], 3, "П3", 2, 2,  7);  /* низкий */
    process_init(&procs[3], 4, "П4", 0, 3,  2);  /* высокий */
    process_init(&procs[4], 5, "П5", 1, 5,  4);  /* средний */
}

/* Набор для вытеснения по приоритету */
static void init_set_D(Process *procs) {
    process_init(&procs[0], 1, "Низ",  2, 0,  9);
    process_init(&procs[1], 2, "Выс",  0, 3,  3);
    process_init(&procs[2], 3, "Сре",  1, 5,  4);
}

/* ---------------------------------------------------------------------- */
/* Тест 1: FIFO невытесняющий                                             */
/* ---------------------------------------------------------------------- */

static void test_fifo_nonpreemptive_visual(void) {
    int count = 4;
    int log[LOG_SIZE];
    Process *procs = create_processes(count);
    SchedStats stats;

    printf("\n\n--- ТЕСТ 1: FIFO невытесняющий ---\n");
    printf("Набор: П1(прибытие=0,длинна=6), П2(прибытие=2,длинна=4),\n"
           "       П3(прибытие=4,длинна=2), П4(прибытие=6,длинна=3)\n");

    memset(log, -1, sizeof(log));
    init_set_A(procs);

    stats = fifo_nonpreemptive(procs, count, log, LOG_SIZE);

    print_trace(log, stats.total_time, procs, count);
    print_process_table(procs, count);
    print_stats(&stats, "FIFO невытесняющий");

    free_processes(procs);
}

/* ---------------------------------------------------------------------- */
/* Тест 2: FIFO вытесняющий                                               */
/* ---------------------------------------------------------------------- */

static void test_fifo_preemptive_visual(void) {
    int count = 4;
    int log[LOG_SIZE];
    Process *procs = create_processes(count);
    SchedStats stats;

    printf("\n\n--- ТЕСТ 2: FIFO вытесняющий ---\n");
    printf("Набор: П1(прибытие=0,длинна=6), П2(прибытие=2,длинна=4),\n"
           "       П3(прибытие=4,длинна=2), П4(прибытие=6,длинна=3)\n");

    memset(log, -1, sizeof(log));
    init_set_A(procs);

    stats = fifo_preemptive(procs, count, log, LOG_SIZE);

    print_trace(log, stats.total_time, procs, count);
    print_process_table(procs, count);
    print_stats(&stats, "FIFO вытесняющий");

    free_processes(procs);
}

/* ---------------------------------------------------------------------- */
/* Тест 3: RR невытесняющий                                      */
/* ---------------------------------------------------------------------- */

static void test_rr_nonpreemptive_visual(void) {
    int count = 4;
    int log[LOG_SIZE];
    Process *procs = create_processes(count);
    SchedStats stats;

    printf("\n\n--- ТЕСТ 3: RR невытесняющий (квант=2) ---\n");
    printf("Набор: П1(прибытие=0,длинна=6), П2(прибытие=2,длинна=4),\n"
           "       П3(прибытие=4,длинна=2), П4(прибытие=6,длинна=3)\n");

    memset(log, -1, sizeof(log));
    init_set_A(procs);

    stats = rr_nonpreemptive(procs, count, 2, log, LOG_SIZE);

    print_trace(log, stats.total_time, procs, count);
    print_process_table(procs, count);
    print_stats(&stats, "RR невытесняющий (к=2)");

    free_processes(procs);
}

/* ---------------------------------------------------------------------- */
/* Тест 4: RR вытесняющий                                        */
/* ---------------------------------------------------------------------- */

static void test_rr_preemptive_visual(void) {
    int count = 4;
    int log[LOG_SIZE];
    Process *procs = create_processes(count);
    SchedStats stats;

    printf("\n\n--- ТЕСТ 4: RR вытесняющий (квант=2) ---\n");
    printf("Набор: П1(прибытие=0,длинна=6), П2(прибытие=2,длинна=4),\n"
           "       П3(прибытие=4,длинна=2), П4(прибытие=6,длинна=3)\n");

    memset(log, -1, sizeof(log));
    init_set_A(procs);

    stats = rr_preemptive(procs, count, 2, log, LOG_SIZE);

    print_trace(log, stats.total_time, procs, count);
    print_process_table(procs, count);
    print_stats(&stats, "RR вытесняющий (к=2)");

    free_processes(procs);
}

/* ---------------------------------------------------------------------- */
/* Тест 5: MLFQ невытесняющий                                            */
/* ---------------------------------------------------------------------- */

static void test_mlfq_nonpreemptive_visual(void) {
    int count = 5;
    int log[LOG_SIZE];
    int level_quanta[] = {2, 4, 8};
    Process *procs = create_processes(count);
    SchedStats stats;

    printf("\n\n--- ТЕСТ 5: MLFQ невытесняющий (3 уровня, кванты 2/4/8) ---\n");
    printf("Набор: П1(приор=0,длинна=5), П2(приор=1,длинна=3),\n"
           "       П3(приор=2,длинна=7), П4(приор=0,длинна=2),\n"
           "       П5(приор=1,длинна=4)\n");

    memset(log, -1, sizeof(log));
    init_set_C(procs);

    stats = mlfq_nonpreemptive(procs, count, 3, level_quanta, log, LOG_SIZE);

    print_trace(log, stats.total_time, procs, count);
    print_process_table(procs, count);
    print_stats(&stats, "MLFQ невытесняющий");

    free_processes(procs);
}

/* ---------------------------------------------------------------------- */
/* Тест 6: MLFQ вытесняющий                                              */
/* ---------------------------------------------------------------------- */

static void test_mlfq_preemptive_visual(void) {
    int count = 3;
    int log[LOG_SIZE];
    int level_quanta[] = {2, 4, 8};
    Process *procs = create_processes(count);
    SchedStats stats;

    printf("\n\n--- ТЕСТ 6: MLFQ вытесняющий (вытеснение по приоритету) ---\n");
    printf("Набор: Низ(приор=2,прибытие=0,длинна=9),\n"
           "       Выс(приор=0,прибытие=3,длинна=3),\n"
           "       Сре(приор=1,прибытие=5,длинна=4)\n");

    memset(log, -1, sizeof(log));
    init_set_D(procs);

    stats = mlfq_preemptive(procs, count, 3, level_quanta, log, LOG_SIZE);

    print_trace(log, stats.total_time, procs, count);
    print_process_table(procs, count);
    print_stats(&stats, "MLFQ вытесняющий");

    free_processes(procs);
}

/* ---------------------------------------------------------------------- */
/* Тест 7: Сравнение всех 6 вариаций на одном наборе                      */
/* ---------------------------------------------------------------------- */

static void test_comparison_all(void) {
    int count = 5;
    int level_quanta[] = {2, 4, 8};
    Process *base;
    Process *p1, *p2, *p3, *p4, *p5, *p6;
    SchedStats s1, s2, s3, s4, s5, s6;

    printf("\n\n--- ТЕСТ 7: Сравнение 6 вариаций на наборе Б (5 процессов) ---\n");
    printf("Набор: П1(прибытие=0,длинна=8), П2(прибытие=1,длинна=4),\n"
           "       П3(прибытие=2,длинна=9), П4(прибытие=3,длинна=5),\n"
           "       П5(прибытие=4,длинна=2)\n\n");

    base = create_processes(count);
    init_set_B(base);

    p1 = clone_processes(base, count);
    p2 = clone_processes(base, count);
    p3 = clone_processes(base, count);
    p4 = clone_processes(base, count);
    p5 = clone_processes(base, count);
    p6 = clone_processes(base, count);

    s1 = fifo_nonpreemptive(p1, count, NULL, 0);
    s2 = fifo_preemptive(p2, count, NULL, 0);
    s3 = rr_nonpreemptive(p3, count, 2, NULL, 0);
    s4 = rr_preemptive(p4, count, 2, NULL, 0);
    s5 = mlfq_nonpreemptive(p5, count, 3, level_quanta, NULL, 0);
    s6 = mlfq_preemptive(p6, count, 3, level_quanta, NULL, 0);

    printf("-----------------------+--------------+--------------+-------------+---------\n");
    printf("      Алгоритм         |  Ср. ожид.   |   Ср. цикл   |   Утил. ЦП  | Перекл.\n");
    printf("-----------------------+--------------+--------------+-------------+---------\n");
    print_stats_line("FIFO невытесняющий    ", &s1);
    print_stats_line("FIFO вытесняющий      ", &s2);
    print_stats_line("RR невытесняющий (к=2)", &s3);
    print_stats_line("RR вытесняющий (к=2)  ", &s4);
    print_stats_line("MLFQ невытесняющий    ", &s5);
    print_stats_line("MLFQ вытесняющий      ", &s6);
    printf("-----------------------+--------------+--------------+-------------+---------\n");
    free_processes(base);
    free_processes(p1);
    free_processes(p2);
    free_processes(p3);
    free_processes(p4);
    free_processes(p5);
    free_processes(p6);
}

/* ---------------------------------------------------------------------- */
/* Тест 8: Влияние размера кванта                                         */
/* ---------------------------------------------------------------------- */

static void test_rr_quantum_sweep(void) {
    int count = 5;
    int quanta[] = {1, 2, 3, 4, 5, 8};
    int num_quanta = sizeof(quanta) / sizeof(quanta[0]);
    int i;
    Process *base, *copy;
    SchedStats stats;

    printf("\n\n--- ТЕСТ 8: Влияние размера кванта на RR алгоритм ---\n");
    printf("Набор Б. Сравнение невытесняющего и вытесняющего варианта.\n\n");

    base = create_processes(count);
    init_set_B(base);

    printf("--- Невытесняющий ---\n");
    printf("-------------+--------------+--------------+------------+---------\n");
    printf("    Квант    |  Ср. ожид.   |   Ср. цикл   |  Утил. ЦП  | Перекл.\n");
    printf("-------------+--------------+--------------+------------+---------\n");
    for (i = 0; i < num_quanta; i++) {
        copy = clone_processes(base, count);
        stats = rr_nonpreemptive(copy, count, quanta[i], NULL, 0);
        printf("квант=%-6d | %12.2f | %12.2f | %9.1f%% | %8d\n",
               quanta[i], stats.avg_wait_time, stats.avg_turnaround_time,
               stats.cpu_utilization, stats.context_switches);
        free_processes(copy);
    }

    printf("\n--- Вытесняющий ---\n");
    printf("-------------+--------------+--------------+------------+---------\n");
    printf("    Квант    |  Ср. ожид.   |   Ср. цикл   |  Утил. ЦП  | Перекл.\n");
    printf("-------------+--------------+--------------+------------+---------\n");
    for (i = 0; i < num_quanta; i++) {
        copy = clone_processes(base, count);
        stats = rr_preemptive(copy, count, quanta[i], NULL, 0);
        printf("квант=%-6d | %12.2f | %12.2f | %9.1f%% | %8d\n",
               quanta[i], stats.avg_wait_time, stats.avg_turnaround_time,
               stats.cpu_utilization, stats.context_switches);
        free_processes(copy);
    }

    free_processes(base);
}

int main(void) {

    test_fifo_nonpreemptive_visual();   
    test_fifo_preemptive_visual();      
    test_rr_nonpreemptive_visual();     
    test_rr_preemptive_visual();        
    test_mlfq_nonpreemptive_visual();   
    test_mlfq_preemptive_visual();      
    test_comparison_all();              
    test_rr_quantum_sweep();            

    return 0;
}
