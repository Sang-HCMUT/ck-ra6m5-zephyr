# Zephyr on Renesas CK-RA6M5

Zephyr RTOS board port for the Renesas **CK-RA6M5 v1** (RA6M5, Cortex-M33) and an out-of-tree sensor driver for the Renesas **OB1203** light/proximity/PPG sensor.

> Status: unit and emulated tests (layers 1 and 2) pass in CI, also with the driver staged into the
> upstream Zephyr tree; hardware (layer 3) results are pending.
> A row says **pass** only after the test has run, never because it builds.

## What's here

| Part | Path | Status |
| --- | --- | --- |
| Board port `ck_ra6m5` | `boards/renesas/ck_ra6m5/` | builds; hardware run pending |
| OB1203 DT binding | `dts/bindings/sensor/renesas,ob1203.yaml` | done |
| OB1203 driver (fetch/get, async `sensor_read` + decoder, thresholds, data-ready trigger, PM) | `drivers/sensor/ob1203/` | builds, 0 warnings |
| OB1203 I2C emulator (fault injection: NACK, wrong part) | `drivers/sensor/ob1203/ob1203_emul.c` | used by the emulated tests |
| Unit tests (conversion, datasheet example, Q31) | `tests/unit/ob1203_conv/` | **pass** 12/12 (`native_sim`, `qemu_cortex_m3`) |
| Emulated driver tests (18 cases incl. async read, 3 trigger modes) | `tests/drivers/sensor/ob1203/` | **pass** on `native_sim` and `qemu_cortex_m3`, all 3 trigger modes, 0 failed |
| Board tests (I2C bus scan, OB1203 on hardware) | `tests/boards/ck_ra6m5/` | hardware run pending |
| Sample (CSV over console) | `samples/ob1203/` | builds |
| Hardware test runner | `scripts/hw_test.ps1`, `docs/hw-test.md` | ready |
| Upstream PR | `docs/upstream.md` | after hardware run |

## Board support

| Peripheral | Pins | Tested on hardware |
| --- | --- | --- |
| Console (SCI5 → on-board USB-serial) | P501 TX, P502 RX | pending |
| User LEDs | P610, P609, P601, RGB P602/P603/P605 | pending |
| User button S2 | P804 (IRQ1) | pending |
| I2C0 (on-board sensors, 400 kHz) | P400 SCL, P401 SDA | pending |
| Internal data flash (`storage_partition`) | – | pending |

The main crystal is not fitted on the CK-RA6M5, so the 200 MHz system clock comes
from HOCO through the PLL. See `NOTES.md` §2.

## OB1203 driver

- Light: green channel converted to lux with the datasheet equation
  `lux = (6 / gain) * 2^(20 - res) * C * G`; `C` comes from DT `ls-lux-coefficient`
  (default derived from the datasheet Table 4 example).
- Proximity: raw 16-bit counts on `SENSOR_CHAN_PROX`.
- Raw clear, green and compensation channels via `SENSOR_CHAN_OB1203_*_RAW`.
- Triggers: light threshold, proximity threshold, proximity data-ready on the INT pin.
- Asynchronous API (`CONFIG_SENSOR_ASYNC_API`): `sensor_read()` with a decoder that returns
  Q31 values (lux, proximity counts, raw counts), with the shift chosen per sample.
- The datasheet does not publish a PART_ID value; the driver identifies the part by its
  documented reset values after a software reset.

```dts
&iic0 {
	ob1203@53 {
		compatible = "renesas,ob1203";
		reg = <0x53>;
		int-gpios = <&ioport4 3 (GPIO_ACTIVE_LOW | GPIO_PULL_UP)>;
	};
};
```

## Getting started

```sh
mkdir ck-workspace && cd ck-workspace
git clone https://github.com/Sang-HCMUT/ck-ra6m5-zephyr ck-ra6m5-zephyr
west init -l ck-ra6m5-zephyr
west update --narrow -o=--depth=1
west build -p -b ck_ra6m5 deps/zephyr/samples/hello_world -d build/hello
west flash -r jlink -d build/hello
```

`-p` rebuilds from scratch; use it after changing any devicetree, Kconfig or CMake file.
Clean builds, rebuilding everything and Windows notes: [`docs/setup.md`](docs/setup.md).

## Testing

Three layers, each catching a different class of bug:

| Layer | Runs on | Command |
| --- | --- | --- |
| Unit | `native_sim` | `west twister -T ck-ra6m5-zephyr/tests/unit -p native_sim` |
| Emulated | `native_sim`, `qemu_cortex_m3` | `west twister -T ck-ra6m5-zephyr/tests/drivers/sensor/ob1203 -p native_sim -p qemu_cortex_m3` |
| Hardware | CK-RA6M5 | `scripts/hw_test.ps1 -Port COMx` (see `docs/hw-test.md`) |

### Results

| Layer | Where | Result |
| --- | --- | --- |
| 1 Unit | host gcc (ztest shim) | 12/12 pass |
| 1 + 2 | GitHub Actions, `native_sim/native/64` + `qemu_cortex_m3` | **pass**: unit 12/12; emulated 17/18, 17/18, 15/18 per trigger mode, the rest skipped by design ([run](https://github.com/Sang-HCMUT/ck-ra6m5-zephyr/actions/runs/50234064678)) |
| 2 upstream | Driver staged into Zephyr, `native_sim` 32/64-bit + `build_all/sensor` | **pass**: 186/186 test cases, `build_all/sensor` 16/16 built, 0 warnings |
| 3 Hardware | CK-RA6M5, `scripts/hw_test.ps1` | pending |

## Logic analyzer traces

Expected I2C frames and probe points: [`docs/la/README.md`](docs/la/README.md). Traces are
added there after the hardware run.

## Engineering notes

See [`NOTES.md`](NOTES.md) for datasheet extracts, bring-up notes and debugged issues.
