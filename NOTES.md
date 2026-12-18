# NOTES: nhật ký kỹ thuật

Ghi mỗi lần tra manual, đo đạc hoặc fix bug. File này là nguồn để viết README và để chuẩn bị câu chuyện khi phỏng vấn.

Quy ước: mục mới nhất ở trên cùng mỗi phần. Ảnh trace logic analyzer lưu ở `docs/la/`.

---

## 1. Datasheet OB1203: trích cho driver

Nguồn: OB1203 datasheet, Renesas, tháng 7/2022, 72 trang (`reference/OB1203-Datasheet-20220722.pdf` trong workspace, không commit). Đối chiếu thêm FSP `rm_ob1203` (fsp v5.0.0).

| Phần trong datasheet | Giá trị | Mục / trang | Vào đâu trong code |
| --- | --- | --- | --- |
| Địa chỉ I2C 7-bit | 0x53 | schematic tr.12 | `reg` trong DT |
| Tốc độ I2C tối đa | 100 / 400 kHz | Table 4 | `clock-frequency` của bus (board: 400 kHz) |
| Clock stretching | Không nêu | | Không cần xử lý |
| Thanh ghi PART_ID và giá trị mong đợi | 0x3D, **giá trị không công bố** (mặc định ghi 00h). FSP cũng không kiểm | Table 12, tr.28–29 | `ob1203_check_id()`: nhận dạng bằng giá trị reset LS_RES_PERIOD 0x22, LS_GAIN 0x01, PPG_PS_GAIN 0x09; PART_ID chỉ log ra |
| Thanh ghi config (ALS, PS, PPG) | MAIN_CTRL_0/1 0x15/0x16, PS_LED_CURR 0x17–0x18, PS_CAN_PULSES 0x19, PS_PWIDTH_PERIOD 0x1A, LS_RES_PERIOD 0x22, LS_GAIN 0x24 | Table 12 | `ob1203.h`, `ob1203_configure()` |
| Thanh ghi data (ALS, PS, raw) | PS_DATA 0x02–0x03, LS_CLEAR 0x04–0x06, LS_GREEN 0x07–0x09, LS_BLUE, LS_RED, COMP 0x10–0x12 | Table 12 | `sample_fetch`: đọc burst 17 byte 0x02–0x12 |
| Thanh ghi status / cờ data-ready | STATUS_0 0x00 (POR bit7, LS_INT bit1, LS_DATA bit0), STATUS_1 0x01 (PS_INT bit1, PS_DATA bit0). Đọc là xóa | 8.2.1–8.2.2 | trigger |
| Power-up: thời gian chờ | tStart 10 ms | Table 4 | `OB1203_STARTUP_TIME_MS` |
| Soft reset: lệnh và thời gian chờ | Ghi MAIN_CTRL_0 bit7. **Chip reset ngay và không ACK byte dữ liệu**; chờ khoảng 10 ms | 8.2.9 | `ob1203_init()` bỏ qua lỗi của lệnh ghi này; emulator mô phỏng bằng -EIO |
| Thời gian chuyển đổi ALS / PS | Chu kỳ LS 25 ms–2 s, PS 3.125 ms–400 ms; thức dậy từ standby 1.5 ms | Table 4, 8.2.17, 8.2.22 | binding `ls-measurement-period-ms`, `ps-measurement-period-us`; PM resume |
| Byte order, số bit của data | Little-endian. LS 20 bit (byte 2 chỉ dùng bit 3:0), PS 16 bit | 8.2.3–8.2.8 | `ob1203_ls_raw_get()`, `ob1203_ps_raw_get()` |
| Công thức ra lux / proximity | Lux = (6/gain) · 2^(20−res) · (C1·R + C2·G + C3·B); hệ số tùy ứng dụng. Proximity: raw count, không có đơn vị | Eq. 1–3, tr.19 | `ob1203_ls_raw_to_micro_lux()` chỉ dùng kênh green, hệ số qua DT `ls-lux-coefficient` |
| Chân INT: mức tích cực, cách xóa cờ | Open-drain, active low; xóa bằng đọc STATUS. PS data-ready: ngưỡng trên < ngưỡng dưới với PS_PERSIST = 0. LS chỉ có ngắt ngưỡng hoặc variance | tr.7, 7.6, 7.6.2 tr.24 | `int-gpios` có `GPIO_PULL_UP`; `ob1203_ps_trigger_config()` |
| Tùy chọn cấu hình: gain, độ phân giải, tốc độ, LED current | LS gain 1/3/6; res 20/19/18/17/16/13 bit; LED current 10 bit; số xung 1–32; độ rộng xung 26/42/71 µs. PS_CAN_PULSES bit 2:0 phải là 010b | 8.2.11–8.2.18 | binding (chỉ số enum = mã thanh ghi), `OB1203_PS_CAN_PULSES_FIXED` |

### Ví dụ số liệu trong datasheet (dùng cho unit test)

| Input raw | Kết quả mong đợi | Nguồn |
| --- | --- | --- |
| G = 4280 count, gain 1, 18 bit | 5000 lux (đèn LED 3050 K) → hệ số green 48676 µlux/count chuẩn hóa | Table 4 |
| G = 12840 count, gain 3, 18 bit | 5000 lux | Table 4 (nhân theo gain) |
| G = 25680 count, gain 6, 18 bit | 5000 lux | Table 4 |
| byte {0xFF, 0xFF, 0xFF} | 0xFFFFF (bỏ 4 bit cao) | 8.2.4 |

---

## 2. Tra manual RA6M5 / FSP

### 2026-12-17: Board có thạch anh chính 24 MHz không?
- Tài liệu: schematic trang 3.
- Trả lời: X1 (24 MHz), C18, C19 đều ghi DNF, nên coi như không lắp. `ek_ra6m5` dùng `&xtal` cho PLL, không copy được.
- Áp dụng vào: `ck_ra6m5.dts`, `&pll { clocks = <&hoco>; div = <2>; mul = <20 0>; }` → 200 MHz. `bsp_clock_cfg.h` của hal_renesas lấy nguồn PLL từ `clocks` trong DT, nên đổi được mà không sửa HAL.
- Cần kiểm: giới hạn tần số vào/ra của PLL trong RA6M5 HW Manual, chương Clock Generation Circuit. USB FS (UCLK 48 MHz) cần nguồn clock chính xác, nên xem lại khi bật USB.

### 2026-12-17: Mức tích cực của LED và nút
- Tài liệu: schematic trang 5, FSP `ra/board/ra6m5_ck/board_leds.c`.
- Trả lời: LED1/3/4 (P610/P609/P601) là active high. LED2 RGB (P602/P603/P605) dùng anode chung nên active low. S2 (P804) có pull-up 10K (R24) nên active low.
- Ghi chú: bản text trích từ schematic đã ghép nhầm LED1/3/4 với LED2. Phải xem bản vẽ PDF.

### 2026-12-17: Ngắt của S2 và OB1203
- Tài liệu: `deps/zephyr/dts/arm/renesas/ra/ra6/r7fa6m5xh.dtsi`, phần `&ioport8` và `&ioport4`.
- Trả lời: P804 thuộc `port_irq1`, P403 thuộc `port_irq14`, khớp với nhãn IRQ01/IRQ14 trên schematic. Slot NVIC do board tự chọn. Slot đã bị dtsi chiếm: 0–35, 38–39, 49–51, 54–60, 74–85. Board dùng 40 cho `port_irq1` và 86–89 cho IIC0.

### 2026-12-18: Đối chiếu board port với user manual v1 và HW Manual RA6M5
- Tài liệu: CK-RA6M5 v1 User's Manual R20UT5007EG0310 Rev.3.10; RA6M5 HW Manual R01UH0891EJ0110 Rev.1.10; CK-RA6M5 **v2** Quick Start Guide R20QS0059EG0100 (khác revision, chỉ dùng để so sánh).
- **X1 24 MHz:** UM §1 ghi "24.000 MHz ... crystals", nhưng UM §7 Table 24 xếp X1 vào linh kiện *tùy chọn, lắp khi cần*, khớp với ghi chú DNF trên schematic. Giữ PLL lấy nguồn từ HOCO.
- **Clock (HWM Table 8.1, 8.2):** HOCO 20 MHz / 2 = 10 MHz (đầu vào PLL cho phép 8–24 MHz) × 20 (cho phép 10–30) = 200 MHz (đầu ra cho phép 120–200 MHz). ICLK 200 (tối đa 200), PCLKA 100 (100), PCLKB 50 (50), PCLKC 50 (50), PCLKD 100 (100), BCLK 100 (100), FCLK 50 (4–50 khi ghi/xóa flash). Tất cả đều trong giới hạn.
- **HOCO 20 MHz đến từ OFS1 (HWM §6.2.4, §6.3.3):** trong `zephyr.hex`, OFS1_SEL `0x0100A280` = `0xFFFFF8F8`, nên bit HOCO lấy từ OFS1_SEC `0x0100A200` = `0xFFFFFDFF` → HOCOFRQ0 = `10b` = 20 MHz, khớp `clock-frequency` của `hoco` trong DT. HOCOEN = 1 (HOCO tắt sau reset), sau đó code khởi động clock của FSP bật lại.
- **Chân (HWM bảng pin list tr.84–87):** P400 SCL0_A, P401 SDA0_A, P403 IRQ14-DS, P414 IRQ9, P804 IRQ1, P501 TXD5, P502 RXD5: khớp DTS. P708 là IRQ11, nhưng chỉ dùng làm đầu ra nên không bật `port_irq11`.
- **UM khớp với code:** LED1 đỏ P610, LED3 xanh lá P609, LED4 xanh dương P601, LED2 RGB P602/P603/P605; S2 P804 (IRQ01); OB1203 INT P403 (IRQ14); ZMOD4510 INT P404 RES_N P306; ZMOD4410 INT P402 RES_N P307; ICM-20948 AD0 kéo xuống GND (0x68), INT1 P008; data flash 8 KB (`storage_partition` 8K); Pmod2 chân 9 P414 (SSLB1), chân 10 P708 (SSLB3).
- **Khác biệt và chưa rõ:** UM v1 không nhắc tới USB-serial J20 (console SCI5), chỉ có schematic. J15: Table 2 ghi Open, Table 4 và 6 ghi Closed. Cả hai điểm chỉ kiểm được khi có board trong tay. Đã đưa vào checklist của `docs/journal/day7.md`.
- **v2 khác v1:** QSG v2 dùng J10 làm cổng debug USB, LED1 xanh dương, LED3 đỏ, LED6 là RGB, LED4 là đèn nguồn. Board port này chỉ đúng cho **v1**. Người dùng đã xác nhận board là **v1** (2026-12-18).

### 2026-12-18: Kiểm tra trước lần flash đầu tiên
- Tài liệu: `renesas/ra-fsp-examples` → `example_projects/ck_ra6m5/{sci_uart,iic_master}/.../configuration.xml` (cấu hình chính thức của Renesas cho CK-RA6M5); `deps/zephyr/boards/renesas/fpb_ra6e1`.
- Trả lời:
  - Clock: ví dụ của Renesas cũng lấy PLL từ HOCO (16 MHz /2 ×25 = 200 MHz) → xác nhận board không dùng X1. Cấu hình của mình (HOCO 20 MHz /2 ×20) giống hệt `fpb_ra6e1` upstream (RA6 Cortex-M33 200 MHz).
  - Chân: `p501.sci5.txd`, `p502.sci5.rxd` (`USB_SERIAL_TXD/RXD`), `p400.iic0.scl`, `p401.iic0.sda`, P610 = `LED1`, P609 = `LED3`, P601 = `LED4`, P602/P603/P605 = `LED2_RED/GREEN/BLUE`, P804 = `SWITCH_S2`, P403 = `OB1203_INT`. Khớp 100% với DTS.
  - Option-setting memory (`0x0100A100`–`0x0100A2D0`): 72/72 byte giống bản build của `ek_ra6m5`, gần hết là `0xFF`. Không bật IWDT/WDT lúc boot, không khóa ID code.
  - Bản v2 (FSP `ra6m5_ck_v2`) dùng cùng chân LED, chỉ đổi nhãn.
- Áp dụng vào: không cần sửa DTS.

Mẫu:

```
### YYYY-MM-DD: <câu hỏi>
- Tài liệu: RA6M5 HW Manual §x.y / FSP r_iic_master.c / schematic tr.N
- Trả lời:
- Áp dụng vào: <file>:<dòng>
```

---

## 3. Bug log

Mẫu:

```
### YYYY-MM-DD: <tên ngắn của bug>
- Triệu chứng:
- Tầng nghi ngờ: cấu hình / boot-clock / pin / driver Zephyr / FSP / cảm biến / quy đổi
- Khoanh vùng: <đã thử gì, loại trừ gì>
- Bằng chứng đo được: <log, giá trị thanh ghi, ảnh docs/la/...>
- Nguyên nhân:
- Mục manual liên quan:
- Cách sửa: <commit>
- Test thêm để không lặp lại:
- Có phải bug upstream không? → PR riêng?
```

---

### 2026-12-18: Driver OB1203 không được biên dịch dù Kconfig bật
- Triệu chứng: test emulated báo `fatal error: ob1203.h: No such file or directory`, mặc dù `.config` có `CONFIG_OB1203=y`.
- Tầng nghi ngờ: cấu hình (CMake/Kconfig).
- Khoanh vùng: `.config` đúng; thư mục `drivers/sensor/ob1203` không có trong cây build.
- Nguyên nhân: `drivers/sensor/CMakeLists.txt` kiểm `CONFIG_SENSOR_OB1203`, còn symbol thật là `CONFIG_OB1203`. CMake với tên symbol sai thì im lặng, không báo lỗi.
- Cách sửa: `add_subdirectory_ifdef(CONFIG_OB1203 ob1203)`.
- Test thêm để không lặp lại: test emulated include `ob1203.h` riêng của driver nên lỗi lộ ra ngay lúc biên dịch.

### 2026-12-18: Test `i2c_bus` lỗi link `__device_dts_ord_129`
- Triệu chứng: `undefined reference to __device_dts_ord_129` ở `DEVICE_DT_GET(icp10101)`.
- Tầng nghi ngờ: cấu hình (module west).
- Nguyên nhân: driver `icp101xx` có `depends on ZEPHYR_HAL_TDK_MODULE`, mà `west.yml` lọc module bằng `name-allowlist` nên chưa kéo `hal_tdk` về. Node DT có `okay` nhưng driver bị tắt, nên không có device.
- Cách sửa: thêm `hal_tdk` vào `name-allowlist`.
- Bài học: `DEVICE_DT_GET` lỗi link (không phải lỗi biên dịch) nghĩa là node bật nhưng driver không vào build: xem `depends on` của driver.

### 2026-12-18: Unit test lux sai 1000 lần
- Triệu chứng: `test_datasheet_example_all_gains` fail khi chạy bằng gcc trên host.
- Nguyên nhân: hằng mong đợi trong test viết 5 000 000 µlux (5 lux) thay vì 5 000 000 000 µlux (5000 lux). Hàm quy đổi đúng.
- Bài học: viết hằng số lớn kèm chú thích đơn vị; chạy unit test sớm, ngay cả bằng gcc trên host khi chưa có native_sim.

### 2026-12-18: CI: mọi test driver trên `native_sim` lỗi `DT_N_S_gpio_emul_PATH redefined`
- Triệu chứng: CI lần đầu (run 50229020001). Trên `qemu_cortex_m3` các test pass, còn trên `native_sim` cả 3 biến thể test driver lỗi biên dịch `"DT_N_S_gpio_emul_*" redefined [-Werror]`.
- Tầng nghi ngờ: devicetree của test (lỗi chỉ xảy ra trên một board).
- Nguyên nhân: `native_sim.dts` đã có node `gpio0: gpio_emul`. Overlay của test thêm node `/gpio-emul`. Khi sinh macro, `-` đổi thành `_`, nên hai node khác nhau cùng ra một tên macro. dtc không báo lỗi vì hai tên node khác nhau.
- Cách sửa: đổi tên node trong overlay thành `ob1203-int-gpio`.
- Bài học: đặt tên node trong overlay của test cho riêng, không dùng tên chung như `gpio-emul` hay `i2c`, vì board khác có thể đã có node trùng tên sau khi đổi `-` thành `_`.

### 2026-12-18: CI: `build_all/sensor` dừng ở Kconfig vì thiếu `hal_st`
- Triệu chứng: job `upstream-dry-run`, mọi kịch bản của `build_all/sensor` báo `USE_STDC_LSM9DS1 ... has direct dependencies HAS_STMEMSC && 0` rồi `Aborting due to Kconfig warnings`. Driver OB1203 không liên quan.
- Nguyên nhân: một số driver cảm biến trong cây Zephyr `select` symbol của `hal_st` và `hal_wurthelektronik`. `name-allowlist` trong `west.yml` không kéo hai module này, nên symbol chọn vào bị treo và Kconfig coi đó là lỗi. CI của Zephyr upstream kéo đủ module nên không gặp.
- Cách sửa: job dry-run thêm `hal_st` và `hal_wurthelektronik` vào allowlist rồi chạy `west update` cho riêng hai module này. Workspace thường không bị ảnh hưởng.

---

## 4. Kết quả test

| Ngày | Lớp | Lệnh | Kết quả | Log |
| --- | --- | --- | --- | --- |
| 2026-12-18 | 1 (host gcc) | `gcc` + shim ztest, `tests/unit/ob1203_conv/src/main.c` | 8/8 pass | journal day3 |
| 2026-12-18 | build | 10 cấu hình `west build` (ck_ra6m5, qemu_cortex_m3) | 10/10 build, 0 warning | journal day6 |
| 2026-12-18 | build | `twister -p ck_ra6m5 --cmake-only` 11 kịch bản dùng trên board | 11/11 | journal day6 |
| 2026-12-18 | 1 (`native_sim`, `qemu_cortex_m3`) | CI run 50229020001 | 12/12 trên mỗi nền | artifact `twister-reports` |
| 2026-12-18 | 2 (`qemu_cortex_m3`) | CI run 50229020001, 3 biến thể trigger | own 17/18, global 17/18, none 15/18; phần còn lại là skip theo biến thể, 0 fail | artifact `twister-reports` |
| 2026-12-18 | 2 (`native_sim`) | CI run 50229020001 | lỗi build (bug log ở trên) | |
| 2026-12-18 | 1, 2 (`native_sim`, `qemu_cortex_m3`) | CI run 50232848963, job `build-and-test` | **pass**: unit 12/12 mỗi nền; driver own 17/18, global 17/18, none 15/18 trên cả hai nền, còn lại là skip theo biến thể, 0 fail | artifact `twister-reports` |
| 2026-12-18 | 2 + build_all (cây Zephyr, bố cục upstream) | CI run 50234064678, job `upstream-dry-run` | **pass**: test driver 29/30, 29/30, 27/30 trên `native_sim` và `native_sim/native/64` (gồm cả unit test), còn lại là skip; `build_all/sensor` 16/16 build, 0 warning | artifact `twister-upstream` |
| | 3 (board) | `scripts/hw_test.ps1` | chưa chạy | |

---

## 5. Chuyện để kể khi phỏng vấn (chọn 2–3 bug khó nhất)

Khung: triệu chứng → cách khoanh vùng → bằng chứng đo được → cách sửa → học được gì.

1.
2.
3.
