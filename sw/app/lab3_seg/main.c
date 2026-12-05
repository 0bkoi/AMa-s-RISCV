/* 实验三 动态显示电路 (C 版)
 *
 *   开机显示 12345678
 *   SW0 = 1  闪烁: 亮 1.34 s, 灭 1.34 s
 *   SW1 = 1  循环左移: 每 1.34 s 整体左移一位, 移出去的最左一位回到最右边
 *   S0       回到 12345678
 *   SW2 = 1  改为显示开关的值: 左边 2 位是 DIP (十六进制), 右边 2 位是 SW7~SW0
 *
 * 动态扫描 (轮流点亮 8 个管, 每个管 1 ms) 由硬件 seg7 外设完成, C 只要把"要显示的内容"写进去。
 * 每 4 位二进制管一个数码管 (十六进制写法 0x12345678 正好就是 8 个数字), 所以:
 *   循环左移一位 = 整个数循环左移 4 位:  (num << 4) | (num >> 28)
 */
#include "exam.h"

int main(void)
{
    exam_init();
    uint32_t num = 0x12345678;
    static uint32_t t_shift;

    for (;;) {
        key_update();
        if (key_pressed(KEY_S0))
            num = 0x12345678;
        if (sw(1) && every(&t_shift, 1340))
            num = (num << 4) | (num >> 28);

        if (sw(2))
            seg_hex0(sw_all());           /* 16 个开关, 十六进制 4 位 */
        else
            seg_hex0(num);

        if (sw(0) && phase(0, 1340))      /* phase: 每 1.34 s 在 0 和 1 之间翻 */
            seg_enable(0x00);             /* 灭 */
        else
            seg_enable(sw(2) ? 0x0F : 0xFF);
    }
}
