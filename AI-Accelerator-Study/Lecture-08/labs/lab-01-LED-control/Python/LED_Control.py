import os
import mmap
import struct
import time

# =====================================================
# 1. KHAI BÁO THÔNG SỐ PHẦN CỨNG
# =====================================================

# Thiết bị UIO đại diện cho Custom IP trên FPGA
UIO_DEVICE = "/dev/uio0"

# Kích thước vùng bộ nhớ ánh xạ: 64 KiB
# Tương ứng Address Range trong Vivado
MAP_SIZE = 0x10000

# Offset của thanh ghi slv_reg0 điều khiển LED
# Địa chỉ vật lý: 0x40000000 + 0x00
LED_OFFSET = 0x00

# =====================================================
# 2. MỞ THIẾT BỊ UIO
# =====================================================

# Mở thiết bị UIO với quyền đọc và ghi
# fd là File Descriptor do hệ điều hành cung cấp
fd = os.open(UIO_DEVICE, os.O_RDWR)

# =====================================================
# 3. ÁNH XẠ BỘ NHỚ FPGA
# =====================================================

try:
    # Ánh xạ vùng thanh ghi của IP vào bộ nhớ ảo
    # của chương trình Python
    with mmap.mmap(
        fd,
        MAP_SIZE,
        flags=mmap.MAP_SHARED,
        prot=mmap.PROT_READ | mmap.PROT_WRITE
    ) as ip:

        print("LED Control using Python")
        print("Blink: 500 ms ON / 500 ms OFF")
        print("Press Ctrl+C to stop")

        # =============================================
        # 4. ĐIỀU KHIỂN LED
        # =============================================

        try:
            # Vòng lặp vô hạn điều khiển LED nhấp nháy
            while True:

                # Ghi giá trị 15 (0x0F = 0b1111)
                # vào thanh ghi slv_reg0
                # Bật cả bốn LED
                #
                # "<I": số nguyên không dấu 32 bit,
                # sử dụng thứ tự byte Little Endian
                struct.pack_into("<I", ip, LED_OFFSET, 15)

                # Duy trì trạng thái LED sáng trong 500 ms
                time.sleep(0.5)

                # Ghi giá trị 0 (0b0000)
                # Tắt cả bốn LED
                struct.pack_into("<I", ip, LED_OFFSET, 0)

                # Duy trì trạng thái LED tắt trong 500 ms
                time.sleep(0.5)

        except KeyboardInterrupt:
            # Xử lý khi người dùng nhấn Ctrl+C
            print("\nStop LED Control")

        finally:
            # Đảm bảo tắt toàn bộ LED trước khi thoát
            struct.pack_into("<I", ip, LED_OFFSET, 0)

finally:
    # =================================================
    # 5. GIẢI PHÓNG TÀI NGUYÊN
    # =================================================

    # Đóng File Descriptor của thiết bị UIO
    # Vùng mmap được giải phóng tự động khi thoát with
    os.close(fd)

    print("UIO device closed")