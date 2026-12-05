/* exam.h: 考试用的简单接口 (EGO1)。只要 #include "exam.h", 再在 main 开头调一次 exam_init()。
 *
 *   LED       led(n, v)  leds(mask)            n = 0..15, mask 低位对应 led 0
 *   开关      sw(n)  sw_all()                  n = 0..15, 拨上 = 1
 *   按键      key_update() 每轮循环调一次, 然后 key_pressed(KEY_S0) / key_down(KEY_S0)
 *             key_repeat(KEY_S3, 500, 100)  按下返回 1, 按住 500 ms 后每 100 ms 再返回 1
 *   数码管    seg_dec(n) seg_dec0(n) seg_hex(n) seg_hex0(n) seg_dp(mask) seg_enable(mask) seg_raw(lo, hi)
 *             写一次就一直显示, 扫描由硬件完成, 不阻塞
 *   时间      millis()  delay_ms(n)  every(&last, ms)  phase(start, ms)  changed(&last, v)
 *   秒表      tm_t t; tm_start tm_pause tm_toggle tm_reset tm_set tm_ms     (详见 小工具 一节)
 *   协程      task_t + CO_BEGIN / CO_WAIT_MS / CO_WAIT_UNTIL / CO_END      (详见 小工具 一节)
 *   LED       另有 led_toggle(n)  led_get(n)
 *   复位      soft_reset()  程序从头重新跑 (板上 S6 也是复位, 约 0.2 s 后重新运行程序)
 *   DAC       dac(v)  v = 0..255 输出到 J2 (DAC0832, 要带 DAC 的 SoC 位流)
 *   串口      exam_puts("文字\r\n")  uart_dec(n)  uart_hex(n)  uart_bin(n)   (115200, exam_init 里已打开)
 *             exam_puts 只能发文字, 不能像 printf 那样带 %d; 打印数字用 uart_dec 等
 */
#ifndef EXAM_H
#define EXAM_H

#include <stdint.h>
#include "bsp.h"
#include "io.h"
#include "uart.h"

/* ---------------- 编译器要用的 memset / memcpy ----------------
 * 没有 C 库 (-nostdlib)。像 int a[16] = {0}; 这样的写法编译器会自动调用 memset,
 * 不给出来就会链接报错 undefined reference to `memset'。weak: 多个 .c 都包含也不冲突。 */
#define EXAM_LIBC __attribute__((weak, optimize("no-tree-loop-distribute-patterns")))
EXAM_LIBC void *memset(void *d, int c, unsigned int n)
{
    unsigned char *p = d;
    while (n--)
        *p++ = (unsigned char)c;
    return d;
}
EXAM_LIBC void *memcpy(void *d, const void *s, unsigned int n)
{
    unsigned char *p = d;
    const unsigned char *q = s;
    while (n--)
        *p++ = *q++;
    return d;
}
EXAM_LIBC void *memmove(void *d, const void *s, unsigned int n)
{
    unsigned char *p = d;
    const unsigned char *q = s;
    if (p < q)
        while (n--)
            *p++ = *q++;
    else
        while (n--)
            p[n] = q[n];
    return d;
}

/* ---------------- LED 和开关: 编号 0..15 ---------------- */
static const uint8_t exam_led_pin[16] = {PIN_LD2_0, PIN_LD2_1, PIN_LD2_2, PIN_LD2_3, PIN_LD2_4, PIN_LD2_5,
    PIN_LD2_6, PIN_LD2_7, PIN_LD1_0, PIN_LD1_1, PIN_LD1_2, PIN_LD1_3, PIN_LD1_4, PIN_LD1_5, PIN_LD1_6, PIN_LD1_7};
static const uint8_t exam_sw_pin[16] = {PIN_SW0, PIN_SW1, PIN_SW2, PIN_SW3, PIN_SW4, PIN_SW5, PIN_SW6, PIN_SW7,
    PIN_DIP0, PIN_DIP1, PIN_DIP2, PIN_DIP3, PIN_DIP4, PIN_DIP5, PIN_DIP6, PIN_DIP7};

static uint32_t exam_led_mask; /* 记着每个灯现在是亮还是灭, led_toggle 要用 */
static inline void led(int n, int on)
{
    exam_led_mask = (exam_led_mask & ~(1u << n)) | ((uint32_t)(on != 0) << n);
    io_write(exam_led_pin[n], on);
}
static inline void leds(uint32_t mask)
{
    exam_led_mask = mask & 0xFFFF;
    for (int i = 0; i < 16; i++)
        io_write(exam_led_pin[i], (mask >> i) & 1);
}
static inline int led_get(int n) { return (exam_led_mask >> n) & 1; }
static inline void led_toggle(int n) { led(n, !led_get(n)); }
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

/*EXAM_HELPERS_BEGIN*/
/* ---------------- 小工具 ---------------- */
/* 值变了返回 1: static int last = -1; if (changed(&last, mode)) { 刚切到新模式 } */
static inline int changed(int *last, int v)
{
    if (*last == v)
        return 0;
    *last = v;
    return 1;
}
/* 从 start 时刻起每 ms 毫秒翻一次: 前 ms 毫秒是 0, 接着 1, 0, 1 ... 用来闪烁 */
static inline int phase(uint32_t start, uint32_t ms) { return ((millis() - start) / ms) & 1; }

/* ---------------- 秒表对象 tm_t: 用"累计毫秒"算时间, 没有补拍问题 ----------------
 *   tm_t t = {0};            tm_start(&t)  tm_pause(&t)  tm_toggle(&t)  tm_reset(&t)
 *   tm_ms(&t)  已走过的毫秒   tm_set(&t, ms) 把已走时间改成 ms (走着也行)   t.run 是否在走
 *   秒表 0.01 s 显示: tm_ms(&t) / 10;    倒计时剩余: 24000 - tm_ms(&t)  (到 0 以后自己判断) */
typedef struct {
    uint32_t acc, t0;
    uint8_t run;
} tm_t;
static inline uint32_t tm_ms(const tm_t *t) { return t->acc + (t->run ? millis() - t->t0 : 0); }
static inline void tm_start(tm_t *t)
{
    if (!t->run) {
        t->t0 = millis();
        t->run = 1;
    }
}
static inline void tm_pause(tm_t *t)
{
    if (t->run) {
        t->acc += millis() - t->t0;
        t->run = 0;
    }
}
static inline void tm_toggle(tm_t *t)
{
    if (t->run)
        tm_pause(t);
    else
        tm_start(t);
}
static inline void tm_reset(tm_t *t)
{
    t->acc = 0;
    t->run = 0;
}
static inline void tm_set(tm_t *t, uint32_t ms)
{
    t->acc = ms;
    t->t0 = millis();
}

/* ---------------- 协程宏: 把"做一步, 等一会, 再做一步"写成顺序代码 ----------------
 * 任务是一个函数, 主循环里每圈调一次; WAIT 不会卡住, 只是这圈先退出, 下圈回来接着往下。
 *
 *   task_t flash_co;                              // 放在 main 里或全局, 初值 {0}
 *   void flash(task_t *c) {
 *       CO_BEGIN(c);
 *       leds(0xFFFF);  CO_WAIT_MS(c, 250);
 *       leds(0);       CO_WAIT_MS(c, 250);
 *       CO_END(c);                                // 走到这里后回到开头, 下圈重新开始
 *   }
 *   主循环: flash(&flash_co);      想让它从头来: task_reset(&flash_co);
 *
 * 规则: 1) 任务里要保存的变量不能是普通局部变量, 要放到函数外面或写成 static
 *       2) 不要在两个 WAIT 之间包 switch;  同一行不要写两个 WAIT
 *       3) 只跑一次的任务: 自己加一个 done 标志, 或不调用它 */
typedef struct {
    uint16_t pc;
    uint32_t t;
} task_t;
#define CO_BEGIN(c) switch ((c)->pc) { case 0:;
#define CO_WAIT_UNTIL(c, cond)    \
    do {                          \
        (c)->pc = __LINE__;       \
        __attribute__((fallthrough)); \
        case __LINE__:            \
            if (!(cond))          \
                return;           \
    } while (0)
#define CO_WAIT_MS(c, ms)                     \
    do {                                      \
        (c)->t = millis();                    \
        (c)->pc = __LINE__;                   \
        __attribute__((fallthrough));         \
        case __LINE__:                        \
            if (millis() - (c)->t < (ms))     \
                return;                       \
    } while (0)
#define CO_END(c) } (c)->pc = 0
static inline void task_reset(task_t *c) { c->pc = 0; }
/*EXAM_HELPERS_END*/

/* ---------------- 按键 S0~S4: 消抖 20 ms ---------------- */
enum { KEY_S0, KEY_S1, KEY_S2, KEY_S3, KEY_S4, KEY_N };
static uint8_t exam_key_now[KEY_N], exam_key_cnt[KEY_N], exam_key_edge[KEY_N];
static uint32_t exam_key_t[KEY_N]; /* 每个键最近一次按下的时刻 (毫秒), key_repeat 用 */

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
            if (r) {
                exam_key_edge[i] = 1;
                exam_key_t[i] = last;
            }
        }
    }
}
static inline int key_pressed(int k) { return exam_key_edge[k]; } /* 刚按下的那一轮 */
static inline int key_down(int k) { return exam_key_now[k]; }     /* 正按着 */

/* 按键连发: 按下那一刻返回 1; 按住满 first 毫秒后, 每 period 毫秒再返回 1。
 * 用法: if (key_repeat(KEY_S3, 500, 100)) n++;   每轮循环对同一个键只调一次 */
static inline int key_repeat(int k, uint32_t first, uint32_t period)
{
    static uint32_t next[KEY_N], seen[KEY_N];
    uint32_t now = millis();
    if (key_pressed(k)) {
        seen[k] = exam_key_t[k];
        next[k] = now + first;
        return 1;
    }
    if (!key_down(k))
        return 0;
    if (seen[k] != exam_key_t[k]) { /* 按下那一轮没调到 (比如被 && 跳过了): 从按下时刻算, 不补发 */
        seen[k] = exam_key_t[k];
        next[k] = exam_key_t[k] + first;
    }
    if ((int32_t)(now - next[k]) >= 0) {
        next[k] = now + period; /* 不追赶: 隔了很久没调用也只返回一次 */
        return 1;
    }
    return 0;
}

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

/* 软复位: 程序从头重新跑 (变量回到初值, 外设由 exam_init 重新设置), 效果和按 S6 差不多但不等 bootloader。
 * 用法: if (key_pressed(KEY_S4)) soft_reset(); */
static inline void soft_reset(void)
{
    __asm__ volatile("jalr zero, zero, 0" ::: "memory");
    __builtin_unreachable();
}

/* ---------------- DAC0832 (8 位 D/A, 输出在 J2) ----------------
 * dac(v)   v = 0..255, 马上输出 0832 直通方式 (exam_init 里已设好控制线)。0832 建立时间约 1 us。
 * 只有带 DAC 的 SoC 位流 (2026-12-05 以后的 soc\ego1_soc.bit) 才接了这些引脚; 旧位流上调用不出错, 只是没输出。 */
#define DAC_SHIFT (PIN_DAC_D0 - 64) /* DAC_D0..D7 是 GPIO 第 2 个字里连续的 8 位 */
static inline void dac(uint32_t v)
{
    uint32_t o = IO_MATRIX->OUT[2] & ~(0xFFUL << DAC_SHIFT);
    IO_MATRIX->OUT[2] = o | ((v & 0xFFUL) << DAC_SHIFT); /* 一次写入, 8 根线同时变 */
}

/* ---------------- 初始化 ---------------- */
static inline void exam_init(void)
{
    /* DAC0832 直通: ILE = 1, CS# WR1# WR2# XFER# = 0, 两级锁存一直打开 */
    io_write(PIN_DAC_ILE, 1);
    io_write(PIN_DAC_CS_N, 0);
    io_write(PIN_DAC_WR1_N, 0);
    io_write(PIN_DAC_WR2_N, 0);
    io_write(PIN_DAC_XFER_N, 0);
    dac(0);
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
