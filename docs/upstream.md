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
