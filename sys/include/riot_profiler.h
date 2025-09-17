/*
 * Copyright (C) 2025 Orange
 *
 * This file is subject to the terms and conditions of the GNU Lesser
 * General Public License v2.1. See the file LICENSE in the top level
 * directory for more details.
 */

#pragma once

/**
 * @defgroup    sys_riot_profiler Profiler
 * @ingroup     sys
 * @brief       A profiler for RIOT OS
 *
 * @{
 *
 * @file
 * @details     If riot_profile module is used, all call to PROFILER_LOG with register the event string 
 *              and and clock tick when the event has been emited. Then when the event store is full or
 *              when profiler_flush() is called, the list of event are printed to console using the 
 *              following format : !Profiler{"type": "event_name", "arg": 42, "pid": 0, "tick": 432}
 *
 * @author      Bastien BUIL <bastien.buil@orange.com>
 */

#include <stdint.h>
#include <thread.h>
#include <ztimer.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @def PROFILER_CLOCK
 * 
 * @brief Set the profiler clock provided to ztimer function when using ztimer
 */
#ifndef PROFILER_CLOCK
#  define PROFILER_CLOCK ZTIMER_USEC
#endif

/**
 * @def PROFILER_NB_EVENT_STORE_SIZE
 * 
 * @brief Set the number of event stored in the profiler before automatically flushing the event to the console
 */
#ifndef PROFILER_NB_EVENT_STORE_SIZE
// Should be supperior to 2
#  define PROFILER_NB_EVENT_STORE_SIZE 128
#endif

#if PROFILER_NB_EVENT_STORE_SIZE < 3
#  error "PROFILER_NB_EVENT_STORE_SIZE should be superior or equal to 3"
#endif

#define _PROFILER_LINE_TO_STRING2(x) #x
#define _PROFILER_LINE_TO_STRING(x)  _PROFILER_LINE_TO_STRING2(x)

/**
 * @def PROFILER_USE_DWT
 * 
 * @brief If equal 1 the profiler will use DWT (Data Watchpoint and Trace) to get current tick. (Default to 0)
 */
#ifndef PROFILER_USE_DWT
#  define PROFILER_USE_DWT 0
#endif

/**
 * @def PROFILER_USE_DWT
 * 
 * @brief If equal 1 the profiler will use ztimer to get current tick. (Default to 1) 
 */
#ifndef PROFILER_USE_ZTIMER
#  define PROFILER_USE_ZTIMER 1
#endif

#if PROFILER_USE_ZTIMER == 1 && PROFILER_USE_DWT == 1 || PROFILER_USE_ZTIMER == 0 && PROFILER_USE_DWT == 0
#  error "Either PROFILER_USE_ZTIMER or PROFILER_USE_DWT should be set to 1"
#endif

/**
 * @def PROFILER_ENABLE
 * 
 * @brief Can be set to 0 to force the profiler to be disabled for a specific file
 */
#if !defined(PROFILER_ENABLE)
#  if IS_USED(MODULE_RIOT_PROFILER)
#    define PROFILER_ENABLE 1
#  else
#    define PROFILER_ENABLE 0
#  endif
#endif

/**
 * @brief   Initialize the profiler and used timers
 * This set is required to use the profiler
 */
static inline void profiler_start(void)
{
    if (PROFILER_ENABLE) {
#if PROFILER_USE_DWT
        DWT->CYCCNT = 0;
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
#endif
#if PROFILER_USE_ZTIMER
        ztimer_acquire(PROFILER_CLOCK);
#endif
    }
}

/**
 * @brief   Flush the profiler log to the console
 */
void profiler_flush(void);

#define PROFILER_CONCAT_EVENT(event_type) event_type "|" __FILE__ ":" _PROFILER_LINE_TO_STRING(__LINE__)

/**
 * @def PROFILER_LOG(event_type) 
 * 
 * @brief Register an event in the profiler with the given event type, an arg set to 0, the current thread pid, and the current clock tick
 * If the event store is full, the event store will be flushed (events will be print to console)
 * @param event_type a string with the name of the event
 */
#define PROFILER_LOG(event_type)                                         \
    do {                                                                 \
        if (PROFILER_ENABLE) {                                           \
            profiler_log_with_arg(PROFILER_CONCAT_EVENT(event_type), 0); \
        }                                                                \
    } while (0)

/**
 * @def PROFILER_LOG_WITH_ARG(event_type, arg)
 * 
 * @brief Register an event in the profiler with the given event type and argument, the current thread pid, and the current clock tick
 * If the event store is full, the event store will be flushed (events will be print to console)
 * @param event_type a string with the name of the event
 * @param arg the argument of the event (an int32)
 */
#define PROFILER_LOG_WITH_ARG(event_type, arg)                             \
    do {                                                                   \
        if (PROFILER_ENABLE) {                                             \
            profiler_log_with_arg(PROFILER_CONCAT_EVENT(event_type), arg); \
        }                                                                  \
    } while (0)

/**
 * @def PROFILER_FLUSH() 
 * 
 * @brief Function to flush the event store and print the registered events in the console
 */
#define PROFILER_FLUSH()       \
    do {                       \
        if (PROFILER_ENABLE) { \
            profiler_flush();  \
        }                      \
    } while (0)

/**
 * @brief   Register an event of type event_type and with the provided arg in the profiler
 *
 * @param[in] event_type     String with the name of the event
* @param[in] arg             A int as an argument of the event
*/
void profiler_log_with_arg(const char *event_type, uint32_t arg);

/**
 * @brief   Stop the profiler and the used timer 
 *
 */
static inline void profiler_stop(void)
{
    if (PROFILER_ENABLE) {
#if PROFILER_USE_ZTIMER
        ztimer_release(PROFILER_CLOCK);
#endif
        profiler_flush();
    }
}

#ifdef __cplusplus
}
#endif

/** @} */
