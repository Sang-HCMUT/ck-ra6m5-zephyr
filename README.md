# Zephyr on Renesas CK-RA6M5

Zephyr RTOS board port for the Renesas **CK-RA6M5 v1** (RA6M5, Cortex-M33) and an out-of-tree sensor driver for the Renesas **OB1203** light/proximity/PPG sensor.

> Status: work in progress. Sections marked _TBD_ are filled in only after the matching test passes.

## What's here

| Part | Path | Status |
| --- | --- | --- |
| Board port `ck_ra6m5` | `boards/renesas/ck_ra6m5/` | _TBD_ |
| OB1203 DT binding | `dts/bindings/sensor/renesas,ob1203.yaml` | _TBD_ |
| OB1203 driver + I2C emulator | `drivers/sensor/ob1203/` | _TBD_ |
| Unit tests | `tests/unit/` | _TBD_ |
| Emulated driver tests | `tests/drivers/sensor/ob1203/` | _TBD_ |
| Sample | `samples/ob1203/` | _TBD_ |
| Upstream PR | – | _TBD_ |

## Board support

| Peripheral | Pins | Tested on hardware |
| --- | --- | --- |
| Console (SCI5 → on-board USB-serial) | P501 TX, P502 RX | _TBD_ |
| User LEDs | see `docs/hardware.md` | _TBD_ |
| User button S2 | P804 | _TBD_ |
| I2C0 (on-board sensors) | P400 SCL, P401 SDA | _TBD_ |
| Internal code flash | – | _TBD_ |

## Getting started

```sh
mkdir ck-workspace && cd ck-workspace
git clone <this repo> ck-ra6m5-zephyr
west init -l ck-ra6m5-zephyr
west update --narrow -o=--depth=1
west build -b ck_ra6m5 deps/zephyr/samples/hello_world
west flash -r jlink
```

## Testing

Three layers, each catching a different class of bug:

| Layer | Runs on | Command |
| --- | --- | --- |
| Unit | `native_sim` | `west twister -T ck-ra6m5-zephyr/tests/unit -p native_sim` |
| Emulated | `native_sim`, `qemu_cortex_m3` | `west twister -T ck-ra6m5-zephyr/tests/drivers/sensor/ob1203 -p native_sim -p qemu_cortex_m3` |
| Hardware | CK-RA6M5 | `west twister --device-testing --hardware-map map.yml -p ck_ra6m5 -T <test dir>` |

### Results

_TBD: twister summary per layer._

## Logic analyzer traces

_TBD: images in `docs/la/`, with the matching driver output._

## Engineering notes

See [`NOTES.md`](NOTES.md) for datasheet extracts, bring-up notes and debugged issues.
