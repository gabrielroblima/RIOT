/*
 * Copyright (C) 2024-2025 Orange
 *
 * This file is subject to the terms and conditions of the GNU Lesser
 * General Public License v2.1. See the file LICENSE in the top level
 * directory of the TinyContainer module for more details.
 */

/**
 * @ingroup     examples
 * @{
 *
 * @file
 * @brief       TinyContainer example io driver
 *
 * @author      Samuel Legouix <samuel.legouix@orange.com>
 *
 * @}
 */

#ifndef IO_DRIVER_H
#define IO_DRIVER_H

#include "tinycontainer.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Our IO driver for endpoints */
extern tinycontainer_io_driver_t io_driver;

/* Add a new endpoint to the IO driver */
int io_driver_add(uint32_t endpoint,
                  int (*read)(uint8_t*, size_t),
                  int (*write)(uint8_t*, size_t));

/* Activate or deactivate IO tracing to console */
void io_driver_verbose(void);

#ifdef __cplusplus
}
#endif

#endif /* IO_DRIVER_H */
