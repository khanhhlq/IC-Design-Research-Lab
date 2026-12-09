/* LED_Control.c - Lab 01: ZC706 LED Control
 * Điều khiển 4 LED qua thanh ghi AXI4-Lite bằng Linux UIO.
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <time.h>

#include "common/FPGA_Driver.c"

/* 1. Cấu hình thanh ghi LED.
 * Base Address 0x40000000 được khai báo trong FPGA_Driver.c.
 * LED nằm tại slv_reg0, offset 0x00; địa chỉ vật lý = 0x40000000.
 * Chỉ 4 bit thấp của thanh ghi điều khiển 4 LED.
 */
#define LED_OFFSET      0x00u
#define LED_OFF         0x00u
#define LED_ON          0x0Fu
#define BLINK_MS        500L

/* 2. Ghi thanh ghi 32 bit đã được ánh xạ bởi mmap().
 * Offset tính theo byte; chia cho sizeof(U32) để lấy chỉ số thanh ghi.
 */
static void led_write(U32 value)
{
    MY_IP_info.pio_32_mmap[LED_OFFSET / sizeof(U32)] = value;
}

/* 3. Chế độ blink liên tục; Ctrl+C yêu cầu dừng vòng lặp.
 * Hàm xử lý tín hiệu chỉ đặt cờ, không truy cập phần cứng.
 */
static volatile sig_atomic_t running = 1;

static void stop_blink(int signal_number)
{
    (void)signal_number;
    running = 0;
}

static int led_blink(void)
{
    U32 value = LED_ON;
    int result = EXIT_SUCCESS;
    struct sigaction action = {0};
    action.sa_handler = stop_blink;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGINT, &action, NULL) == -1 ||
        sigaction(SIGTERM, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    printf("LED blink: %ld ms ON / %ld ms OFF. Press Ctrl+C to stop.\n",
           BLINK_MS, BLINK_MS);
    fflush(stdout);

    while (running) {
        led_write(value);

        /* Chờ 500 ms trước khi đảo trạng thái LED. */
        struct timespec delay = {
            .tv_sec = BLINK_MS / 1000,
            .tv_nsec = (BLINK_MS % 1000) * 1000000L
        };
        if (nanosleep(&delay, NULL) == -1 && errno != EINTR) {
            perror("nanosleep");
            result = EXIT_FAILURE;
            break;
        }

        value = (value == LED_ON) ? LED_OFF : LED_ON;
    }

    led_write(LED_OFF);  // Tắt LED khi thoát chế độ blink.
    puts("LED blink stopped. All LEDs OFF.");
    return result;
}

/* 4. Chọn chế độ và kiểm tra dữ liệu trước khi mở UIO. */
int main(int argc, char *argv[])
{
    int blink = 0;
    U32 value = LED_OFF;

    if (argc == 2 && strcmp(argv[1], "-b") == 0) {
        blink = 1;
    } else if (argc == 3 && strcmp(argv[1], "-n") == 0) {
        char *end;
        errno = 0;
        long number = strtol(argv[2], &end, 10);

        if (errno != 0 || end == argv[2] || *end != '\0' ||
            number < 0 || number > 15) {
            fprintf(stderr, "Error: LED value must be an integer from 0 to 15.\n");
            return EXIT_FAILURE;
        }
        value = (U32)number;
    } else {
        fprintf(stderr, "Usage: %s -n <0-15> | -b\n", argv[0]);
        return EXIT_FAILURE;
    }

    /* Mở UIO, ánh xạ Custom IP rồi thực hiện chế độ đã chọn. */
    if (fpga_open() != 1) {
        fprintf(stderr, "Failed to open FPGA device.\n");
        return EXIT_FAILURE;
    }

    int result = EXIT_SUCCESS;
    if (blink) {
        result = led_blink();
    } else {
        led_write(value);
        printf("Sent value %u (0x%02X) to FPGA.\n",
               (unsigned int)value, (unsigned int)value);
    }

    fpga_close();  // Giải phóng vùng mmap, không thay đổi LED ở chế độ -n.
    return result;
}
