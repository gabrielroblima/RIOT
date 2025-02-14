/*
 * This file implement the IO for the byte_counter endpoint
 *
 * Copyright (C) 2024-2025 Orange
 *
 * This file is subject to the terms and conditions of the GNU Lesser
 * General Public License v2.1. See the file LICENSE in the top level
 * directory of the TinyContainer module for more details.
 */

#include <stdio.h>
#include <stdint.h>

static uint8_t next_byte = 0;

void byte_counter_init(void) {
    /* nothing to do */
}

int byte_counter_read(uint8_t* buffer, size_t buffer_size) {
    for (int i = 0; i < (int)buffer_size; i++) {
        buffer[i] = next_byte++;
    }

    return buffer_size;
}

int byte_counter_write(uint8_t* buffer, size_t buffer_size) {
    (void)buffer;

    /* does nothing with the data sent */

    return buffer_size;
}

int byte_counter_cmd(int argc, char** argv) {
    (void)argc;
    (void)argv;
    printf("Error: byte_counter endpoint doesn't have any specific command");
    return 0;
}
