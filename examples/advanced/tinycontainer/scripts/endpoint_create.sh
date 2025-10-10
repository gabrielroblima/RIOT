#!/bin/bash

# Copyright (C) 2024-2025 Orange
#
# This file is subject to the terms and conditions of the GNU Lesser
# General Public License v2.1. See the file LICENSE in the top level
# directory for more details.
#
# @author      Samuel legouix <samuel.legouix@orange.com>

ENDPOINT_ID=$1
ENDPOINT_DIR=$2
ENDPOINT_NAME=$(basename "$2")

test $# -ne 2 && echo  "$# args" && exit 1
test -d "${ENDPOINT_DIR}" && echo "directory already exit!" && exit 1
mkdir "${ENDPOINT_DIR}"

echo "${ENDPOINT_ID}"  > "${ENDPOINT_DIR}/endpoint_id"

test -f "${ENDPOINT_DIR}/${ENDPOINT_NAME}.c" ||
echo "\
/*
 * This file implement the IO for the ${ENDPOINT_NAME} endpoint
 *
 * Copyright (C) 2024-2025 Orange
 *
 * This file is subject to the terms and conditions of the GNU Lesser
 * General Public License v2.1. See the file LICENSE in the top level
 * directory of the TinyContainer module for more details.
 */

#include <stdio.h>
#include <stdint.h>

void ${ENDPOINT_NAME}_init(void) {
    //TODO: not yet implemented
}

int ${ENDPOINT_NAME}_read(uint8_t* buffer, size_t buffer_size) {
    //TODO: not yet implemented
    (void)buffer;
    (void)buffer_size;
    return -1;
}

int ${ENDPOINT_NAME}_write(uint8_t* buffer, size_t buffer_size) {
    //TODO: not yet implemented
    (void)buffer;
    (void)buffer_size;
    return -1;
}

int ${ENDPOINT_NAME}_cmd(int argc, char** argv) {
    //TODO: not yet implemented
    (void)argc;
    (void)argv;
    printf(\"${ENDPOINT_NAME} command is not yet implemented\");
    return 0;
}" > "${ENDPOINT_DIR}/${ENDPOINT_NAME}.c";

test -f "${ENDPOINT_DIR}/${ENDPOINT_NAME}.h" ||
  echo "\
/*
 * This file declare the api for IO of the ${ENDPOINT_NAME} endpoint
 *
 * Copyright (C) 2024-2025 Orange
 *
 * This file is subject to the terms and conditions of the GNU Lesser
 * General Public License v2.1. See the file LICENSE in the top level
 * directory of the TinyContainer module for more details.
 */

void ${ENDPOINT_NAME}_init(void);
int ${ENDPOINT_NAME}_read(uint8_t* buffer, size_t buffer_size);
int ${ENDPOINT_NAME}_write(uint8_t* buffer, size_t buffer_size);
int ${ENDPOINT_NAME}_cmd(int argc, char** argv);
" > "${ENDPOINT_DIR}/${ENDPOINT_NAME}.h";
