# Chạy test trên board (lớp 3)

Toàn bộ phần mềm đã build cho `ck_ra6m5`. Trên board chỉ còn ba việc: **nạp code, đọc log, đo tín hiệu**. Làm theo thứ tự dưới đây, ghi kết quả vào `docs/journal/day7.md`.

Mọi lệnh chạy từ `E:\CK_RA6M5`.

## 0. Chuẩn bị (5 phút)

1. Cắm **hai** cáp USB: **J14** (DEBUG1, J-Link OB) để nạp code, và **J20** (USB-serial RL78G1C) để xem console. Theo schematic trang 7 và 15, SCI5 chỉ nối ra J20. User manual v1 không nhắc tới J20, nên đây là điểm cần xác nhận trên board.
   - Jumper: giữ nguyên như lúc nhận board (J16 hở). Nếu `west flash` báo không kết nối được thì thử cắm J15. User manual v1 tự mâu thuẫn về J15, xem `docs/hardware.md`.
   - LED5 (vàng) nhấp nháy nghĩa là J-Link chưa được PC nhận; sáng đứng là đã kết nối (UM §5.2.1).
2. Tìm cổng COM của console: Device Manager → Ports. Rút J20 ra rồi cắm lại để biết cổng nào là của RL78.
3. J-Link chưa có trong PATH. Script tự thêm `C:\Program Files\SEGGER\JLink_V924a`.
4. Mở terminal 115200 8N1 (PuTTY hoặc `python -m serial.tools.miniterm COM5 115200`). Đóng terminal trước khi chạy twister, vì twister cần giữ cổng COM.

## 1. Nạp lần đầu bằng tay (bring-up)

Mục tiêu: chứng minh clock, console, LED và nút hoạt động trước khi chạy test tự động.

```powershell
west build -p -b ck_ra6m5 deps/zephyr/samples/hello_world -d build/hw1
west flash -d build/hw1 -r jlink --commander "C:\Program Files\SEGGER\JLink_V924a\JLink.exe"
```

| Bước | Kỳ vọng | Nếu sai, xem |
| --- | --- | --- |
| `west flash` | `J-Link: Flash download: ... O.K.` | Sai `--device` → `board.cmake`; driver J-Link |
| Console sau khi nhấn RESET | `*** Booting Zephyr OS build v4.5.0 ***` rồi `Hello World! ck_ra6m5/r7fa6m5bh3cfc` | Không ra gì: sai COM hoặc sai baud → `NOTES.md` §2 "Kiểm tra trước lần flash đầu tiên". Ra ký tự rác: clock sai (PLL/HOCO) |

```powershell
west build -p -b ck_ra6m5 deps/zephyr/samples/basic/blinky -d build/hw2
west flash -d build/hw2 -r jlink --commander "C:\Program Files\SEGGER\JLink_V924a\JLink.exe"
```

Kỳ vọng: **LED1** sáng 1 s, tắt 1 s (blinky đảo LED mỗi `SLEEP_TIME_MS` = 1000 ms). Nếu đo P610 bằng logic analyzer: chu kỳ 2.000 s ± 1 % chứng minh clock hệ thống đúng. Clock sai thì chu kỳ lệch theo đúng tỉ lệ.

```powershell
west build -p -b ck_ra6m5 deps/zephyr/samples/basic/button -d build/hw3
west flash -d build/hw3 -r jlink --commander "C:\Program Files\SEGGER\JLink_V924a\JLink.exe"
```

Kỳ vọng: console in `Press the button`. Nhấn **S2** thì in `Button 11 pressed at ...`, nhả ra thì in `Button 11 released at ...` (11 là `INPUT_KEY_0`), và LED1 sáng khi giữ nút.

## 2. Test tự động bằng twister

```powershell
.\ck-ra6m5-zephyr\scripts\hw_test.ps1 -Port COM5
```

Script nạp và chạy lần lượt từng nhóm. Mỗi image cần khoảng 30 đến 60 giây:

| Nhóm | Test | Chứng minh |
| --- | --- | --- |
| `console` | `samples/hello_world` | UART console, clock |
| `driver` | `tests/unit/ob1203_conv`, `tests/drivers/sensor/ob1203` (3 biến thể trigger) | Driver + emulator chạy đúng trên Cortex-M33 thật |
| `i2c` | `tests/boards/ck_ra6m5/i2c_bus` | I2C0: 6 cảm biến ACK, HS3001 và ICP-10101 đọc được giá trị hợp lý |
| `ob1203` | `tests/boards/ck_ra6m5/ob1203` | OB1203 thật: init, lux, proximity, ngắt INT trên P403 |
| `flash` | `tests/drivers/flash/common` | Ghi, xóa và đọc data flash (`storage_partition`) |
| `sample` | `samples/ob1203` | Sample in CSV đúng format |
| `gpio` | `tests/drivers/gpio/gpio_basic_api` | GPIO in, out và ngắt. **Cần dây**, xem dưới |

Test GPIO cần nối dây **PMOD2 (J5) chân 9 (P414) với chân 10 (P708)**, rồi chạy:

```powershell
.\ck-ra6m5-zephyr\scripts\hw_test.ps1 -Port COM5 -Only gpio -Loopback
```

Chạy lại một nhóm: `-Only i2c`. Log từng test nằm ở `build\hw\<thời điểm>\<nhóm>\...\handler.log`.

### Lỗi có thể gặp và cách đọc

| Triệu chứng | Nguyên nhân khả dĩ | Làm gì |
| --- | --- | --- |
| `i2c_bus`: `0x32 ZMOD4410 NO ACK` hoặc `0x33 ZMOD4510 NO ACK` | Chân RES_N của ZMOD nối P307/P306. Zephyr không lái hai chân này, nên ZMOD có thể đang bị giữ reset | Đo P306/P307. Nếu ở mức thấp: ghi vào NOTES, bỏ hai địa chỉ này khỏi test (board không có driver ZMOD) |
| `i2c_bus`: mọi địa chỉ đều NO ACK | Pinctrl IIC0 sai, hoặc bus bị kẹt | Đo SCL/SDA: có xung 400 kHz không? SDA bị giữ thấp không? |
| `ob1203`: `Unexpected reset values` | Lệnh soft reset không có hiệu lực, hoặc giá trị reset khác datasheet | Chụp trace lúc init (mục 3), gửi log `Unexpected reset values 0x.. 0x.. 0x..` |
| `ob1203`: `no INT on P403` | Ngắt port_irq14 chưa chạy, hoặc thiếu pull-up | Đo P403: có xung xuống mỗi 100 ms không? Có xung mà không có ngắt → lỗi phía MCU (IRQ/NVIC). Không có xung → lỗi cấu hình OB1203 |
| `ob1203`: `no light counts` | Che mất cảm biến hoặc phòng tối | Chiếu đèn vào rồi chạy lại |
| Flash timeout trong twister | Cổng COM bị terminal khác giữ | Đóng terminal |

## 3. Đo tín hiệu bằng logic analyzer

Xem `docs/la/README.md`. Cần ít nhất một ảnh trace khớp với giá trị trong log.

## 4. Gửi lại kết quả

Copy vào `docs/journal/day7.md`, hoặc dán vào chat:

1. Bảng Summary cuối cùng của `hw_test.ps1`.
2. `handler.log` của nhóm bị FAIL.
3. Ảnh trace (`docs/la/*.png`) cùng dòng log tương ứng.

Claude chỉ đánh dấu lớp 3 là pass sau khi thấy log thật.
