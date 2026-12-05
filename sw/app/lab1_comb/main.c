/* 实验一 组合单元电路 (C 版)
 *
 * 用 DIP 开关 (DIP2 DIP1 DIP0) 选电路, 数码管最左边一位显示电路号 0~5:
 *   0  3-8 译码器      输入 SW2~SW0 = x          LED0~7 只亮第 x 个;          数码管最右边显示 x
 *   1  8-3 优先编码器  输入 SW7~SW0             数码管显示最高的那个 1 在第几位;  LED15 = valid (至少有一个 1)
 *   2  七段显示译码器  输入 SW3~SW0             数码管最右边显示 0~F
 *   3  1 位全加器      A = SW0, B = SW1, Cin = SW2    LED0 = 和 S, LED1 = 进位 Cout
 *   4  4 选 1 选择器   数据 SW3~SW0, 选择 SW5 SW4      LED0 = 被选中的那一位
 *   5  2 位比较器      A = SW1 SW0, B = SW3 SW2       LED0 = A>B, LED1 = A=B, LED2 = A<B
 *
 * 组合电路的特点: 输出只由"现在的输入"决定。所以主循环里每一圈都是: 读开关 -> 算 -> 输出。
 */
#include "exam.h"

int main(void)
{
    exam_init();
    for (;;) {
        uint32_t s = sw_all() & 0xFF;     /* SW7~SW0 当作一个 8 位数, SW0 是最低位 */
        int mode = (sw_all() >> 8) & 7;   /* DIP2~DIP0 (开关 10~8) */
        uint32_t show = 0;                /* 数码管右边要显示的值 */
        uint32_t out = 0;                 /* 16 个 LED, bit0 = LED0 */

        if (mode == 0) {                  /* 3-8 译码: 输入是几, 就只有第几个输出为 1 (独热码) */
            int x = s & 7;
            out = 1u << x;
            show = x;
        } else if (mode == 1) {           /* 8-3 优先编码: 从最高位 (D7) 往下找第一个 1 */
            int y = 0;
            for (int i = 7; i >= 0; i--) {
                if ((s >> i) & 1) {
                    y = i;
                    break;
                }
            }
            show = y;
            if (s != 0)
                out = 1u << 15;           /* valid: 区分 "D0 有效" 和 "全是 0" (两种编码都是 0) */
        } else if (mode == 2) {           /* 七段译码: 硬件已经会把 0~F 变成段码, 直接显示 */
            show = s & 0xF;
        } else if (mode == 3) {           /* 全加器: S = A^B^Cin, Cout = AB + ACin + BCin */
            int a = sw(0), b = sw(1), c = sw(2);
            int sum = a ^ b ^ c;
            int cout = (a & b) | (a & c) | (b & c);
            out = sum | (cout << 1);
            show = sum + 2 * cout;        /* 也就是 a + b + c */
        } else if (mode == 4) {           /* 4 选 1: 选择信号是几, 输出就等于第几路数据 */
            int sel = (s >> 4) & 3;
            out = (s >> sel) & 1;
            show = sel;
        } else if (mode == 5) {           /* 2 位比较器 */
            int a = s & 3, b = (s >> 2) & 3;
            if (a > b)
                out = 1;
            else if (a == b)
                out = 2;
            else
                out = 4;
        }

        leds(out);
        seg_hex0(((uint32_t)mode << 28) | show);  /* 最左一位 = 电路号, 最右一位 = 结果 */
        seg_enable(0x81);                         /* 只亮最左和最右两个管 */
    }
}
