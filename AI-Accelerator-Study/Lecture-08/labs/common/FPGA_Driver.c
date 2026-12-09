/* FPGA_Driver.c — ZC706 / PetaLinux
 * Driver dùng chung để truy cập Custom IP qua Linux UIO và mmap().
 * File này được include trong chương trình C của từng bài Lab.
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

/* 1. Cấu hình địa chỉ dùng chung
 * BASE ADDRESS: lấy từ Address Editor trong Vivado.
 * Phải trùng với địa chỉ reg trong my_ip.dts (và my_ip.dtbo).
 * Phạm vi: 0x40000000 - 0x4000FFFF (64 KiB).
 * Nếu đổi Base Address hoặc Range, cập nhật cả Vivado, DTS và driver.
 */
#define MY_IP_BASE_PHYS  UINT64_C(0x40000000)  // Địa chỉ vật lý của IP
#define REG_MMAP_SIZE    0x00010000u          // Address Range: 64 KiB
#define UIO_MY_IP        "MY_IP"              // linux,uio-name trong DTS
#define UIO_SYSFS        "/sys/class/uio"

typedef uint64_t U64;
typedef uint32_t U32;

/* Con trỏ volatile giúp mỗi lần đọc/ghi thanh ghi là một truy cập MMIO. */
static struct {
    U64 reg_phys;
    volatile U32 *pio_32_mmap;
} MY_IP_info;

/* 2. Đọc thuộc tính thiết bị UIO từ sysfs. */
static int read_text(const char *path, char *buffer, size_t length)
{
    FILE *file = fopen(path, "r");
    if (file == NULL)
        return -1;

    int ok = (fgets(buffer, length, file) != NULL);
    fclose(file);

    if (!ok)
        return -1;

    buffer[strcspn(buffer, "\r\n")] = '\0';
    return 0;
}

static int read_uio_value(const char *dev, const char *attr, U64 *value)
{
    char path[512], buffer[64], *end;

    snprintf(path, sizeof(path), UIO_SYSFS "/%s/maps/map0/%s", dev, attr);
    if (read_text(path, buffer, sizeof(buffer)) != 0)
        return -1;

    errno = 0;
    unsigned long long number = strtoull(buffer, &end, 0);
    if (errno != 0 || end == buffer || *end != '\0')
        return -1;

    *value = (U64)number;
    return 0;
}

/* Kiểm tra tên, Base Address, Range và offset của map0.
 * Không dùng cố định /dev/uio0 vì Linux có thể cấp số UIO khác.
 */
static int is_target_dev(const char *dev)
{
    char path[512], name[64];
    U64 addr, size, offset;

    snprintf(path, sizeof(path), UIO_SYSFS "/%s/name", dev);
    if (read_text(path, name, sizeof(name)) != 0 ||
        strcmp(name, UIO_MY_IP) != 0)
        return 0;

    if (read_uio_value(dev, "addr", &addr) != 0 ||
        read_uio_value(dev, "size", &size) != 0 ||
        read_uio_value(dev, "offset", &offset) != 0 ||
        addr != MY_IP_BASE_PHYS || size != REG_MMAP_SIZE || offset != 0) {
        fprintf(stderr, "%s: UIO map0 does not match the IP configuration.\n", dev);
        return 0;
    }

    return 1;
}

/* 3. Mở UIO và ánh xạ vùng địa chỉ IP vào không gian người dùng.
 * Trả về 1 khi thành công, -1 khi lỗi (giữ tương thích với code cũ).
 */
static int fpga_open(void)
{
    if (MY_IP_info.pio_32_mmap != NULL)
        return 1;

    DIR *dir = opendir(UIO_SYSFS);
    if (dir == NULL) {
        perror("opendir UIO");
        return -1;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strncmp(entry->d_name, "uio", 3) != 0 ||
            !is_target_dev(entry->d_name))
            continue;

        char path[512];
        snprintf(path, sizeof(path), "/dev/%s", entry->d_name);

        int fd = open(path, O_RDWR | O_SYNC);
        if (fd < 0) {
            perror("open UIO");
            closedir(dir);
            return -1;
        }

        /* Offset 0 của mmap() chọn map0 của UIO, không phải Base Address.
         * Chỉ đọc/ghi các Register Offset được định nghĩa trong từng IP.
         */
        void *mapped = mmap(NULL, REG_MMAP_SIZE,
                            PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (mapped == MAP_FAILED) {
            perror("mmap UIO");
            close(fd);
            closedir(dir);
            return -1;
        }

        close(fd);      // Vùng mmap vẫn tồn tại cho đến khi gọi munmap().
        closedir(dir);

        MY_IP_info.reg_phys = MY_IP_BASE_PHYS;
        MY_IP_info.pio_32_mmap = (volatile U32 *)mapped;
        return 1;
    }

    closedir(dir);
    fprintf(stderr, "UIO device MY_IP with the expected address was not found.\n");
    return -1;
}

/* 4. Giải phóng vùng ánh xạ khi không còn sử dụng FPGA. */
static void fpga_close(void)
{
    if (MY_IP_info.pio_32_mmap == NULL)
        return;

    if (munmap((void *)MY_IP_info.pio_32_mmap, REG_MMAP_SIZE) != 0) {
        perror("munmap UIO");
        return;
    }

    MY_IP_info.pio_32_mmap = NULL;
    MY_IP_info.reg_phys = 0;
}
