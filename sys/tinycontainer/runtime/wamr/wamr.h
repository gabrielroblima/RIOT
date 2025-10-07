/*
 * Copyright (C) 2022-2024, Orange.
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
 * @brief       TinyContainer WAMR runtime
 *
 * @author      Gregory Holder <gregory.holder76@gmail.com>
 * @author      Samuel Legouix <samuel.legouix@orange.com>
 *
 * @}
 */

#ifndef WAMR_H
#define WAMR_H

#include "wasm_export.h"
#include "wamr_env.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef TINYCONTAINER_NUMBER_OF_CONTAINERS
#define MAX_HANDLES   TINYCONTAINER_NUMBER_OF_CONTAINERS
#else
#define MAX_HANDLES   3
#endif

#ifdef TINYCONTAINER_WAMR_ERROR_BUF_SIZE
#define WAMR_ERROR_BUF_SIZE   TINYCONTAINER_WAMR_ERROR_BUF_SIZE
#else
#define WAMR_ERROR_BUF_SIZE   128
#endif /* TINYCONTAINER_WAMR_ERROR_BUF_SIZE*/

#ifdef TINYCONTAINER_WAMR_STACK_SIZE
#define WAMR_STACK_SIZE   TINYCONTAINER_WAMR_STACK_SIZE
#else
#define WAMR_STACK_SIZE   1024
#endif /* TINYCONTAINER_WAMR_STACK_SIZE*/

#ifdef TINYCONTAINER_WAMR_GLOBAL_SIZE
#define WAMR_GLOBAL_SIZE   TINYCONTAINER_WAMR_GLOBAL_SIZE
#else
#define WAMR_GLOBAL_SIZE   76
#endif /* TINYCONTAINER_WAMR_GLOBAL_SIZE */

#ifdef TINYCONTAINER_WAMR_HEAP_BUF_SIZE
#define WAMR_HEAP_BUF_SIZE   TINYCONTAINER_WAMR_HEAP_BUF_SIZE
#else
/* Note: we found that wamr requires 250 bytes + 4800 bytes per container to be
 *       able to run the container provided as example. Moreover, cs4wamr save
 *       the wamr globals and the wamr error buffer into the heap of the wamr
 *       instance.
 */
#define WAMR_HEAP_BUF_SIZE   (250 + 4800 * 1            /* wamr runtime     */ \
                              + WAMR_GLOBAL_SIZE        /* wamr globals     */ \
                              + WAMR_ERROR_BUF_SIZE     /* error buffer     */ \
                              + 16 /* cs4wamr overhead */)
#endif /* TINYCONTAINER_WAMR_HEAP_BUF_SIZE */

struct InterpHandle {
    bool is_used;
    bool is_initialized;
    wamr_env_t env;
    uint8_t heap_buf[WAMR_HEAP_BUF_SIZE];
};

/**
 * @brief Attempt to find a free runtime handle, assign it and return it.
 *
 * @details If this is the first handle to be used, it will also try to initialise the runtime.
 *
 *
 * @return A pointer to the handle, or NULL if no free handle was found.
 */
static runtime_handle_t handle_init(void);

/**
 * @brief Free a handle, which includes freeing the WASM module, instance and code.
 *
 * @details This will also free the memory used by the runtime if this is the last handle.
 *
 * @param[in] handle The handle to free.
 * @return true on success, false on error.
 */
static bool handle_destroy(runtime_handle_t handle);

static bool runtime_init(void);

#ifdef __cplusplus
}
#endif

#endif /* WAMR_H */
