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
