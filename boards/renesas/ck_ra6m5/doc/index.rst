.. zephyr:board:: ck_ra6m5

Overview
********

The Renesas CK-RA6M5 Cloud Kit is a cloud connectivity evaluation board built
around the RA6M5 MCU (Arm Cortex-M33, 200 MHz, 2 MB code flash, 512 KB SRAM).
It carries a set of Renesas and TDK environmental sensors on one I2C bus and an
on-board SEGGER J-Link debugger.

**MCU and debug**

- R7FA6M5BH3CFC in a 176-pin LQFP package
- On-board J-Link OB (SWD) on the debug USB connector (J14)
- RL78/G1C USB-to-UART bridge for the console (J20)

**User interface**

- Three single-color user LEDs and one RGB LED
- One user button and one reset button

**Sensors on I2C0**

- HS3001 relative humidity and temperature sensor (0x44)
- OB1203 light, proximity and PPG sensor (0x53)
- ZMOD4410 indoor air quality sensor (0x32)
- ZMOD4510 outdoor air quality sensor (0x33)
- ICP-10101 barometric pressure sensor (0x63)
- ICM-20948 9-axis motion sensor (0x68)

**Connectivity and expansion**

- Ethernet (RMII), USB Full Speed
- Two Digilent Pmod connectors, Arduino (Uno R3) header
- Footprint for a cellular module (RYZ014A)

Hardware
********

The main crystal (X1, 24 MHz) is not fitted on this board. The PLL is fed by
the 16 MHz HOCO (divided by 2, multiplied by 20) to give the 200 MHz system
clock.

Detailed hardware features of the RA6M5 MCU group can be found in the
`RA6M5 Group User's Manual Hardware`_, and the board schematic in the
`CK-RA6M5 Schematic`_.

Supported Features
==================

.. zephyr:board-supported-hw::

Connections and IOs
===================

+------------+----------------+--------------------------------------+
| Function   | Pin            | Note                                 |
+============+================+======================================+
| Console    | P501/P502      | SCI5 TXD/RXD, USB bridge on J20      |
+------------+----------------+--------------------------------------+
| LED1 red   | P610           | ``led0``, active high                |
+------------+----------------+--------------------------------------+
| LED3 green | P609           | ``led1``, active high                |
+------------+----------------+--------------------------------------+
| LED4 blue  | P601           | ``led2``, active high                |
+------------+----------------+--------------------------------------+
| LED2 RGB   | P602/P603/P605 | red/green/blue, active low           |
+------------+----------------+--------------------------------------+
| S2         | P804           | ``sw0``, active low, IRQ1            |
+------------+----------------+--------------------------------------+
| I2C0       | P400/P401      | SCL/SDA, 400 kHz                     |
+------------+----------------+--------------------------------------+
| OB1203 INT | P403           | IRQ14                                |
+------------+----------------+--------------------------------------+

Programming and Debugging
*************************

.. zephyr:board-supported-runners::

Applications for the ``ck_ra6m5`` board target can be built, flashed, and
debugged in the usual way. See :ref:`build_an_application` and
:ref:`application_run` for more details.

Flashing
========

Connect the debug USB port to the host PC. The on-board J-Link OB is used by
default:

.. zephyr-app-commands::
   :zephyr-app: samples/basic/blinky
   :board: ck_ra6m5
   :goals: build flash

The console is on the USB-to-UART bridge (J20) at 115200 baud. Connect J20 in
addition to the debug USB port (J14).

Debugging
=========

.. zephyr-app-commands::
   :zephyr-app: samples/hello_world
   :board: ck_ra6m5
   :goals: debug

References
**********

- `CK-RA6M5 Website`_
- `RA6M5 MCU group Website`_

.. _CK-RA6M5 Website:
   https://www.renesas.com/us/en/products/microcontrollers-microprocessors/ra-cortex-m-mcus/ck-ra6m5-cloud-kit-based-ra6m5-mcu-group

.. _RA6M5 MCU group Website:
   https://www.renesas.com/us/en/products/microcontrollers-microprocessors/ra-cortex-m-mcus/ra6m5-200mhz-arm-cortex-m33-trustzone-highest-integration-ethernet-and-can-fd

.. _RA6M5 Group User's Manual Hardware:
   https://www.renesas.com/us/en/document/mah/ra6m5-group-users-manual-hardware

.. _CK-RA6M5 Schematic:
   https://www.renesas.com/us/en/document/sch/ck-ra6m5-v1-schematics
