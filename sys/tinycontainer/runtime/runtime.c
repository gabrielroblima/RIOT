/*
 * Copyright (C) 2020-2025 Orange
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
 * @brief       TinyContainer Runtime sub-module implementation
 *
 * @author      Samuel legouix <samuel.legouix@orange.com>
 * @author      Bastien BUIL <bastien.buil@orange.com>
 *
 * @}
 */

#define ENABLE_DEBUG 0
#include "debug.h"

#include "tinycontainer/runtime/runtime.h"
#include "tinycontainer/runtime/runtime_impl.h"
#include "tinycontainer/memmgr/memmgr_runtime.h"
#include "tinycontainer/service/service_runtime.h"
#include "tinycontainer/security/watchdog/watchdog.h"
#include "riot_profiler.h"

#include "ztimer.h"

bool runtime_init(void)
{
    /* not used yet */
    return true;
}

void *runtime_handler(void *arg)
{
    service_shared_mem_t *shared_memory = (service_shared_mem_t *)arg;

    /* retrieve the data and code part of the container */

    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_THREAD_CREATED");
    memmgr_block_t *data = &shared_memory->ro.data;
    memmgr_block_t *code = &shared_memory->ro.code;

    if (memmgr_getcontainer(data, code) < 0) {
        DEBUG("runtime_handler: failed to retrieve container from memory "
              "manager\n");
        return NULL;
    }

    /* create the container runtime */

    runtime_handle_t handle = runtime_create(data, code);

    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_LOADED");

    if (!handle) {
        DEBUG("runtime_handler: failed to create container runtime\n");
        runtime_on_finalize(handle);
        return NULL;
    }

    watchdog_t watchdog;
    if (watchdog_arm(&watchdog, WATCHDOG_ACTION_KILL) != 0 ) {
        DEBUG("runtime_handler: could not arm the watchdog");
        runtime_on_finalize(handle);
        return NULL;
    }

    if (watchdog_trigger(&watchdog, shared_memory->ro.start_exec_limit) != 0) {
        DEBUG("runtime_handler: could not trigger the watchdog");
        runtime_on_finalize(handle);
        return NULL;
    }
    RIOT_PROFILER_LOG("TINYCONTAINER_RUNTIME_STARTED");
    runtime_on_start(handle);
    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_STARTED");
    watchdog_reset(&watchdog);

    /* note: The documentation said that the clock shall be acquired.
     *       The code seems to work just like that. It would be necessary to
     *       look further into this topic.
     */
    uint32_t last_wakeup = ztimer_now(ZTIMER_MSEC);

    uint32_t loop_max_calls = shared_memory->ro.loop_max_calls;
    while (!shared_memory->ro.should_terminate &&
           loop_max_calls-- > 0 ) {
        if (watchdog_trigger(&watchdog,
                             shared_memory->ro.loop_exec_limit) != 0) {
            DEBUG("runtime_handler: could not trigger the watchdog");
            runtime_on_finalize(handle);
            return NULL;
        }
        RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_BEFORE_LOOP");
        int ret = runtime_on_loop(handle);
        RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_LOOP");
        watchdog_reset(&watchdog);

        /* to loop or not to loop... */
        if (ret  != 0) {
            break;
        }
        ztimer_periodic_wakeup(ZTIMER_MSEC, &last_wakeup,
                               shared_memory->ro.loop_call_period);
    }

    if (watchdog_trigger(&watchdog, shared_memory->ro.stop_exec_limit) != 0) {
        DEBUG("runtime_handler: could not trigger the watchdog");
        runtime_on_finalize(handle);
        return NULL;
    }
    runtime_on_stop(handle);
    watchdog_reset(&watchdog);

    runtime_on_finalize(handle);
    RIOT_PROFILER_LOG("TINYCONTAINER_RUNTIME_STOPPED");

    return NULL;
}
