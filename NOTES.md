# NOTES: nhật ký kỹ thuật

Ghi mỗi lần tra manual, đo đạc hoặc fix bug. File này là nguồn để viết README và để chuẩn bị câu chuyện khi phỏng vấn.

Quy ước: mục mới nhất ở trên cùng mỗi phần. Ảnh trace logic analyzer lưu ở `docs/la/`.

---

## 1. Datasheet OB1203: trích cho driver

Nguồn: OB1203 datasheet, phiên bản: `____`

| Phần trong datasheet | Giá trị | Mục / trang | Vào đâu trong code |
| --- | --- | --- | --- |
| Địa chỉ I2C 7-bit | 0x53 (theo schematic tr.12) | | `reg` trong DT |
| Tốc độ I2C tối đa | | | `clock-frequency` của bus |
| Clock stretching | | | |
| Thanh ghi PART_ID và giá trị mong đợi | | | `ob1203.h`, hàm `init` |
| Thanh ghi config (ALS, PS, PPG) | | | `ob1203.h` |
| Thanh ghi data (ALS, PS, raw) | | | `sample_fetch` |
| Thanh ghi status / cờ data-ready | | | `sample_fetch`, trigger |
| Power-up: thời gian chờ | | | `init` |
| Soft reset: lệnh và thời gian chờ | | | `init` |
| Thời gian chuyển đổi ALS / PS | | | `sample_fetch` |
| Byte order, số bit của data | | | `channel_get` |
| Công thức ra lux / proximity | | | hàm quy đổi (unit test) |
| Chân INT: mức tích cực, cách xóa cờ | | | trigger, `int-gpios` |
| Tùy chọn cấu hình: gain, độ phân giải, tốc độ, LED current | | | binding / Kconfig |

### Ví dụ số liệu trong datasheet (dùng cho unit test)

| Input raw | Kết quả mong đợi | Nguồn |
| --- | --- | --- |
| | | |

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

## 4. Kết quả test

| Ngày | Lớp | Lệnh | Kết quả | Log |
| --- | --- | --- | --- | --- |
| | | | | |

---

## 5. Chuyện để kể khi phỏng vấn (chọn 2–3 bug khó nhất)

Khung: triệu chứng → cách khoanh vùng → bằng chứng đo được → cách sửa → học được gì.

1.
2.
3.
