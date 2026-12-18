# Upstream PR: board `ck_ra6m5`

Plan: open the board port PR first; the OB1203 driver follows only after it passes on hardware.

## Before opening the PR

- [ ] Layer 3 green for console, GPIO, I2C and flash (`docs/hw-test.md`).
- [ ] Search again for `ck_ra6m5` / `CK-RA6M5` in Zephyr PRs and issues (someone may have started one).
- [ ] Board photo `ck_ra6m5.webp` (≤ 100 KB) in `doc/`; `.. zephyr:board::` uses it.
- [ ] Rebase on current `main`; build `hello_world`, `blinky` and `button` again.
- [ ] Re-sign the commits with your own identity: `git rebase --signoff` (Claude never adds `Signed-off-by`).

## Files that move to the PR

Copy from this repo into `zephyr/boards/renesas/ck_ra6m5/`:

```
board.cmake  board.yml  ck_ra6m5.dts  ck_ra6m5-pinctrl.dtsi
ck_ra6m5.yaml  ck_ra6m5_defconfig  Kconfig.ck_ra6m5  doc/index.rst  doc/ck_ra6m5.webp
```

Not in the board PR: the OB1203 binding, driver, tests and the `ob1203` node (driver PR later).
Upstream wants `supported:` to list only what was tested; trim it if a layer-3 group failed.

## Checks to run in the upstream tree

```sh
west build -p -b ck_ra6m5 samples/hello_world
west twister -p ck_ra6m5 --build-only -T samples/basic -T samples/hello_world -T tests/drivers/flash/common
./scripts/ci/check_compliance.py -c origin/main..
```

`check_compliance.py` covers checkpatch, Kconfig, devicetree bindings, YAML lint, board doc
build and the maintainer file. Fix every failure before pushing.

## Commit and PR text

```
boards: renesas: ck_ra6m5: add initial board support

Add support for the Renesas CK-RA6M5 Cloud Kit (RA6M5, Cortex-M33).

The main crystal is not fitted on this board, so the PLL runs from
HOCO (16 MHz / 2 * 20 = 200 MHz). Supported: SCI5 console through the
on-board USB-serial bridge, user LEDs, button S2, I2C0 with the on-board
HS3001 and ICP-10101 sensors, and the internal flash.

Tested on hardware with twister: samples/hello_world,
tests/drivers/gpio/gpio_basic_api (PMOD2 loopback),
tests/drivers/flash/common and an I2C0 scan of the six on-board sensors.

Signed-off-by: <your name> <your email>
```

The PR description lists the twister summary from `docs/journal/day7.md`.

---

# Upstream PR: driver OB1203

Open it after the driver passes on hardware (`docs/hw-test.md`, groups `driver`, `ob1203`).
It does not depend on the board PR.

## Stage the driver into a Zephyr tree

```sh
git -C <zephyr> switch -c sensor-ob1203 origin/main
python3 ck-ra6m5-zephyr/scripts/stage_upstream.py <zephyr>
```

| From this repo | To upstream |
| --- | --- |
| `drivers/sensor/ob1203/` | `drivers/sensor/renesas/ob1203/` (+ lines in `drivers/sensor/renesas/{Kconfig,CMakeLists.txt}`) |
| `dts/bindings/sensor/renesas,ob1203.yaml` | same path |
| `include/zephyr/drivers/sensor/ob1203.h` | same path |
| `tests/drivers/sensor/ob1203/` | same path, `ck_ra6m5` removed from `platform_allow` |
| `tests/unit/ob1203_conv/src/main.c` | `tests/drivers/sensor/ob1203/src/conv.c` (extra suite in the same test; the test globs `src/*.c`) |
| – | node `ob1203@df` in `tests/drivers/build_all/sensor/i2c.dtsi`, `CONFIG_OB1203_TRIGGER_*` in `sensors_trigger_*.conf` |

The sample and the board tests stay here: upstream does not take per-driver samples
without a reason, and the board tests need the board.

## Dry run (2026-12-18, Zephyr v4.5.0, `build/up`)

| Check | Result |
| --- | --- |
| Driver test built in the upstream tree (`qemu_cortex_m3`, without this module) | pass |
| `check_compliance.py`: Checkpatch, DevicetreeBindings, KconfigFormat, KeepSorted, CMakeStyle, YAMLLint, LicenseAndCopyright, TestMetadataFilename, Nits and the others | pass |
| ClangFormat | notices fixed; one left on purpose: clang-format wants `}` of the config initializer joined to the `IF_ENABLED()` line |
| Gitlint | fails until the commit has your `Signed-off-by:` |
| Kconfig, ModulesMaintainers | fail only in this workspace: symbols from modules not fetched by `west.yml` (LVGL, Percepio, CMSIS-DSP), and the clone sits inside this west workspace. Re-run in a full `west init` workspace before pushing |
| Driver tests and `build_all/sensor` on `native_sim` 32/64-bit (CI job `upstream-dry-run`, run 50234064678) | pass: 186/186 test cases, 16/16 build_all configurations, 0 warnings |

## Before pushing

- [ ] Layer 3 green for the driver (`driver` and `ob1203` groups), with the LA trace.
- [ ] Rebase on current `main`, re-run `stage_upstream.py`, build again.
- [ ] `./scripts/ci/check_compliance.py -c origin/main..` in a full workspace: all green.
- [ ] `west twister -p native_sim -T tests/drivers/sensor/ob1203 -T tests/drivers/build_all/sensor`.
- [ ] Commit `drivers: sensor: renesas: add OB1203 light and proximity driver`, signed off by you.
- [ ] PR text: what is supported (LS lux from green, raw channels, PS, thresholds, data-ready),
  what is not (PPG, SpO2, heart rate), the PART_ID decision, tested on CK-RA6M5.

## Review comments to expect

- **Async read/decoder API**: done (`ob1203_async.c`, `ob1203_decoder.c`, tested in
  `tests/drivers/sensor/ob1203/src/async.c`). Streaming (FIFO/trigger through RTIO) is not
  implemented; the part has no FIFO.
- **Emulator backend for the generic sensor test** (`emul_sensor_driver_api`): optional,
  sometimes requested.
- **Private raw channels** in the public header: reviewers may ask whether they are needed.
