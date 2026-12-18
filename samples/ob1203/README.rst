.. zephyr:code-sample:: ob1203
   :name: OB1203 light and proximity sensor

   Read ambient light and proximity from a Renesas OB1203.

Overview
********

Prints one CSV line per proximity sample: uptime in ms, light in lux, green
channel raw counts and proximity counts. With ``CONFIG_OB1203_TRIGGER_*`` the
loop is paced by the proximity data-ready interrupt.

Building and Running
********************

.. code-block:: console

   west build -b ck_ra6m5 ck-ra6m5-zephyr/samples/ob1203
   west flash

Sample Output
*************

.. code-block:: console

   t_ms,lux,green,prox
   1123,312.457,6420,118
   1224,311.902,6409,121
