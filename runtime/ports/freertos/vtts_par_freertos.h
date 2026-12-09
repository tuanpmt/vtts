/* SPDX-License-Identifier: Apache-2.0 */
/* vtts_par_freertos.h -- configuration of the two-core scheduler of vtts_par_freertos.c.
 *
 * Without any call here the port behaves as before: the first vtts_par_run creates the worker with
 * the default configuration (VTTS_PAR_CFG_DEFAULT) and passes run on two cores. An application
 * that wants one core with no worker task at all, or a worker at another priority, on another core
 * or with its stack in PSRAM, calls vtts_par_set_cores before its first synthesis. */
#ifndef VTTS_PAR_FREERTOS_H
#define VTTS_PAR_FREERTOS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int priority;    /* FreeRTOS priority of the worker */
    int core;        /* core the worker is pinned to; the synthesizing task should run on the other */
    size_t stack;    /* worker stack, bytes */
    int stack_psram; /* 1: stack and TCB in PSRAM (needs ESP-IDF 5.1+ and SPIRAM task stacks) */
} vtts_par_cfg;

/* What the first vtts_par_run uses when vtts_par_set_cores was never called. */
void vtts_par_default_cfg(vtts_par_cfg *cfg);

/* cores 1: delete the worker (if any); no worker is created later, vtts_par_run runs every pass on
 * the calling task. cores 2: (re)create the worker with cfg (NULL: vtts_par_default_cfg).
 * Call only while no synthesis runs. Returns 0; -1 when the worker could not be created (one core
 * stays selected); -2 for an invalid cfg (ESP32-S31: the worker must be on core 0, the core without
 * the PIE, since the synthesizing task has to run on core 1; a PSRAM stack without support for it). */
int vtts_par_set_cores(int cores, const vtts_par_cfg *cfg);

/* 2 while passes are split over two cores, else 1. */
int vtts_par_cores(void);

/* Keep the worker but run passes on one core (0) or on two again (1); `cores 1|2` of the firmware. */
void vtts_par_enable(int on);

/* ESP32-S31: whether the int8 layers also use core 0 (plain C kernels there). */
void vtts_par_simd_enable(int on);

/* Print the split statistics; reset them when reset is non-zero (`parstat` of the firmware). */
void vtts_par_stats(int reset);

#ifdef __cplusplus
}
#endif
#endif
