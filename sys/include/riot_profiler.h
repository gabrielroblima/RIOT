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
 * @details     If riot_profile module is used, all call to RIOT_PROFILER_LOG with register the event string 
 *              and and clock tick when the event has been emited. Then when the event store is full or
 *              when riot_profiler_flush() is called, the list of event are printed to console using the 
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
 * @def RIOT_PROFILER_CLOCK
 * 
 * @brief Set the profiler clock provided to ztimer function when using ztimer
 */
#ifndef RIOT_PROFILER_CLOCK
#  define RIOT_PROFILER_CLOCK ZTIMER_USEC
#endif

/**
 * @def RIOT_PROFILER_NB_EVENT_STORE_SIZE
 * 
 * @brief Set the number of event stored in the profiler before automatically flushing the event to the console
 */
#ifndef RIOT_PROFILER_NB_EVENT_STORE_SIZE
// Should be supperior to 2
#  define RIOT_PROFILER_NB_EVENT_STORE_SIZE 128
#endif

#if RIOT_PROFILER_NB_EVENT_STORE_SIZE < 3
#  error "RIOT_PROFILER_NB_EVENT_STORE_SIZE should be superior or equal to 3"
#endif

#define _RIOT_PROFILER_LINE_TO_STRING2(x) #x
#define _RIOT_PROFILER_LINE_TO_STRING(x)  _RIOT_PROFILER_LINE_TO_STRING2(x)

/**
 * @def RIOT_PROFILER_USE_DWT
 * 
 * @brief If equal 1 the profiler will use DWT (Data Watchpoint and Trace) to get current tick. (Default to 0)
 */
#ifndef RIOT_PROFILER_USE_DWT
#  define RIOT_PROFILER_USE_DWT 0
#endif

/**
 * @def RIOT_PROFILER_USE_DWT
 * 
 * @brief If equal 1 the profiler will use ztimer to get current tick. (Default to 1) 
 */
#ifndef RIOT_PROFILER_USE_ZTIMER
#  define RIOT_PROFILER_USE_ZTIMER 1
#endif

#if RIOT_PROFILER_USE_ZTIMER == 1 && RIOT_PROFILER_USE_DWT == 1 || RIOT_PROFILER_USE_ZTIMER == 0 && RIOT_PROFILER_USE_DWT == 0
#  error "Either RIOT_PROFILER_USE_ZTIMER or RIOT_PROFILER_USE_DWT should be set to 1"
#endif

/**
 * @def RIOT_PROFILER_ENABLE
 * 
 * @brief Can be set to 0 to force the profiler to be disabled for a specific file
 */
#if !defined(RIOT_PROFILER_ENABLE)
#  if IS_USED(MODULE_RIOT_PROFILER)
#    define RIOT_PROFILER_ENABLE 1
#  else
#    define RIOT_PROFILER_ENABLE 0
#  endif
#endif

/**
 * @brief   Initialize the profiler and used timers
 * This set is required to use the profiler
 */
static inline void riot_profiler_start(void)
{
    if (RIOT_PROFILER_ENABLE) {
#if RIOT_PROFILER_USE_DWT
        DWT->CYCCNT = 0;
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
#endif
#if RIOT_PROFILER_USE_ZTIMER
        ztimer_acquire(RIOT_PROFILER_CLOCK);
#endif
    }
}

/**
 * @brief   Flush the profiler log to the console
 */
void riot_profiler_flush(void);

#define RIOT_PROFILER_CONCAT_EVENT(event_type) event_type "|" __FILE__ ":" _RIOT_PROFILER_LINE_TO_STRING(__LINE__)

/**
 * @def RIOT_PROFILER_LOG(event_type) 
 * 
 * @brief Register an event in the profiler with the given event type, an arg set to 0, the current thread pid, and the current clock tick
 * If the event store is full, the event store will be flushed (events will be print to console)
 * @param event_type a string with the name of the event
 */
#define RIOT_PROFILER_LOG(event_type)                                         \
    do {                                                                 \
        if (RIOT_PROFILER_ENABLE) {                                           \
            riot_profiler_log_with_arg(RIOT_PROFILER_CONCAT_EVENT(event_type), 0); \
        }                                                                \
    } while (0)

/**
 * @def RIOT_PROFILER_LOG_WITH_ARG(event_type, arg)
 * 
 * @brief Register an event in the profiler with the given event type and argument, the current thread pid, and the current clock tick
 * If the event store is full, the event store will be flushed (events will be print to console)
 * @param event_type a string with the name of the event
 * @param arg the argument of the event (an int32)
 */
#define RIOT_PROFILER_LOG_WITH_ARG(event_type, arg)                             \
    do {                                                                   \
        if (RIOT_PROFILER_ENABLE) {                                             \
            riot_profiler_log_with_arg(RIOT_PROFILER_CONCAT_EVENT(event_type), arg); \
        }                                                                  \
    } while (0)

/**
 * @def RIOT_PROFILER_FLUSH() 
 * 
 * @brief Function to flush the event store and print the registered events in the console
 */
#define RIOT_PROFILER_FLUSH()       \
    do {                       \
        if (RIOT_PROFILER_ENABLE) { \
            riot_profiler_flush();  \
        }                      \
    } while (0)

/**
 * @brief   Register an event of type event_type and with the provided arg in the profiler
 *
 * @param[in] event_type     String with the name of the event
* @param[in] arg             A int as an argument of the event
*/
void riot_profiler_log_with_arg(const char *event_type, uint32_t arg);

/**
 * @brief   Stop the profiler and the used timer 
 *
 */
static inline void riot_profiler_stop(void)
{
    if (RIOT_PROFILER_ENABLE) {
#if RIOT_PROFILER_USE_ZTIMER
        ztimer_release(RIOT_PROFILER_CLOCK);
#endif
        riot_profiler_flush();
    }
}

#ifdef __cplusplus
}
#endif

/** @} */
