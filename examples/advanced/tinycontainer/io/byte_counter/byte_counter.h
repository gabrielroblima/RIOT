/*
 * This file declare the api for IO of the  endpoint
 *
 * Copyright (C) 2024-2025 Orange
 *
 * This file is subject to the terms and conditions of the GNU Lesser
 * General Public License v2.1. See the file LICENSE in the top level
 * directory of the TinyContainer module for more details.
 */

void byte_counter_init(void);
int byte_counter_read(uint8_t* buffer, size_t buffer_size);
int byte_counter_write(uint8_t* buffer, size_t buffer_size);
int byte_counter_cmd(int argc, char** argv);

