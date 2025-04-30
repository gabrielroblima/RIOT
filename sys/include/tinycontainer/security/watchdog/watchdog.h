/**
 *
 * Copyright (C) 2025, Orange.
 *
 * This file is subject to the terms and conditions of the GNU Lesser
 * General Public License v2.1. See the file LICENSE in the top level
 * directory for more details.
 */

/**
 * @ingroup sys_tinycontainer
 *
 * @{
 *
 * @file
 * @brief   API for Watchdog Timer sub-module of TinyContainer
 *
 *
 * This software Watchdog Timer is designed to monitor the execution of a riot
 * process. It operates by setting a predefined time limit for thread
 * completion. If the process does not reset the watchdog timer within this
 * timeframe, a predefined action is carried out, such as killing the thread or
 * restarting the system.
 *
 * @author  Samuel Legouix <samuel.legouix@orange.com>
 *
 */

#ifndef TINYCONTAINER_SECURITY_WATCHDOG_WATCHDOG_H
#define TINYCONTAINER_SECURITY_WATCHDOG_WATCHDOG_H

#include "ztimer.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * The retry interval, in millisecond, used when the thread to be killed is in
 * a blocking state.
 */
#define WATCHDOG_DEFAULT_RETRY_INTERVAL 100

/**
 * Defines how many time to wait before just decrease the thread priority.
 */
#define WATCHDOG_DEFAULT_MAX_RETRIES 10

/**
 * definition of supported actions
 */
typedef enum {
    WATCHDOG_ACTION_KILL,    /**< kill the current process */
    WATCHDOG_ACTION_RESTART, /**< restart the system */
} watchdog_action_t;

/**
 * definition of the watchdog type
 */
typedef struct {
    ztimer_t timer;           /**< timer used by the watchdog */
    thread_t* thread;         /**< thread associated to this watchdog */
    kernel_pid_t pid;         /**< pid of the associated thread */
    watchdog_action_t action; /**< action taken if the timer exceeds */
    /* the following members are used when the thread is in a blocking state */
    uint32_t retry_interval;  /**< how long to wait when the thread is in a
                                   blocking state */
    uint8_t max_retries;      /**< how many time to wait before just decrease
                                   the thread priority */
    uint8_t retries;          /**< current number of retries */
} watchdog_t;

/**
 * function to prepare a watchdog to monitor the current thread
 *
 * @return int 0 if watchdog is successfully prepared and -1 otherwise
 */
int watchdog_arm(watchdog_t* watchdog, watchdog_action_t action);

/**
 * function to start monitoring the thread.
 *
 * The configured action is performed if the watchdog timer exceeds the
 * specified time before the watchdog_reset() function is called.
 *
 * @param timeout the time in millisecond
 * @return int 0 if watchdog is successfully triggered and -1 otherwise
 */
int watchdog_trigger(watchdog_t* watchdog, uint32_t timeout);

/**
 * function to stop monitoring the thread.
 *
 * The watchdog can be reused using the function watchdog_trigger().
 */
void watchdog_reset(watchdog_t* watchdog);

#ifdef __cplusplus
}
#endif

#endif /* TINYCONTAINER_SECURITY_WATCHDOG_WATCHDOG_H */
/** @} */
