/*
 * Copyright (C) 2025 Orange
 *
 * This file is subject to the terms and conditions of the GNU Lesser
 * General Public License v2.1. See the file LICENSE in the top level
 * directory for more details.
 */

/**
 * @ingroup     sys_tinycontainer
 * @{
 *
 * @file
 * @brief       TinyContainer Watchdog sub-module implementation
 *
 * @author      Samuel Legouix <samuel.legouix@orange.com>
 *
 * @}
 */

#define DEBUG_ENABLE 0
#include "debug.h"

#include "tinycontainer/security/watchdog/watchdog.h"

#include "irq.h"
#include "periph/pm.h"
#include "sched.h"
#include "thread.h"
#include "ztimer.h"

void kill_callback(void* arg) {
    unsigned state = irq_disable();

    watchdog_t* watchdog = (watchdog_t*)arg;

    if (thread_get(watchdog->pid) != watchdog->thread) {
        /* nothing to do: the thread doesn't exist anymore */
        irq_restore(state);
        return;
    }

    if (watchdog->thread->status >= STATUS_RUNNING) {
        /* the thread is running, kill it */
        sched_threads[watchdog->pid] = NULL;
        sched_num_threads--;
        sched_set_status(watchdog->thread, STATUS_STOPPED);
        sched_context_switch_request = 1;
    } else if (watchdog->thread->status >= STATUS_SLEEPING) {
        /* the thread can't be killed yet */
        if (watchdog->retries < watchdog->max_retries) {
            /* wait a little bit */
            if (watchdog_trigger(watchdog, watchdog->retry_interval) != 0) {
                /* fallback to an altervative mitigation approach */
                sched_change_priority(watchdog->thread, THREAD_PRIORITY_IDLE -1);
            }
        } else {
            /* fallback to an altervative mitigation approach */
            sched_change_priority(watchdog->thread, THREAD_PRIORITY_IDLE-1);
        }
    } else if (watchdog->thread->status == STATUS_ZOMBIE) {
        /* the thread will not run anymore */
    } else /*STATUS_STOPPED*/ {
        /* the thread is already killed */
    }

    irq_restore(state);
}

void restart_callback(void* arg) {
    (void)arg;
    pm_reboot();
}

/* Public functions
 * ----------------
 */

int watchdog_arm(watchdog_t* watchdog, watchdog_action_t action) {
    if (watchdog == NULL) {
        return -1;
    }

    watchdog->thread = thread_get_active();
    watchdog->pid = thread_getpid_of(watchdog->thread);

    switch (action) {
    case WATCHDOG_ACTION_KILL:
        watchdog->timer.callback = kill_callback;
        break;
    case WATCHDOG_ACTION_RESTART:
        watchdog->timer.callback = restart_callback;
    }

    watchdog->retry_interval = WATCHDOG_DEFAULT_RETRY_INTERVAL; /* ms */
    watchdog->max_retries = WATCHDOG_DEFAULT_MAX_RETRIES;

    watchdog->timer.arg = (void*) watchdog;

    return 0;
}

int watchdog_trigger(watchdog_t* watchdog, uint32_t timeout) {
    if (watchdog == NULL) {
        return -1;
    }

    watchdog->retries = 0;
    ztimer_set(ZTIMER_MSEC, &watchdog->timer, timeout);

    return 0;
}

void watchdog_reset(watchdog_t* watchdog) {
    if (watchdog == NULL) {
        return;
    }

    ztimer_remove(ZTIMER_MSEC, &watchdog->timer);
}
