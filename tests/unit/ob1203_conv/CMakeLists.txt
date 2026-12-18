# Copyright The Zephyr Project Contributors
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(ob1203_conv)

set(OB1203_DIR ${ZEPHYR_CK_RA6M5_MODULE_DIR}/drivers/sensor/ob1203)

target_sources(app PRIVATE src/main.c ${OB1203_DIR}/ob1203_conv.c)
target_include_directories(app PRIVATE ${OB1203_DIR})
