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
 * @brief       TinyContainer example
 *
 * @author      Samuel Legouix <samuel.legouix@orange.com>
 *
 * @}
 */

#include "tinycontainer.h"

#include <stdio.h>

bool is_verbose = false;
static int next_fd = 1000;

typedef struct {
    uint32_t id;
    int fd;
    int (*read)(uint8_t*, size_t);
    int (*write)(uint8_t*, size_t);
} ep_t;

#define MAX_NB_OF_EP 10
static ep_t eps[MAX_NB_OF_EP];
static unsigned int nb_of_ep = 0;

static inline bool is_epopen(ep_t * ep){
    return (ep->fd != -1);
}

static ep_t * search_epbyid(uint32_t id) {
    for (unsigned int i = 0; i < nb_of_ep; i++) {
        if (eps[i].id == id) {
            return &eps[i];
        }
    }

    return NULL;
}

static ep_t * search_epbyfd(int fd) {
    if (fd < 0) {
        return NULL;
    }

    for (unsigned int i = 0; i < nb_of_ep; i++) {
        if (eps[i].fd == fd) {
            return &eps[i];
        }
    }

    return NULL;
}

int io_driver_add(uint32_t endpoint_peer_id,
                  int (*read)(uint8_t*, size_t),
                  int (*write)(uint8_t*, size_t))
{
    if (nb_of_ep > MAX_NB_OF_EP) {
        return -1;
    }

    ep_t * ep = &eps[nb_of_ep];
    ep -> fd = -1;
    ep -> id = endpoint_peer_id;
    ep -> read = read;
    ep -> write = write;
    nb_of_ep++;

    return 0;
}

void io_driver_verbose(void) {
    is_verbose = !is_verbose;
}

static int io_open(uint32_t endpoint_peer_id)
{
    ep_t * ep = search_epbyid(endpoint_peer_id);
    if (ep != NULL && !is_epopen(ep)) {
        if (is_verbose) {
            printf("IO:%d:%" PRIu32 ": opening\n", next_fd, endpoint_peer_id);
        }
        ep->fd = next_fd++;
        return ep->fd;
    }

    if (is_verbose) {
        printf("IO::%" PRIu32 ": ERROR: could not open\n",
               endpoint_peer_id);
    }

    return -1;
}

static int io_close(int fd)
{
    ep_t * ep = search_epbyfd(fd);

    if (ep != NULL) {
        if (is_verbose) {
            printf("IO:%d:%" PRIu32 ": close\n", fd, ep->id);
        }
        ep->fd = -1;
        return 0;
    }

    if (is_verbose) {
        printf("IO:%d:: ERROR: could not close\n", fd);
    }

    return -1;
}

static int io_read(int fd, uint8_t *buffer, size_t buffer_size)
{
    ep_t * ep = search_epbyfd(fd);

    if (ep == NULL) {
        if (is_verbose) {
            printf("IO:%d:: ERROR: read endpoint is not open", fd);
        }
        return -1;
    } else if (ep -> read == NULL) {
        if (is_verbose) {
            printf("IO:%d:%" PRIu32 ": ERROR: no read() operation on this"
                   " endpoint!\n", fd, ep->id);
        }
        return -1;
    }

    int ret = ep->read(buffer, buffer_size);
    if (ret > 0) {
        if (is_verbose) {
            printf("IO:%d:%" PRIu32 ": ", fd, ep->id);
            for (int i = 0; i < ret; i++) {
                printf("%02X ", buffer[i]);
            }
            printf("\n");
            printf("IO:%d:%" PRIu32 ": %d bytes of %zu have been read\n",
                   fd, ep->id,
                   ret, buffer_size);
        }
        return ret;
    }

    if (is_verbose) {
        printf("IO:%d:%" PRIu32 ": ERROR: "
               "%d was returned when trying to read %zu bytes\n",
               fd, ep->id, ret, buffer_size);
    }

    return ret;
}

static int io_write(int fd, uint8_t *buffer, size_t buffer_size)
{
    ep_t * ep = search_epbyfd(fd);

    if (ep == NULL) {
        if (is_verbose) {
            printf("IO:%d:: ERROR: written endpoint is not open", fd);
        }
        return -1;
    } else if (ep -> write == NULL) {
        if (is_verbose) {
            printf("IO:%d:%" PRIu32 ": ERROR: no write() operation on this"
                   " endpoint!\n", fd, ep->id);
        }
        return -1;
    }

    int ret = ep->write(buffer, buffer_size);
    if (ret > 0) {
        if (is_verbose) {
            printf("IO:%d:%" PRIu32 ": ", fd, ep->id);
            for (int i = 0; i < ret; i++) {
                printf("%02X ", buffer[i]);
            }
            printf("\n");
            printf("IO:%d:%" PRIu32 ": %d bytes of %zu have been written\n",
                   fd, ep->id,
            ret, buffer_size);
        }
        return ret;
    }

    if (is_verbose) {
        printf("IO:%d:%" PRIu32 ": ERROR: "
               "%d was returned when trying to write %zu bytes\n",
               fd, ep->id, ret, buffer_size);
    }

    return ret;
}

tinycontainer_io_driver_t io_driver = {
    .open = io_open,
    .close = io_close,
    .read = io_read,
    .write = io_write
};
