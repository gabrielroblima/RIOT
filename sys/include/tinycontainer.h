/*
 * Copyright (C) 2023-2025 Orange
 *
 * This file is subject to the terms and conditions of the GNU Lesser
 * General Public License v2.1. See the file LICENSE in the top level
 * directory for more details.
 */

/**
 * @defgroup    sys_tinycontainer TinyContainer
 * @ingroup     sys
 * @brief       Containerisation solution for RIOT that support WASM and JerryScript.
 *
 * @experimental
 *
 * @{
 *
 * @file
 * @brief       Containerisation solution for RIOT that support WASM and JerryScript.
 *
 * @author      Samuel legouix <samuel.legouix@orange.com>
 */

#ifndef TINYCONTAINER_H
#define TINYCONTAINER_H

#include <stdint.h>

#include "sched.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief function pointers for io driver
 *
 * An io driver should implement bsd style functions to manage container
 * input/output.
 *
 * This driver structure is used to record these functions in TinyContainer.
 *
 * Note:
 *     - only one driver can be recorded. If multiple driver is required a
 *       generic router driver shall be recorded.
 *     - the calls to these functions are blocking: if data acquisition takes
 *       some time, the driver should return an error and let the container
 *       handle a retry.
 */
typedef struct {
    /**@brief bsd style open function recorded in the io driver */
    int (*open)(uint32_t endpoint_id);
    /**@brief bsd style close function recorded in the io driver */
    int (*close)(int fd);
    /**@brief bsd style read function recorded in the io driver */
    int (*read)(int fd, uint8_t *buffer, size_t buffer_size);
    /**@brief bsd style write function recorded in the io driver */
    int (*write)(int fd, uint8_t *buffer, size_t buffer_size);
} tinycontainer_io_driver_t;

/**
 * @brief  setup and start TinyContainer
 *
 * This function starts the two main processes of TinyContainer: a service
 * thread and a controller thread . The service thread is in charge of running
 * containers and the controller thread is used to manage containers lifecycle.
 *
 * The function first create the service thread and, on success, create the
 * controller thread.
 *
 * @param[in]   controller_prio    thread priority of thre Controller thread
 * @param[in]   service_prio       thread priority of the Service thread
 * @param[in]   containers_prio    thread priority of containers
 *
 * @return a the PID of the controller thread
 */
kernel_pid_t tinycontainer_init(uint8_t controller_prio,
                                uint8_t service_prio,
                                uint8_t containers_prio,
                                tinycontainer_io_driver_t *io_driver);

/**
 * @brief load a new container
 *
 * @return bool (true if the container has been loaded)
 */
bool tinycontainer_loadcontainer(uint8_t *metadata, int metadata_size,
                                 uint8_t *data, int data_size,
                                 uint8_t *code, int code_size);

/**
 * @brief unload a container
 *
 * @return bool (true if the container has been unloaded)
 */
bool tinycontainer_unloadcontainer(uint8_t *container_uid,
                                   size_t container_len);

/**
 * @brief start a container
 *
 * @return bool (true if the container has been started)
 */
bool tinycontainer_startcontainer(uint8_t *container_uid,
                                  size_t container_len);

/**
 * @brief stop a container
 *
 * @return bool (true if the container has been stopped)
 */
bool tinycontainer_stopcontainer(uint8_t *container_uid,
                                 size_t container_len);

/**
 * @brief check the running status of a container
 *
 * @return bool (true if the container is running)
 */
bool tinycontainer_iscontainerrunning(uint8_t *container_uid,
                                      size_t container_len);

#ifdef __cplusplus
}
#endif

#endif /* TINYCONTAINER_H */
/** @} */
