# Tiến độ 7 ngày

Theo kế hoạch 7 ngày (`.claude/plan.md` trong workspace, không commit). Mỗi ngày chỉ xong khi **test cuối ngày pass**, không chỉ build pass.

Nếu trễ, giữ theo thứ tự ưu tiên: board port pass test trên board → PR board port → driver pass emulated test → driver pass trên board. Trigger và PR driver có thể dời sang tuần sau.

## Trước ngày 1

- [x] Tìm `ck_ra6m5` trong `boards/renesas/` và trong Issues/PR của Zephyr trên GitHub: **chưa có** (2026-12-17)
- [x] Tìm OB1203 trong `drivers/sensor/` và trong PR: **chưa có** (2026-12-17). Nếu sau này có người làm → xem lại phương án trong `.claude/CK-RA6M5_Zephyr_Plan.md` §6
  - Zephyr `main` @ `1806ef86003089850b6e460fd17d7313c132cb5d` (2026-12-17): grep `ob1203` trong `drivers/sensor`, `dts/bindings/sensor`, `include/zephyr/drivers/sensor`, `tests/drivers/sensor`, `tests/drivers/build_all/sensor`, `samples/sensor`, `boards/renesas` → 0 kết quả. Driver Renesas hiện có: `hs300x`, `hs400x`, `isl29035`.
  - GitHub search (PR + issue, mở và đã đóng) trên `zephyr` và `hal_renesas` với `OB1203`, `ck_ra6m5`, `ck-ra6m5`, `CK-RA6M5` → 0 kết quả.
  - Kiểm lại trước khi mở PR (ngày 7), vì trong tuần có thể có người gửi PR.
- [x] Tải tài liệu: CK-RA6M5 v1 User's Manual, RA6M5 HW Manual, OB1203 datasheet (đã đối chiếu, xem NOTES §2 2026-12-18). Còn thiếu RA6M5 Datasheet (thông số điện), chưa cần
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

- [x] UART, GPIO, I2C0 (HS3001, ICP-10101), flash partition, ioport7 cho loopback trong `.dts`. SPI không làm: không có thiết bị SPI trên board
- [x] `ck_ra6m5.yaml` có `supported:` flash, gpio, i2c, uart. **Bỏ mục nào fail ở lớp 3**
- **Test:** twister trên board thật
  - [ ] UART: `samples/hello_world` (harness console). `tests/drivers/uart/uart_basic_api` cần người gõ phím nên không dùng
  - [ ] I2C: `tests/boards/ck_ra6m5/i2c_bus` (test `i2c_api` upstream cần cảm biến gy271)
  - [ ] `tests/drivers/flash/common`
  - [ ] `tests/drivers/gpio` (cần dây loopback)

## Ngày 3: driver OB1203, bước đầu

- [x] Đọc datasheet, điền bảng trong `NOTES.md` §1
- [x] Module driver: binding, Kconfig, CMakeLists, `init` nhận dạng chip (PART_ID không được công bố, xem NOTES §1)
- [x] Tách hàm quy đổi raw → đơn vị thành hàm thuần (`ob1203_conv.c`)
- **Test:**
  - [x] Unit test hàm quy đổi pass trên `native_sim`: 12/12 (CI run 50232848963)
  - [ ] Board thật: đọc đúng PART_ID
  - [ ] Có trace logic analyzer đọc PART_ID → `docs/la/`

## Ngày 4: fetch/get + emulator

- [x] `sample_fetch` / `channel_get` đầy đủ
- [x] I2C emulator `ob1203_emul.c` theo register map
- **Test:**
  - [x] Emulated ztest pass trên `native_sim` (CI run 50232848963)
  - [x] Emulated ztest pass trên `qemu_cortex_m3` (CI run 50232848963)
  - [ ] Board thật: giá trị đo hợp lý so với tham chiếu

## Ngày 5: trigger + test lỗi + CI

- [x] Trigger data-ready qua P403 (code xong, kiểm bằng emulator; board chờ lớp 3)
- [x] Sample gửi dữ liệu lên PC (`samples/ob1203`, CSV qua console)
- [x] Test nhánh lỗi: NACK lúc fetch, NACK lúc init, sai chip, ngưỡng ngoài dải, kênh không hỗ trợ. Không có test "quá thời gian": driver không chờ cờ nào
- [x] GitHub Actions chạy lớp 1 + 2 mỗi lần push
- **Test:**
  - [x] Test lỗi pass trên emulator (NACK, sai PART_ID, lỗi bus khi fetch và async)
  - [x] Job `build-and-test` xanh (run 50232848963); job `upstream-dry-run` đang chờ chạy lại

## Ngày 6: chạy lại toàn bộ, compliance, doc

- [ ] Chạy lại cả ba lớp, fix bug
- [ ] `check_compliance.py` sạch: checkpatch với cấu hình Zephyr đã sạch trên mọi file mới; chạy đủ compliance trong cây upstream khi làm PR (`docs/upstream.md`)
- [x] `boards/renesas/ck_ra6m5/doc/index.rst` (thiếu ảnh board `ck_ra6m5.webp`)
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
- [x] Emulated test pass trên `native_sim` và `qemu_cortex_m3`, có ít nhất 3 test nhánh lỗi
- [ ] Twister trên board thật pass cho UART, GPIO, I2C, flash và driver cảm biến
- [ ] Có ít nhất một ảnh trace logic analyzer khớp với giá trị đọc được
- [ ] CI xanh trên GitHub
- [ ] PR board port đã mở: link `____`
