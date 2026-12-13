#ifndef A80_SHIM_CONSOLE_H
#define A80_SHIM_CONSOLE_H

void console_init(void);
void console_putc(char c);
void console_puts(const char *s);
void console_printf(const char *fmt, ...);
void console_print_hex(uint64_t val);
void console_print_dec(uint64_t val);

#endif