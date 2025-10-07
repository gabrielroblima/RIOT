/*
 * Copyright (C) 2022-2025 Orange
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
 * @brief       TinyContainer WAMR runtime implementation
 *
 * @author      Samuel legouix <samuel.legouix@orange.com>
 * @author      Gregory Holder <gregory.holder76@gmail.com>
 *
 * @}
 */

#include <string.h>
#include <stdlib.h>

#define ENABLE_DEBUG 0
#include "tinycontainer/debugging.h"

#include "ztimer.h"

#include "tinycontainer/runtime/runtime_impl.h"
#include "wamr.h"
#include "wamr_env.h"
#include "wamr_natives.h"

/* macro to get the error message when a wamr_env function fails */
#define GET_EXCEPTION(handle) \
        (wamr_env_get_error_buffer(&handle->env))

/* cs4wamr module slot */
#define CS4WAMR_MODULE_SLOT_ID 0

/* cs4wamr instance slot */
#define CS4WAMR_INSTANCE_SLOT_ID 0

/* cs4wamr functions slots */
#define CS4WAMR_START_FUNC_SLOT_ID 0
#define CS4WAMR_LOOP_FUNC_SLOT_ID 1
#define CS4WAMR_STOP_FUNC_SLOT_ID 2

static struct InterpHandle handles[MAX_HANDLES] = { 0 };
static bool is_initialised = false;

static bool runtime_init(void)
{
    /* if already initialised, return early */
    if (is_initialised) {
        return true;
    }

    /* clear our handles */
    memset(handles, 0, sizeof(handles));

    /* initialize wamr_env */
    wamr_env_init();

    /* we are now initialized */
    is_initialised = true;

    return true;
}

static runtime_handle_t handle_init(void)
{
    struct InterpHandle *new_handle = NULL;

    /* Loop through all allocated handles until one not in use is found */
    for (uint8_t i = 0; i < MAX_HANDLES; i++) {
        if (!handles[i].is_used) {
            new_handle = &handles[i];
            break;
        }
    }

    if (new_handle == NULL) {
        DEBUG_PID("EE unable to get runtime handle\n");
        return NULL;
    }

    if (!runtime_init()) {
        DEBUG_PID("EE unable to init container runtime\n");
        return NULL;
    }

    if (wamr_env_init_env(&new_handle->env,
                          (char *)new_handle->heap_buf,
                          WAMR_HEAP_BUF_SIZE,
                          WAMR_ERROR_BUF_SIZE) != 0) {
        DEBUG_PID("EE unable to init container's wamr_env\n");
        return NULL;
    }

    new_handle->is_used = true;

    return new_handle;
}

static bool handle_destroy(runtime_handle_t handle)
{
    struct InterpHandle *h = (struct InterpHandle *)handle;

    if (h == NULL || !h->is_used) {
        return false;
    }

    /* note: we don't follow the wamr deinialization procedure (see the document
     *       wamr/doc/embed_wamr.md#the-deinitialization-procedure), because all
     *       memory used by wamr is stored into the handle and it is easier to
     *       just set it to zero.
     */

    memset(h, 0, sizeof(struct InterpHandle));

    return true;
}

runtime_handle_t runtime_create(memmgr_block_t *data, memmgr_block_t *code)
{
    LOG_ENTER();

    /* we don't need data here */
    (void)data;

    /* try to get a new handle. If not possible, just return NULL. */
    struct InterpHandle *new_handle = handle_init();
    wamr_env_t *env = &new_handle->env;

    if (new_handle == NULL) {
        DEBUG_PID("EE unable to get runtime handle\n");
        goto container_create_fail;
    }

    /* register the native functions */
    if (!register_natives(env)) {
        DEBUG_PID("EE unable to register native function\n");
        goto container_create_fail;
    }

    /* Load the module from the bytecode */
    if (wamr_env_load_mod(env,
                          code->ptr, code->size,
                          CS4WAMR_MODULE_SLOT_ID) != 0) {
        DEBUG_PID("EE unable to load wasm module: %s\n",
                  GET_EXCEPTION(new_handle));
        goto container_create_fail;
    }

    /* Instantiate the module and create wamr execution environment */
    if (wamr_env_load_mod_inst(env,
                               CS4WAMR_MODULE_SLOT_ID,
                               CS4WAMR_INSTANCE_SLOT_ID,
                               WAMR_STACK_SIZE) != 0) {
        DEBUG_PID("EE unable to instantiate wasm module: %s\n",
                  GET_EXCEPTION(new_handle));
        goto container_create_fail;
    }

    /* Lookup the associated start, loop and stop functions */
    if (wamr_env_load_func(env,
                           CS4WAMR_INSTANCE_SLOT_ID,
                           CS4WAMR_START_FUNC_SLOT_ID,
                           "start") != 0) {
        DEBUG_PID("EE unable to load the 'start' function: %s\n",
                  GET_EXCEPTION(new_handle));
        goto container_create_fail;
    }
    if (wamr_env_load_func(env,
                           CS4WAMR_INSTANCE_SLOT_ID,
                           CS4WAMR_LOOP_FUNC_SLOT_ID,
                           "loop") != 0) {
        DEBUG_PID("EE unable to load the 'loop' function: %s\n",
                  GET_EXCEPTION(new_handle));
        goto container_create_fail;
    }
    if (wamr_env_load_func(env,
                           CS4WAMR_INSTANCE_SLOT_ID,
                           CS4WAMR_STOP_FUNC_SLOT_ID,
                           "stop") != 0) {
        DEBUG_PID("EE unable to load the 'stop' function: %s\n",
                  GET_EXCEPTION(new_handle));
        goto container_create_fail;
    }

    wamr_env_unload_env();

    LOG_EXIT();

    return new_handle;

container_create_fail:

    if (new_handle != NULL)
    {
        handle_destroy(new_handle);
    }
    wamr_env_unload_env();
    LOG_EXIT();
    return NULL;
}

void runtime_on_start(runtime_handle_t interp_handle)
{
    struct InterpHandle *handle = (struct InterpHandle *)interp_handle;

    if (wamr_env_call_func(
            &handle->env,
            CS4WAMR_INSTANCE_SLOT_ID,
            CS4WAMR_START_FUNC_SLOT_ID
            ) != 0) {
        DEBUG_PID("Failed to call start: %s\n", GET_EXCEPTION(handle));
    }
    wamr_env_unload_env();
}

int runtime_on_loop(runtime_handle_t interp_handle)
{
    struct InterpHandle *handle = (struct InterpHandle *)interp_handle;

    int32_t return_value = -1;

    if (wamr_env_call_func_with_args(
            &handle->env,
            CS4WAMR_INSTANCE_SLOT_ID,
            CS4WAMR_LOOP_FUNC_SLOT_ID,
            1,                          /* argc */
            (uint32_t *)&return_value   /* argv */
            ) != 0) {
        DEBUG_PID("Failed to call loop: %s\n", GET_EXCEPTION(handle));
    }
    wamr_env_unload_env();

    return return_value;
}

void runtime_on_stop(runtime_handle_t interp_handle)
{
    struct InterpHandle *handle = (struct InterpHandle *)interp_handle;

    if (wamr_env_call_func(
            &handle->env,
            CS4WAMR_INSTANCE_SLOT_ID,
            CS4WAMR_STOP_FUNC_SLOT_ID
            ) != 0) {
        DEBUG_PID("Failed to call stop: %s\n", GET_EXCEPTION(handle));
    }
    wamr_env_unload_env();
}

void runtime_on_finalize(runtime_handle_t interp_handle)
{
    LOG_ENTER();

    handle_destroy(interp_handle);

    LOG_EXIT();
}
