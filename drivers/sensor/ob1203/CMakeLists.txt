# Copyright The Zephyr Project Contributors
# SPDX-License-Identifier: Apache-2.0

zephyr_library()

zephyr_library_sources(ob1203.c ob1203_conv.c)
zephyr_library_sources_ifdef(CONFIG_OB1203_TRIGGER ob1203_trigger.c)
zephyr_library_sources_ifdef(CONFIG_SENSOR_ASYNC_API ob1203_async.c ob1203_decoder.c)
zephyr_library_sources_ifdef(CONFIG_EMUL_OB1203 ob1203_emul.c)
zephyr_include_directories_ifdef(CONFIG_EMUL_OB1203 .)
