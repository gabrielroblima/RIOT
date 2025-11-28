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
 * @brief       functions that will be exposed to WAMR runtime
 *
 * @author      Gregory Holder <gregory.holder76@gmail.com>
 * @author      Samuel Legouix <samuel.legouix@orange.com>
 *
 * @}
 */

#ifndef WAMR_NATIVES_H
#define WAMR_NATIVES_H

#ifdef __cplusplus
extern "C" {
#endif

#include "wamr_env.h"

bool register_natives(wamr_env_t *);

#ifdef __cplusplus
}
#endif

#endif /* WAMR_NATIVES_H */
