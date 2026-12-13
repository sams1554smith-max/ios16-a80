/*
 * a80-shim: Console driver for Qualcomm sdmmagpie
 * Uses UART at 0xA84000 (QUPv3 based)
 */
#include <stdint.h>
#include <stdarg.h>
#include "console.h"

/* UART registers (QUPv3-based BLSP UART) */
#define UART_BASE       0xA84000  /* BLSP1_UART2 - typically used for console */

#define UART_DM_EN            0x000
#define UART_DM_RX_FIFO       0x004
#define UART_DM_TX_FIFO       0x008
#define UART_DM_RX_TOTAL_SNAP 0x00C
#define UART_DM_TX_TOTAL_SNAP 0x010
#define UART_DM_RX_FIFO_SNAP  0x014
#define UART_DM_TX_FIFO_SNAP  0x018
#define UART_DM_RX_THRESHOLD  0x01C
#define UART_DM_TX_THRESHOLD  0x020
#define UART_DM_RX_WATERMARK  0x024
#define UART_DM_TX_WATERMARK  0x028
#define UART_DM_RX_IRQ_EN     0x02C
#define UART_DM_TX_IRQ_EN     0x030
#define UART_DM_RX_IRQ_STS    0x034
#define UART_DM_TX_IRQ_STS    0x038
#define UART_DM_RX_FIFO_STS   0x03C
#define UART_DM_TX_FIFO_STS   0x040
#define UART_DM_EN_STATUS     0x044

/* QUP config registers */
#define QUP_CONFIG        0x000
#define QUP_STATE         0x004
#define QUP_IO_MODES      0x008
#define QUP_SW_RESET      0x00C
#define QUP_OPERATIONAL   0x010
#define QUP_ERROR_FLAGS   0x014
#define QUP_ERROR_FLAGS_EN 0x018

static volatile uint32_t *uart = (volatile uint32_t *)UART_BASE;
static volatile uint32_t *qup = (volatile uint32_t *)(UART_BASE + 0x1000);

static void uart_write_reg(uint32_t reg, uint32_t val) {
    uart[reg / 4] = val;
}

static uint32_t uart_read_reg(uint32_t reg) {
    return uart[reg / 4];
}

static void qup_write_reg(uint32_t reg, uint32_t val) {
    qup[reg / 4] = val;
}

void console_init(void) {
    /* Reset QUP */
    qup_write_reg(QUP_SW_RESET, 1);
    for (volatile int i = 0; i < 1000; i++);
    qup_write_reg(QUP_SW_RESET, 0);

    /* Configure QUP for UART mode */
    qup_write_reg(QUP_CONFIG, 0x2);  /* UART mode */
    qup_write_reg(QUP_IO_MODES, 0x3);  /* Packed mode */
    qup_write_reg(QUP_OPERATIONAL, 1);

    /* Configure UART */
    uart_write_reg(UART_DM_EN, 0);  /* Disable first */

    /* Set baud rate to 115200 (assuming 19.2MHz clock) */
    /* For QUP UART, baud rate is set via QUP config */
    uart_write_reg(UART_DM_RX_FIFO, 0);
    uart_write_reg(UART_DM_TX_FIFO, 0);

    /* Enable UART */
    uart_write_reg(UART_DM_EN, 1);

    /* Wait for enable */
    for (volatile int i = 0; i < 1000; i++);
}

void console_putc(char c) {
    /* Wait for TX FIFO space */
    while (!(uart_read_reg(UART_DM_TX_FIFO_STS) & 0x1)) {
        /* FIFO full, wait */
    }

    /* Write character */
    uart_write_reg(UART_DM_TX_FIFO, c);

    /* If newline, also send CR */
    if (c == '\n') {
        while (!(uart_read_reg(UART_DM_TX_FIFO_STS) & 0x1));
        uart_write_reg(UART_DM_TX_FIFO, '\r');
    }
}

void console_puts(const char *s) {
    while (*s) {
        console_putc(*s++);
    }
}

void console_print_hex(uint64_t val) {
    char buf[18];
    buf[0] = '0';
    buf[1] = 'x';
    for (int i = 15; i >= 0; i--) {
        uint8_t nibble = (val >> (i * 4)) & 0xF;
        buf[16 - i] = nibble < 10 ? '0' + nibble : 'a' + nibble - 10;
    }
    buf[17] = '\0';
    console_puts(buf);
}

void console_print_dec(uint64_t val) {
    char buf[22];
    int i = 21;
    buf[i] = '\0';
    if (val == 0) {
        console_putc('0');
        return;
    }
    while (val > 0) {
        buf[--i] = '0' + (val % 10);
        val /= 10;
    }
    console_puts(&buf[i]);
}

void console_printf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    while (*fmt) {
        if (*fmt == '%') {
            fmt++;
            switch (*fmt) {
                case 's':
                    console_puts(va_arg(args, const char *));
                    break;
                case 'd':
                case 'u':
                    console_print_dec(va_arg(args, uint64_t));
                    break;
                case 'x':
                case 'p':
                    console_print_hex(va_arg(args, uint64_t));
                    break;
                case 'c':
                    console_putc(va_arg(args, int));
                    break;
                case '%':
                    console_putc('%');
                    break;
                default:
                    console_putc('%');
                    console_putc(*fmt);
                    break;
            }
        } else {
            console_putc(*fmt);
        }
        fmt++;
    }

    va_end(args);
}