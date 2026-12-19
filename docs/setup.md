# Setup môi trường

## Phiên bản đã pin

| Thành phần | Phiên bản | Ghi chú |
| --- | --- | --- |
| Zephyr | v4.5.0 | Pin trong `west.yml`. Trước khi mở PR upstream thì rebase lên `main`. |
| Zephyr SDK | 1.0.1 | Đúng với `deps/zephyr/SDK_VERSION`. Chỉ cần toolchain `arm-zephyr-eabi`. |
| Module | `cmsis`, `cmsis_6`, `hal_renesas`, `hal_tdk`, `segger` | Lọc bằng `name-allowlist` trong `west.yml` |
| west | ≥ 1.2 | Máy hiện tại có 1.4.0 |
| J-Link | V9.24a | |

## Layout

```
E:\CK_RA6M5\              ← west topdir (.west\config)
├── ck-ra6m5-zephyr\      ← manifest repo (git)
└── deps\
    ├── zephyr\           ← v4.5.0, không sửa trực tiếp
    └── modules\hal\{cmsis, cmsis_6, renesas, tdk}, modules\debug\segger
```

`E:\ecu-ws` là workspace riêng của project STM32 (cũng dùng v4.5.0). Hai workspace độc lập, không dùng chung `deps`.

## Windows (build, flash, debug)

```powershell
# Một lần: thêm J-Link vào PATH (User)
[Environment]::SetEnvironmentVariable('Path', $env:Path + ';C:\Program Files\SEGGER\JLink_V924a', 'User')

# Tạo workspace từ đầu (nếu clone lại repo ở máy khác)
west init -l ck-ra6m5-zephyr
west update --narrow -o=--depth=1
pip install -r deps/zephyr/scripts/requirements.txt

# Kiểm tra toolchain
west build -p -b ek_ra6m5 deps/zephyr/samples/hello_world -d build-smoke

# Sau khi có board ck_ra6m5
west build -p -b ck_ra6m5 deps/zephyr/samples/hello_world
west flash -r jlink
```

### Build, clean và build lại

Mọi lệnh chạy từ topdir của workspace (`E:\CK_RA6M5`).

| Lệnh | Tác dụng |
| --- | --- |
| `west build -b ck_ra6m5 <app> -d build/<tên>` | Build tăng dần: chỉ biên dịch lại file đã đổi |
| `west build -p -b ck_ra6m5 <app> -d build/<tên>` | `-p` (= `-p always`): xóa thư mục build rồi chạy lại CMake từ đầu |
| `west build -t pristine -d build/<tên>` | Clean, không build lại |
| `Remove-Item -Recurse -Force build` | Xóa mọi thư mục build, output twister, clone nháp |

Mặc định là `-p auto`: chỉ build lại từ đầu khi đổi board hoặc đổi ứng dụng. Mỗi ứng dụng nên có một thư mục `-d` riêng để khỏi ghi đè lên nhau.

**Phải dùng `-p`** khi sửa bất cứ thứ gì ngoài `.c`/`.h`:
- `.dts`, `.dtsi`, `.overlay`, binding `.yaml`;
- `Kconfig`, `*_defconfig`, `prj.conf`;
- `board.yml`, `board.cmake`, `CMakeLists.txt`, `zephyr/module.yml`;
- sau `west update` hoặc khi đổi phiên bản Zephyr.

Build tăng dần sau khi sửa những file trên có thể vẫn dùng cấu hình cũ, và lỗi khi đó rất khó hiểu. Một bản build từ đầu cho `ck_ra6m5` mất khoảng 30 đến 60 giây.

Build lại toàn bộ project:

```powershell
west build -p -b ck_ra6m5 deps/zephyr/samples/hello_world -d build/hw1
west build -p -b ck_ra6m5 ck-ra6m5-zephyr/samples/ob1203 -d build/sample
# Mọi image của lớp 3, build-only (giống CI)
west twister -p ck_ra6m5 --build-only -T ck-ra6m5-zephyr/tests -T ck-ra6m5-zephyr/samples -O build/twister-board
```

Twister luôn build từ đầu, vào thư mục `-O` (mặc định `twister-out`).

Nếu `-p` vẫn không hết lỗi:
1. `west update`: `deps/` có thể lệch với `west.yml`.
2. `west zephyr-export`: đăng ký lại Zephyr với CMake.
3. Mở `build/<tên>/zephyr/zephyr.dts` và `build/<tên>/zephyr/.config` để xem cấu hình thật sau khi gộp. `zephyr.dts` ghi file và dòng nguồn của từng property.

### Lỗi đã gặp trên Windows

- **Twister báo `Build failure`, log ghi `error reading ...c.obj: No such file or directory`**: đường dẫn file object vượt 260 ký tự (`MAX_PATH`). Gặp với các test có tên dài, ví dụ `sample.libraries.hash_map.*`. Cách sửa (cần quyền admin, một lần): `Set-ItemProperty HKLM:\SYSTEM\CurrentControlSet\Control\FileSystem LongPathsEnabled 1` rồi đăng xuất và đăng nhập lại. `west build` đơn lẻ không bị lỗi này.
- **`pip install -r requirements.txt` báo xung đột với `nrfutil 5.2.0`** (protobuf, pyyaml): `nrfutil` bản cũ cài chung Python global. Nên tách sang venv nếu vẫn dùng `nrfutil`.

SDK nằm ở `C:\Users\<user>\zephyr-sdk-1.0.1`, là đường dẫn Zephyr tự tìm. Nếu CMake báo không thấy SDK thì đặt biến `ZEPHYR_SDK_INSTALL_DIR`.

## WSL2 (lớp 1 và 2: `native_sim`, `qemu_cortex_m3`)

`native_sim` chỉ build được trên Linux. QEMU cũng không có trong bản SDK cho Windows.

```bash
# PowerShell (admin): wsl --install -d Ubuntu-24.04, rồi khởi động lại

# Trong Ubuntu
sudo apt update
sudo apt install --no-install-recommends git cmake ninja-build gperf ccache dfu-util \
  device-tree-compiler wget python3-dev python3-venv xz-utils file make gcc \
  gcc-multilib g++-multilib libsdl2-dev libmagic1

python3 -m venv ~/.venv/zephyr && source ~/.venv/zephyr/bin/activate
pip install west

# Dùng chung workspace trên ổ E: (chậm hơn) hoặc clone riêng vào ~/ck-ws (nhanh hơn, khuyên dùng)
mkdir -p ~/ck-ws && cd ~/ck-ws
git clone /mnt/e/CK_RA6M5/ck-ra6m5-zephyr ck-ra6m5-zephyr
west init -l ck-ra6m5-zephyr && west update --narrow -o=--depth=1
pip install -r deps/zephyr/scripts/requirements.txt

# SDK cho Linux (cần thêm host tools để có QEMU)
cd ~ && wget https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v1.0.1/zephyr-sdk-1.0.1_linux-x86_64_minimal.tar.xz
# giải nén, rồi chạy ./setup.sh và chọn cài toolchain arm-zephyr-eabi + host tools
```

Kiểm tên file SDK trên trang release `sdk-ng` v1.0.1 trước khi tải, vì tên gói có thể khác.

Chạy test:

```bash
west twister -p native_sim -T ck-ra6m5-zephyr/tests
west twister -p native_sim -p qemu_cortex_m3 -T ck-ra6m5-zephyr/tests/drivers/sensor/ob1203
```

## Board test (lớp 3)

```powershell
west twister --generate-hardware-map map.yml   # map.yml đã nằm trong .gitignore
# sửa map.yml: platform: ck_ra6m5, runner: jlink, serial: COMx của RL78 USB-serial (J20)
west twister --device-testing --hardware-map map.yml -p ck_ra6m5 -T <thư mục test>
```

## CI

`.github/workflows/ci.yml` dùng `zephyrproject-rtos/action-zephyr-setup@v1`:

Job `build-and-test`:
1. Smoke build `hello_world` cho `ek_ra6m5`: kiểm manifest và toolchain.
2. Build-only mọi image `ck_ra6m5` dùng trên board (twister).
3. Lớp 1 + 2: twister trên `native_sim/native/64` và `qemu_cortex_m3` cho `tests/unit` và `tests/drivers`.

Job `upstream-dry-run`: kéo thêm `hal_st` và `hal_wurthelektronik`, chép driver vào `deps/zephyr` bằng `scripts/stage_upstream.py`, rồi chạy test driver và `build_all/sensor` trên `native_sim`.

Log CI xem bằng `gh run view <id> --log-failed`. Artifact `twister-reports` và `twister-upstream` chứa `twister.json`.
