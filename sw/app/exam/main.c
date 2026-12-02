/* exam 示例: 秒表。S0 开始/暂停, S1 清零; 开关控制 LED; 数码管显示 0.01 秒 */
#include "exam.h"

int main(void)
{
    exam_init();
    uart_puts(CONSOLE_UART, "exam ready\r\n");
    uint32_t last = 0, t = 0; /* t 是百分之一秒 */
    int run = 0;
    for (;;) {
        key_update();
        if (key_pressed(KEY_S0))
            run = !run;
        if (key_pressed(KEY_S1))
            t = 0;
        if (run && every(&last, 10))
            t++;
        if (!run)
            last = millis(); /* 暂停时不攒时间 */
        seg_dec0(t);
        seg_dp(1 << 2); /* 小数点在右数第 3 个管: 秒.百分秒 */
        leds(sw_all());
        /* 调试打印示例: uart_dec(t); uart_puts("\r\n"); (放在循环里会刷屏, 只在变化时打) */
    }
}
