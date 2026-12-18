# Ngày 7 (____-__-__): chạy trên board, trace, PR

**Mục tiêu:** lớp 3 xanh, có trace logic analyzer, mở PR board port.

**Trạng thái:** chưa bắt đầu.

---

## 0. Điểm còn mở từ đợt đối chiếu tài liệu (NOTES §2, 2026-12-18)

Board: **v1** (người dùng đã xác nhận).

| Điểm | Cách kiểm | Kết quả |
| --- | --- | --- |
| Console SCI5 ra cổng USB J20 (RL78G1C). User manual không nói tới, chỉ có schematic | Cắm J20, xem Device Manager có cổng COM mới không, rồi chạy hello_world | |
| Trạng thái J15 lúc nhận board (UM Table 2 ghi Open, Table 4/6 ghi Closed) | Nhìn jumper; nếu `west flash` lỗi kết nối thì thử cắm J15 | J15: cắm / hở. Flash được: |

Khi đã có kết quả: cập nhật cột "Đã xác nhận" trong `docs/hardware.md` và sửa mục J15 trong `docs/hw-test.md`.

## 1. Bring-up bằng tay (`docs/hw-test.md` §1)

| Bước | Kết quả | Log / ghi chú |
| --- | --- | --- |
| `west flash` hello_world | | |
| Console in `Hello World! ck_ra6m5/r7fa6m5bh3cfc` | | COM: |
| Blinky: LED1 chu kỳ 2 s | | Đo được: |
| Button: `Button 11 pressed` | | |

## 2. Twister (`scripts/hw_test.ps1`)

Dán bảng Summary:

```
```

| Nhóm | Kết quả | Ghi chú |
| --- | --- | --- |
| console | | |
| driver | | |
| i2c | | Địa chỉ NO ACK: |
| ob1203 | | PART_ID thật: 0x__ |
| flash | | |
| sample | | |
| gpio (loopback) | | |

## 3. Logic analyzer (`docs/la/README.md`)

| Trace | File | Khớp log? |
| --- | --- | --- |
| Init OB1203 | `docs/la/ob1203_init.png` | |
| INT + đọc dữ liệu | `docs/la/ob1203_int.png` | |

Số đo: tần số SCL ____, chu kỳ INT ____, độ trễ từ INT đến START ____.

## 4. Bug và sửa

## 5. PR

- Link: ____
