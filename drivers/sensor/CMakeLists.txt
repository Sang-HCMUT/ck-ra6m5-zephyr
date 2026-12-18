# SPDX-License-Identifier: Apache-2.0

# Enabled once drivers/sensor/ob1203/ exists (day 3).
add_subdirectory_ifdef(CONFIG_SENSOR_OB1203 ob1203)
