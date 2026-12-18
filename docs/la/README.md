# Đo tín hiệu bằng logic analyzer

Mục tiêu: có ít nhất một ảnh trace mà giá trị trên dây khớp với giá trị driver in ra. Đây là bằng chứng mạnh nhất cho lớp 3.

## Đấu dây

| Kênh | Tín hiệu | Chân MCU | Điểm đo gợi ý |
| --- | --- | --- | --- |
| D0 | SCL0 | P400 | Chân pull-up R15 hoặc R16 (1.5 kΩ, cạnh HS3001, schematic trang 12) |
| D1 | SDA0 | P401 | Chân còn lại của R15/R16 |
| D2 | OB1203 INT | P403 | Chân 13 của U12 (OB1203), hoặc lỗ TP gần OB1203 |
| D3 | LED1 (tùy chọn) | P610 | Đo chu kỳ blinky để kiểm clock |
| GND | GND | | Bất kỳ chân GND nào trên header |

> Vị trí R15, R16 và TP trên PCB **chưa được xác nhận trên board**. Tra silkscreen trước khi kẹp que. Khi đã tìm được, ghi lại vào bảng này.

PulseView: sample rate ≥ 4 MHz (I2C chạy 400 kHz), thêm decoder **I2C** (SCL = D0, SDA = D1). Trigger theo cạnh xuống của SDA khi SCL đang cao (điều kiện START), hoặc cạnh xuống của D2.

## Trace 1: init OB1203 (bắt buộc)

Nạp `tests/boards/ck_ra6m5/ob1203` hoặc `samples/ob1203`, bấm bắt trace, rồi nhấn RESET trên board.

Chuỗi mong đợi khi dùng cấu hình mặc định của binding (gain 3, 18 bit, 100 ms, LED 511, 8 xung, 42 µs, 100 ms):

| # | Frame | Ý nghĩa | Ghi chú |
| --- | --- | --- | --- |
| 1 | `W 0x53` `15` `80` → **NACK ở byte 80** | Soft reset | Datasheet 8.2.9: chip reset ngay nên không ACK. Đây là hành vi đúng, không phải lỗi |
| – | khoảng lặng ≈ 10 ms | `OB1203_RESET_TIME_MS` | Đo khoảng cách để kiểm thời gian chờ |
| 2 | `W 0x53` `22`, Sr, `R 0x53` `22` `01` | LS_RES_PERIOD và LS_GAIN sau reset | Khớp giá trị reset (Table 12) |
| 3 | `W 0x53` `2E`, Sr, `R 0x53` `09` | PPG_PS_GAIN | |
| 4 | `W 0x53` `3D`, Sr, `R 0x53` `xx` | PART_ID | So với dòng log `PART_ID 0x..`. **Giá trị này datasheet không công bố: ghi lại** |
| 5 | `W 0x53` `22` `22` | 18 bit, 100 ms | |
| 6 | `W 0x53` `23` `01` | Gain 3 | |
| 7 | `W 0x53` `17` `FF` `01` | LED current 511 | Little-endian |
| 8 | `W 0x53` `19` `1A` | 8 xung, bit 2:0 = 010b | |
| 9 | `W 0x53` `1A` `15` | 42 µs, 100 ms | |
| 10 | `W 0x53` `15` `01` | Bật LS | |
| 11 | `W 0x53` `16` `01` | Bật PS | |

Board DTS bật sẵn HS3001 (0x44) và ICP-10101 (0x63), nên trong trace có thể xen các frame tới hai địa chỉ này trước hoặc sau OB1203. Lọc decoder theo địa chỉ 0x53 cho dễ nhìn.

Lưu thành `docs/la/ob1203_init.png` và file `.sr`. Thêm dòng log tương ứng vào `docs/journal/day7.md`.

## Trace 2: đọc dữ liệu và INT (khuyến nghị)

Với `tests/boards/ck_ra6m5/ob1203` (test `test_data_ready_interrupt`), hoặc với sample:

- D2 (INT) xuống thấp khoảng mỗi 100 ms (chu kỳ PS).
- Ngay sau cạnh xuống: `W 0x53` `00`, Sr, `R 0x53` `s0` `s1` (đọc STATUS). INT lên lại ngay sau frame này, vì đọc STATUS là xóa cờ (datasheet 7.6).
- Sample: tiếp theo là `W 0x53` `02`, Sr, `R 0x53` + 17 byte. Byte 0–1 là PS (little-endian), byte 5–7 là green.

Cần đo và ghi lại:

| Đại lượng | Cách đo | Kỳ vọng |
| --- | --- | --- |
| Tần số SCL | Decoder hoặc đo chu kỳ | ≤ 400 kHz |
| Độ trễ từ INT xuống đến START đầu tiên | Con trỏ thời gian | Vài chục đến vài trăm µs (work queue hoặc thread) |
| Chu kỳ INT | Giữa hai cạnh xuống | ≈ 100 ms |
| Giá trị green trong frame và trong CSV | Giải mã byte 5–7 (20 bit LE) | Trùng với cột `green` trên console |

Lưu thành `docs/la/ob1203_int.png`.

## Trace 3: quét bus I2C (tùy chọn)

`tests/boards/ck_ra6m5/i2c_bus`: thấy 6 frame `R` lần lượt ở 0x32, 0x33, 0x44, 0x53, 0x63, 0x68 (ACK), rồi một frame ở 0x10 (NACK).
