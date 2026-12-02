/* exam.h: 考试用的简单接口 (EGO1)。只要 #include "exam.h", 再在 main 开头调一次 exam_init()。
 *
 *   LED       led(n, v)  leds(mask)            n = 0..15, mask 低位对应 led 0
 *   开关      sw(n)  sw_all()                  n = 0..15, 拨上 = 1
 *   按键      key_update() 每轮循环调一次, 然后 key_pressed(KEY_S0) / key_down(KEY_S0)
 *   数码管    seg_dec(n) seg_dec0(n) seg_hex(n) seg_hex0(n) seg_dp(mask) seg_enable(mask) seg_raw(lo, hi)
 *             写一次就一直显示, 扫描由硬件完成, 不阻塞
 *   时间      millis()  delay_ms(n)  every(&last, ms)
 *   串口      uart_puts("文字\r\n")  uart_dec(n)  uart_hex(n)  uart_bin(n)   (115200, exam_init 里已打开)
 *             uart_puts 只能发文字, 不能像 printf 那样带 %d; 打印数字用 uart_dec 等
 */
#ifndef EXAM_H
#define EXAM_H

#include <stdint.h>
#include "bsp.h"
#include "io.h"
#include "uart.h"

/* ---------------- LED 和开关: 编号 0..15 ---------------- */
static const uint8_t exam_led_pin[16] = {PIN_LD2_0, PIN_LD2_1, PIN_LD2_2, PIN_LD2_3, PIN_LD2_4, PIN_LD2_5,
    PIN_LD2_6, PIN_LD2_7, PIN_LD1_0, PIN_LD1_1, PIN_LD1_2, PIN_LD1_3, PIN_LD1_4, PIN_LD1_5, PIN_LD1_6, PIN_LD1_7};
static const uint8_t exam_sw_pin[16] = {PIN_SW0, PIN_SW1, PIN_SW2, PIN_SW3, PIN_SW4, PIN_SW5, PIN_SW6, PIN_SW7,
    PIN_DIP0, PIN_DIP1, PIN_DIP2, PIN_DIP3, PIN_DIP4, PIN_DIP5, PIN_DIP6, PIN_DIP7};

static inline void led(int n, int on) { io_write(exam_led_pin[n], on); }
static inline void leds(uint32_t mask)
{
    for (int i = 0; i < 16; i++)
        io_write(exam_led_pin[i], (mask >> i) & 1);
}
static inline int sw(int n) { return io_read(exam_sw_pin[n]); }
static inline uint32_t sw_all(void)
{
    uint32_t v = 0;
    for (int i = 0; i < 16; i++)
        v |= (uint32_t)io_read(exam_sw_pin[i]) << i;
    return v;
}

/* ---------------- 时间 ---------------- */
/* 自上电的毫秒数。至少每 80 秒调一次 (主循环里自然会调, 不要在里面长时间 delay) */
static inline uint32_t millis(void)
{
    static uint32_t last, rem, ms;
    uint32_t now = bsp_cycles();
    rem += now - last;
    last = now;
    while (rem >= DELAY_CYCLES_PER_MS) {
        rem -= DELAY_CYCLES_PER_MS;
        ms++;
    }
    return ms;
}
/* 每隔 period 毫秒返回 1 次: static uint32_t t; if (every(&t, 100)) {...} */
static inline int every(uint32_t *last, uint32_t period)
{
    uint32_t now = millis();
    if (now - *last >= period) {
        *last += period;
        return 1;
    }
    return 0;
}

/* ---------------- 按键 S0~S4: 消抖 20 ms ---------------- */
enum { KEY_S0, KEY_S1, KEY_S2, KEY_S3, KEY_S4, KEY_N };
static uint8_t exam_key_now[KEY_N], exam_key_cnt[KEY_N], exam_key_edge[KEY_N];

static inline void key_update(void)
{
    static uint32_t last;
    for (int i = 0; i < KEY_N; i++)
        exam_key_edge[i] = 0; /* 按下沿只在发现它的那一轮为 1 */
    if (millis() - last < 5)
        return;
    last = millis();
    for (int i = 0; i < KEY_N; i++) {
        int r = io_read(PIN_S0 + i);
        if (r == exam_key_now[i])
            exam_key_cnt[i] = 0;
        else if (++exam_key_cnt[i] >= 4) {
            exam_key_now[i] = r;
            exam_key_cnt[i] = 0;
            if (r)
                exam_key_edge[i] = 1;
        }
    }
}
static inline int key_pressed(int k) { return exam_key_edge[k]; } /* 刚按下的那一轮 */
static inline int key_down(int k) { return exam_key_now[k]; }     /* 正按着 */

/* ---------------- 数码管 (8 位, 左边是高位) ---------------- */
static inline void seg_dec(uint32_t n) /* 十进制, 0..99999999, 前面的 0 不显示 */
{
    SEG7->DATA = n;
    SEG7->CTRL = SEG7_CTRL_DEC | SEG7_CTRL_BLANK;
}
static inline void seg_dec0(uint32_t n) /* 十进制, 前面补 0 */
{
    SEG7->DATA = n;
    SEG7->CTRL = SEG7_CTRL_DEC;
}
static inline void seg_hex(uint32_t n) /* 十六进制, 前面的 0 不显示: 0x1F 显示 "1F" */
{
    SEG7->DATA = n;
    SEG7->CTRL = SEG7_CTRL_BLANK;
}
static inline void seg_hex0(uint32_t n) /* 十六进制, 前面补 0: 0x1F 显示 "0000001F" */
{
    SEG7->DATA = n;
    SEG7->CTRL = 0;
}
static inline void seg_dp(uint32_t mask) { SEG7->DP = mask; }         /* bit0 = 最右边的小数点 */
static inline void seg_enable(uint32_t mask) { SEG7->EN = mask; }     /* 0 的管熄灭, 0xFF 全亮 */
static inline void seg_raw(uint32_t lo, uint32_t hi)                  /* 自己给段码 {a,b,c,d,e,f,g,dp} */
{
    SEG7->RAW_L = lo; /* byte0 = 最右边 */
    SEG7->RAW_H = hi;
    SEG7->CTRL = SEG7_CTRL_RAW;
}

/* ---------------- 串口调试输出 (没有 printf) ---------------- */
static inline void exam_puts(const char *s) { uart_puts(CONSOLE_UART, s); }
static inline void uart_dec(uint32_t n) /* 十进制, 如 uart_dec(37); */
{
    char buf[11];
    int i = 0;
    do {
        buf[i++] = '0' + n % 10;
        n /= 10;
    } while (n);
    while (i)
        uart_putc(CONSOLE_UART, buf[--i]);
}
static inline void uart_hex(uint32_t n) /* 十六进制 8 位 */
{
    for (int i = 28; i >= 0; i -= 4)
        uart_putc(CONSOLE_UART, "0123456789ABCDEF"[(n >> i) & 15]);
}
static inline void uart_bin(uint32_t n) /* 二进制 16 位 */
{
    for (int i = 15; i >= 0; i--)
        uart_putc(CONSOLE_UART, '0' + ((n >> i) & 1));
}

/* ---------------- 初始化 ---------------- */
static inline void exam_init(void)
{
    uart_init(CONSOLE_UART, SYSCLK_HZ, 115200);
    for (int i = 0; i < 16; i++) {
        io_dir(exam_led_pin[i], IO_OUTPUT);
        io_dir(exam_sw_pin[i], IO_INPUT);
    }
    for (int i = 0; i < KEY_N; i++)
        io_dir(PIN_S0 + i, IO_INPUT);
    leds(0); /* 上一个程序留下的灯先熄掉 */
    seg_enable(0xFF);
    seg_dp(0);
    seg_dec0(0);
}

#endif
