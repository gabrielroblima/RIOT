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
 * @brief       TinyContainer Runtime sub-module implementation for native
 *              functions
 *
 * @author      Samuel legouix <samuel.legouix@orange.com>
 * @author      Bastien BUIL <bastien.buil@orange.com>
 *
 * @}
 */

/* note: using ENABLE_DEBUG isn't clean: we should add a global directive to
 *       activate/deactivate console logging
 */
/* by default all messages from containers are send to the console */
#define ENABLE_DEBUG 1
#include "debug.h"

#include <stdbool.h>
#include <string.h>

#include "nanocbor/nanocbor.h"
#include "riot_profiler.h"

#include "tinycontainer/runtime/runtime_natives.h"
#include "tinycontainer/service/service_runtime.h"
#include "tinycontainer/security/sthread/sthread.h"

static service_io_t *get_io(void)
{
    service_shared_mem_t *shared_mem;

    shared_mem = (service_shared_mem_t *)sthread_getcalleecontext();
    service_io_t *io = (service_io_t *)&(shared_mem->rw.io);

    return io;
}

static memmgr_block_t *get_data(void)
{
    service_shared_mem_t *shared_mem;

    shared_mem = (service_shared_mem_t *)sthread_getcalleecontext();
    return &shared_mem->ro.data;
}

void native_log(char *msg)
{
    if (msg[strlen(msg)-1] == '\n') {
        DEBUG("%s", msg);
    } else {
        DEBUG("%s\n", msg);
    }
}

int32_t native_get_data(uint32_t key, uint8_t *buf, uint32_t size) {

    /* retrieve the data memory block */
    memmgr_block_t *data = get_data();

    /* the data is key-value database encoded in a cbor map */
    nanocbor_value_t db;
    nanocbor_decoder_init(&db, data->ptr, data->size);
    nanocbor_value_t items;
    if (nanocbor_enter_map(&db, &items) < NANOCBOR_OK) {
        /* invalid data format: a cbor map is required */
        return -1;
    }

    /* now read the items of the CBOR map */
    while (!nanocbor_at_end(&items)) {

        /* first read the key */
        uint32_t item_key;
        if (nanocbor_get_uint32(&items, &item_key) < NANOCBOR_OK) {
            /* could not get item key */
            return -1;
        }

        /* check if the item key is matching the searched key */
        if (item_key == key) {

            /* the item key matched. Retrieving the item value */
            const uint8_t *item_value = NULL;
            size_t item_value_len = 0;
            if (nanocbor_get_bstr(&items,
                                  &item_value,
                                  &item_value_len) < NANOCBOR_OK) {
                /* could not get item value */
                return -1;
            }

            /* checks that the buffer size if large enough */
            if (item_value_len > size) {
                /* provided buffer isn't large enough */
                return -1;
            }

            /* copy item value to the buffer an return the item size */
            memcpy(buf, item_value, item_value_len);
            return item_value_len;
        }
    }

    /* key wasn't found ! */
    return -1;
}

int32_t native_open(uint32_t endpoint_id)
{
    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_NATIVE_OPEN");
    /* retrieve the io */
    service_io_t *io = get_io();

    /* setup the io */
    io->syscall_id = SERVICE_SYSCALL_OPEN;
    io->fd = endpoint_id;

    /* perform the open syscall */
    int32_t fd = service_syscall();
    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_NATIVE_OPEN_END");

    return fd;
}

int32_t native_read(int32_t fd, uint8_t *buf, uint32_t size)
{
    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_NATIVE_READ");
    /* retrieve the io */
    service_io_t *io = get_io();

    /* setup the io */
    io->syscall_id = SERVICE_SYSCALL_READ;
    io->fd = fd;
    io->size = size;

    /* perform the syscall */
    int32_t nb_of_bytes =  service_syscall();

    if (nb_of_bytes > 0) {
        memcpy(buf, io->buffer, nb_of_bytes);
    }
    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_NATIVE_READ_END");

    return nb_of_bytes;
}

int32_t native_write(int32_t fd, uint8_t *buf, uint32_t size)
{
    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_NATIVE_WRITE");
    /* retrieve the io */
    service_io_t *io = get_io();

    /* setup the io */
    io->syscall_id = SERVICE_SYSCALL_WRITE;
    io->fd = fd;
    io->size = size;
    memcpy(io->buffer, buf, size);

    /* perform the syscall */
    int32_t nb_of_bytes =  service_syscall();
    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_NATIVE_WRITE_END");

    return nb_of_bytes;
}

int32_t native_close(int32_t fd)
{
    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_NATIVE_CLOSE");
    /* retrieve the io */
    service_io_t *io = get_io();

    /* setup the io */
    io->syscall_id = SERVICE_SYSCALL_CLOSE;
    io->fd = fd;

    /* perform the syscall */
    int32_t ret =  service_syscall();

    RIOT_PROFILER_LOG("TINYCONTAINER_CONTAINER_NATIVE_CLOSE_END");

    return ret;
}
