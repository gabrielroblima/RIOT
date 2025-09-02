/*
 * Copyright (C) 2025 Orange
 *
 * This file is subject to the terms and conditions of the GNU Lesser
 * General Public License v2.1. See the file LICENSE in the top level
 * directory for more details.
 */

/**
 * @ingroup     module_riot_profiler
 * @{
 *
 * @file
 * @brief       RIOT Profiler implementation
 *
 * @author      Bastien BUIL <bastien.buil@orange.com>
 * @todo        The profiler is not thread safe
 * @}
 */

#include "riot_profiler.h"
#include <stdio.h>

typedef struct
{
    const char *event_type;
    uint32_t tick;
    int32_t pid;
    int32_t arg;

} profiler_event_t;

static profiler_event_t events[PROFILER_NB_EVENT_STORE_SIZE];
static uint32_t event_count = 0;



static void _profiler_log(const char* event_type, uint32_t tick, int32_t pid, int32_t arg)
{
    profiler_event_t event = { .event_type = event_type, .tick = tick, .pid = pid, .arg = arg };
    if (PROFILER_NB_EVENT_STORE_SIZE == event_count) {
        printf("Automatic profiler flush\n");
        profiler_flush();
    }
    events[event_count++] = event;
}

void profiler_log_with_arg(const char* event_type, uint32_t arg)
{
    #if PROFILER_USE_DWT
    uint32_t tick = DWT->CYCCNT;
    #else
    uint32_t tick = ztimer_now(PROFILER_CLOCK);
    #endif
    kernel_pid_t pid = thread_getpid();
    _profiler_log(event_type, tick, pid, arg);
}

void profiler_flush(void)
{
    printf("\n");
    for(unsigned int i = 0; i < event_count; i++){
        printf("!Profiler{\"type\": \"%s\", \"arg\": %ld, \"pid\": %ld, \"tick\": %ld}\n", events[i].event_type, events[i].arg, events[i].pid, events[i].tick);
    }
    event_count = 0;
    PROFILER_LOG("PROFILER_FLUSH");
}
