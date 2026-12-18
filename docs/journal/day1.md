# Ngày 1 (2026-12-17): toolchain + khung board

**Mục tiêu:** dựng workspace và board out-of-tree `ck_ra6m5`. Trên board thật: `hello_world` in ra UART, `blinky` nháy LED, `button` đọc được nút.

**Trạng thái:** phần trên máy đã xong, build pass. **Test trên board: chưa chạy.**

---

## 1. Việc đã làm

### Kiểm tra upstream trước khi bắt đầu
- Zephyr `main` @ `1806ef8` không có `ck_ra6m5`, cũng không có OB1203 (đã grep `drivers/sensor`, `dts/bindings/sensor`, `tests`, `samples`, `boards/renesas`).
- Tìm PR và issue (cả mở lẫn đã đóng) trên `zephyr` và `hal_renesas`: 0 kết quả.
- Driver sensor Renesas hiện có: `hs300x`, `hs400x`, `isl29035`.

### Môi trường
| Mục | Kết quả |
| --- | --- |
| Workspace | `E:\CK_RA6M5` (west T2), manifest repo `ck-ra6m5-zephyr`, module trong `deps/` |
| Zephyr | v4.5.0, trùng bản ở `E:\ecu-ws` nhưng tách workspace riêng (bên kia là shallow clone, chỉ có HAL STM32) |
| Module | `cmsis`, `cmsis_6`, `hal_renesas`, `segger` |
| SDK | 1.0.1, khớp `SDK_VERSION` |
| Smoke build | `hello_world` cho `ek_ra6m5` pass (24.7 KB flash) |
| Module out-of-tree | Zephyr nhận module `ck_ra6m5`, `BOARD_ROOT` và `DTS_ROOT` trỏ vào repo |

### Board `ck_ra6m5`
Copy từ `ek_ra6m5`, sửa theo schematic:

| Khối | Cấu hình | Nguồn |
| --- | --- | --- |
| Clock | PLL ← HOCO 20 MHz, /2 ×20 = 200 MHz | Schematic tr.3: X1 24 MHz ghi DNF |
| Console | SCI5, TX P501, RX P502, 115200 | Schematic tr.15 |
| LED | LED1/3/4 = P610/P609/P601 active high; LED2 RGB = P602/P603/P605 active low | Schematic tr.5 + FSP `board_leds.c` |
| Nút | S2 = P804, active low, `port_irq1`, NVIC slot 40 | Schematic tr.5 + `r7fa6m5xh.dtsi` |
| I2C0 | SCL P400, SDA P401, 400 kHz, NVIC slot 86–89 | Schematic tr.12 |
| Flash | `storage_partition` 8 KB trong data flash | Theo `ek_ra6m5` |
| Alias | `led0..2`, `sw0`, `i2c-0`, `watchdog0` | |

### Kết quả build
| Sample | Kết quả |
| --- | --- |
| `hello_world` | Pass |
| `basic/blinky` | Pass |
| `basic/button` | Pass |
| Twister `--build-only` `samples/basic` + `hello_world` | 5 pass, 4 `hash_map` lỗi do Windows `MAX_PATH` (build lẻ thì pass) |

Build output: `E:\CK_RA6M5\build\{hello_world,blinky,button}`.

### Commit
| SHA | Nội dung |
| --- | --- |
| `adf4fc2` | Initial workspace: west manifest, module skeleton, docs |
| `50c31cf` | Enforce LF line endings |
| `510eb36` | `.github: ci: match tests.yaml test metadata` |
| `574c1fa` | `doc: hardware: confirm LEDs, button and clock from schematic` |
| `c9222c1` | `boards: renesas: ck_ra6m5: add initial board support` |
| `6d7ab0f` | `doc: notes: record clock, LED and IRQ findings for day 1` |

---

## 2. Phát hiện và quyết định

1. **Thạch anh chính không lắp.** X1, C18, C19 đều ghi DNF ở schematic trang 3. Nếu copy nguyên cấu hình PLL ← `&xtal` của `ek_ra6m5`, FSP sẽ kẹt mãi ở `while (OSCSF.MOSCSF != 1)` (`bsp_clocks.c:2472`) trước khi tới `main()`, và UART im lặng hoàn toàn. Quyết định: lấy nguồn PLL từ HOCO.
2. **Bản text của schematic ghép nhầm LED.** Bản `.md` trích từ PDF ghép LED1/3/4 với P602/P603/P605. Thực tế theo bản vẽ PDF và FSP là P610/P609/P601. Bài học: chân lấy từ bản text phải đối chiếu lại với bản vẽ.
3. **Slot NVIC do board tự chọn.** Dtsi của SoC đã chiếm slot 0–35, 38–39, 49–51, 54–60, 74–85. Board dùng 40 (S2) và 86–89 (IIC0). OB1203 ở P403 sẽ dùng `port_irq14`, slot dự kiến là 41.
4. **Quy tắc commit của Zephyr** (`deps/zephyr/AGENTS.md`): agent không tự thêm `Signed-off-by`, không thêm `Co-authored-by`, chỉ thêm `Assisted-by`. Test metadata đặt tên là `tests.yaml`. Hai commit đầu (`adf4fc2`, `50c31cf`) vẫn mang sign-off do agent tự gắn, cần ký lại trước khi push.

---

## 3. Lỗi môi trường đã gặp

| Lỗi | Nguyên nhân | Xử lý |
| --- | --- | --- |
| `west update` lỗi `cmsis`, `cmsis_6`: `curl 52 Empty reply` | Mạng chập chờn | Chạy lại `west update` |
| Twister: `No module named 'natsort'` | Chưa cài requirements Python của Zephyr | `pip install -r deps/zephyr/scripts/requirements.txt` |
| pip báo xung đột với `nrfutil 5.2.0` | Python global dùng chung với tool cũ | Chưa xử lý. Nên tách sang venv |
| Twister `hash_map`: `error reading ...c.obj: No such file` | Đường dẫn object > 260 ký tự | Bật `LongPathsEnabled` (cần admin), xem `docs/setup.md` |

---

## 4. Kiểm tra trước khi flash (2026-12-18)

| Điểm kiểm | Bằng chứng | Kết quả |
| --- | --- | --- |
| Nguồn clock PLL | Example `sci_uart` chính thức cho CK-RA6M5 dùng PLL ← HOCO; `fpb_ra6e1` upstream dùng đúng HOCO /2 ×20 | OK |
| SCI5 P501/P502 | `p501.sci5.txd`, `p502.sci5.rxd` trong `configuration.xml` của Renesas | OK |
| IIC0 P400/P401 | `p400.iic0.scl`, `p401.iic0.sda` trong example `iic_master` | OK |
| LED, S2, OB1203_INT | Tên symbolic trong `configuration.xml` khớp DTS | OK |
| Option-setting memory | 72/72 byte trùng với bản build của `ek_ra6m5` | OK |
| Board v2 | Cùng chân LED (FSP `ra6m5_ck_v2`) | OK cho `blinky` |

Phần không kiểm tĩnh được: kết nối J-Link OB và driver USB trên PC, cổng COM của RL78, trạng thái TrustZone còn lại từ project cũ trên chip.

## 5. Test trên board (điền sau khi flash)

```powershell
cd E:\CK_RA6M5
$jl = "C:\Program Files\SEGGER\JLink_V924a\JLink.exe"
west flash -d build/blinky -r jlink --commander $jl
west flash -d build/hello_world -r jlink --commander $jl
west flash -d build/button -r jlink --commander $jl
```

| Test | Kỳ vọng | Kết quả | Ghi chú |
| --- | --- | --- | --- |
| Board là v1? (silkscreen) | v1 | | |
| X1 24 MHz có lắp? (nhìn cạnh MCU) | Không | | |
| `blinky` | LED1 đỏ nháy, chu kỳ 1 s | | |
| `hello_world` | `Hello World! ck_ra6m5/r7fa6m5bh3cfc` trên COM của J20 | | COM: |
| `button` | Bấm S2 thì in ra UART | | |

Nếu fail: xem bảng phân biệt triệu chứng (im lặng / ký tự rác / LED không nháy) trong `NOTES.md` và `plan.md`, rồi ghi vào `NOTES.md` §3 Bug log.

---

## 6. Còn tồn

- [ ] Flash và test 3 sample trên board (mục 4)
- [ ] Tải RA6M5 Hardware Manual → kiểm giới hạn tần số vào/ra của PLL khi chạy bằng HOCO
- [ ] Tải OB1203 datasheet (trước ngày 3)
- [ ] Thêm J-Link vào PATH; cài WSL Ubuntu (cho lớp test 1–2)
- [ ] Xóa thư mục tạm `E:\hm`
- [ ] Ký lại commit bằng email cá nhân trước khi push

## 7. Ngày 2: dự kiến

- Hardware map cho twister (`map.yml`), chạy `tests/drivers/uart`, `gpio` (overlay loopback trên PMOD2), `i2c`, `flash/common` trên board.
- `i2c scan` trên I2C0: kỳ vọng thấy 0x44, 0x53, 0x32, 0x33, 0x63, 0x68.
- Cập nhật `supported:` trong `ck_ra6m5.yaml` theo những gì đã pass.
