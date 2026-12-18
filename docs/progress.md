# Tiến độ 7 ngày

Theo `plan.md`. Mỗi ngày chỉ xong khi **test cuối ngày pass**, không chỉ build pass.

Nếu trễ, giữ theo thứ tự ưu tiên: board port pass test trên board → PR board port → driver pass emulated test → driver pass trên board. Trigger và PR driver có thể dời sang tuần sau.

## Trước ngày 1

- [x] Tìm `ck_ra6m5` trong `boards/renesas/` và trong Issues/PR của Zephyr trên GitHub: **chưa có** (2026-12-17)
- [x] Tìm OB1203 trong `drivers/sensor/` và trong PR: **chưa có** (2026-12-17). Nếu sau này có người làm → xem lại phương án trong `CK-RA6M5_Zephyr_Plan.md` §6
  - Zephyr `main` @ `1806ef86003089850b6e460fd17d7313c132cb5d` (2026-12-17): grep `ob1203` trong `drivers/sensor`, `dts/bindings/sensor`, `include/zephyr/drivers/sensor`, `tests/drivers/sensor`, `tests/drivers/build_all/sensor`, `samples/sensor`, `boards/renesas` → 0 kết quả. Driver Renesas hiện có: `hs300x`, `hs400x`, `isl29035`.
  - GitHub search (PR + issue, mở và đã đóng) trên `zephyr` và `hal_renesas` với `OB1203`, `ck_ra6m5`, `ck-ra6m5`, `CK-RA6M5` → 0 kết quả.
  - Kiểm lại trước khi mở PR (ngày 7), vì trong tuần có thể có người gửi PR.
- [ ] Tải đủ tài liệu: CK-RA6M5 User's Manual, RA6M5 HW Manual, RA6M5 Datasheet, OB1203 datasheet
- [ ] Chuẩn bị logic analyzer + PulseView

## Ngày 1: toolchain + khung board

- [x] Tạo manifest repo, `west.yml`, `zephyr/module.yml`; `west init -l` + `west update`
- [x] Cài Zephyr SDK, J-Link Software (J-Link chưa có trong PATH)
- [x] Xác nhận bảng chân trong `docs/hardware.md` với PDF (clock, SCI5, LED, nút, I2C0)
- [x] Board out-of-tree copy từ `ek_ra6m5`: clock HOCO (X1 không lắp), console SCI5, LED, nút, IIC0. Build pass, **chưa chạy trên board**
- **Test:** board thật
  - [ ] `hello_world` in ra UART
  - [ ] `blinky` nháy LED
  - [ ] `button` đọc được nút

## Ngày 2: hoàn thiện board port

- [ ] UART, GPIO, I2C0, SPI, flash partitions trong `.dts`
- [ ] `ck_ra6m5.yaml` có `supported:`
- **Test:** twister trên board thật
  - [ ] `tests/drivers/uart`
  - [ ] `tests/drivers/i2c`
  - [ ] `tests/drivers/flash/common`
  - [ ] `tests/drivers/gpio` (cần dây loopback)

## Ngày 3: driver OB1203, bước đầu

- [ ] Đọc datasheet, điền bảng trong `NOTES.md` §1
- [ ] Module driver: binding, Kconfig, CMakeLists, `init` đọc PART_ID
- [ ] Tách hàm quy đổi raw → đơn vị thành hàm thuần
- **Test:**
  - [ ] Unit test hàm quy đổi pass trên `native_sim`
  - [ ] Board thật: đọc đúng PART_ID
  - [ ] Có trace logic analyzer đọc PART_ID → `docs/la/`

## Ngày 4: fetch/get + emulator

- [ ] `sample_fetch` / `channel_get` đầy đủ
- [ ] I2C emulator `ob1203_emul.c` theo register map
- **Test:**
  - [ ] Emulated ztest pass trên `native_sim`
  - [ ] Emulated ztest pass trên `qemu_cortex_m3`
  - [ ] Board thật: giá trị đo hợp lý so với tham chiếu

## Ngày 5: trigger + test lỗi + CI

- [ ] Trigger data-ready qua P403
- [ ] Sample gửi dữ liệu lên PC
- [ ] Test nhánh lỗi: NACK, sai PART_ID, quá thời gian
- [ ] GitHub Actions chạy lớp 1 + 2 mỗi lần push
- **Test:**
  - [ ] Test lỗi pass trên emulator
  - [ ] CI xanh

## Ngày 6: chạy lại toàn bộ, compliance, doc

- [ ] Chạy lại cả ba lớp, fix bug
- [ ] `check_compliance.py` sạch
- [ ] `boards/renesas/ck_ra6m5/doc/index.rst`
- **Test:**
  - [ ] Cả ba lớp xanh
  - [ ] Compliance sạch

## Ngày 7: upstream + README + CV

- [ ] Mở PR `boards: renesas: add ck_ra6m5`
- [ ] README có ảnh trace và bảng kết quả test
- [ ] Cập nhật CV (chỉ ghi phần đã làm xong)
- **Test:**
  - [ ] PR đã mở, CI upstream chạy

## Tiêu chí hoàn thành cuối tuần

- [ ] Unit test pass, có test giá trị biên
- [ ] Emulated test pass trên `native_sim` và `qemu_cortex_m3`, có ít nhất 3 test nhánh lỗi
- [ ] Twister trên board thật pass cho UART, GPIO, I2C, flash và driver cảm biến
- [ ] Có ít nhất một ảnh trace logic analyzer khớp với giá trị đọc được
- [ ] CI xanh trên GitHub
- [ ] PR board port đã mở: link `____`
