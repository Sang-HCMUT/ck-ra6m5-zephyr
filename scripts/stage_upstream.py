#!/usr/bin/env python3
# Copyright The Zephyr Project Contributors
# SPDX-License-Identifier: Apache-2.0
"""Copy the OB1203 driver into a Zephyr tree in the upstream layout.

Usage: stage_upstream.py <zephyr tree>

Run it on a clean branch of a Zephyr clone, then review and commit the
result. The script is idempotent: running it twice gives the same tree.

Layout changes compared to this repository:
  drivers/sensor/ob1203/           -> drivers/sensor/renesas/ob1203/
  tests/unit/ob1203_conv/src/main.c -> tests/drivers/sensor/ob1203/src/conv.c
  (sample and board tests stay out of the driver PR)
It also registers the driver in drivers/sensor/renesas/{Kconfig,CMakeLists.txt}
and in tests/drivers/build_all/sensor.
"""

import re
import shutil
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent

BUILD_ALL_NODE = """
test_i2c_ob1203: ob1203@df {
	compatible = "renesas,ob1203";
	reg = <0xdf>;
	int-gpios = <&test_gpio 0 GPIO_ACTIVE_LOW>;
};
"""


def copy(src: Path, dst: Path) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src, dst)


def copy_tree(src: Path, dst: Path) -> None:
    if dst.exists():
        shutil.rmtree(dst)
    shutil.copytree(src, dst)


def insert_sorted(path: Path, line: str) -> None:
    """Add line to the first zephyr-keep-sorted block, keeping it sorted."""
    text = path.read_text(encoding="utf-8")
    if line in text.splitlines():
        return
    start = text.index("# zephyr-keep-sorted-start\n") + len("# zephyr-keep-sorted-start\n")
    end = text.index("# zephyr-keep-sorted-stop", start)
    block = [entry for entry in text[start:end].splitlines() if entry]
    block = sorted(block + [line])
    path.write_text(text[:start] + "\n".join(block) + "\n" + text[end:], encoding="utf-8",
                    newline="\n")


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 1

    zephyr = Path(sys.argv[1]).resolve()
    if not (zephyr / "drivers/sensor/renesas/Kconfig").is_file():
        print(f"{zephyr} is not a Zephyr tree")
        return 1

    drv = zephyr / "drivers/sensor/renesas/ob1203"
    copy_tree(REPO / "drivers/sensor/ob1203", drv)
    copy(REPO / "include/zephyr/drivers/sensor/ob1203.h",
         zephyr / "include/zephyr/drivers/sensor/ob1203.h")
    copy(REPO / "dts/bindings/sensor/renesas,ob1203.yaml",
         zephyr / "dts/bindings/sensor/renesas,ob1203.yaml")

    insert_sorted(zephyr / "drivers/sensor/renesas/Kconfig",
                  'source "drivers/sensor/renesas/ob1203/Kconfig"')
    insert_sorted(zephyr / "drivers/sensor/renesas/CMakeLists.txt",
                  "add_subdirectory_ifdef(CONFIG_OB1203 ob1203)")

    test = zephyr / "tests/drivers/sensor/ob1203"
    copy_tree(REPO / "tests/drivers/sensor/ob1203", test)
    copy(REPO / "tests/unit/ob1203_conv/src/main.c", test / "src/conv.c")
    cmake = test / "CMakeLists.txt"
    cmake.write_text(cmake.read_text(encoding="utf-8").replace(
        "target_sources(app PRIVATE src/main.c)",
        "target_sources(app PRIVATE src/main.c src/conv.c)"), encoding="utf-8", newline="\n")
    # The board is not upstream when the driver PR is opened
    yaml = test / "tests.yaml"
    yaml.write_text(re.sub(r"\n *- ck_ra6m5", "", yaml.read_text(encoding="utf-8")),
                    encoding="utf-8", newline="\n")

    build_all = zephyr / "tests/drivers/build_all/sensor"
    i2c = build_all / "i2c.dtsi"
    text = i2c.read_text(encoding="utf-8")
    if "renesas,ob1203" not in text:
        i2c.write_text(text.rstrip("\n") + "\n" + BUILD_ALL_NODE, encoding="utf-8", newline="\n")
    for conf, mode in (("sensors_trigger_global.conf", "GLOBAL_THREAD"),
                       ("sensors_trigger_own.conf", "OWN_THREAD"),
                       ("sensors_trigger_none.conf", "NONE")):
        insert_sorted(build_all / conf, f"CONFIG_OB1203_TRIGGER_{mode}=y")

    print(f"Staged OB1203 into {zephyr}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
