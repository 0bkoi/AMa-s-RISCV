/* 实验二 时序单元电路 (C 版)
 *
 * 时序电路的特点: 有"状态" (C 里就是一直保留的变量), 状态只在"时钟来的那一刻"改变。
 * 这里每个电路的"时钟"是:  按键按下的那一刻 (key_pressed)  或  every() 定时到的那一刻。
 *
 *   D 触发器     时钟 = S0, D = SW0.    按 S0 的那一刻把 SW0 存进 q; 平时拨 SW0, q 不变。 q 显示在 LED15
 *   分频器       every(&t, 500) 就是把时间"分频"成每 500 ms 一次的节拍
 *   4 位计数器   每个节拍加 1, 0~15 循环.  显示在 LED11~8 和数码管最右一位 (十六进制)
 *   移位寄存器   时钟 = S1, 串行输入 = SW0.  每按一次 S1, 4 位往左挪一位, SW0 进最低位.  显示在 LED14~12
 *                (LED15 给 D 触发器了, 移位寄存器只显示低 3 位; 4 位全部见数码管左边第 2 位)
 *   流水灯       每 250 ms 走一步, LED0~7 一次亮一个; SW1 = 0 往左走, SW1 = 1 往右走
 */
#include "exam.h"

int main(void)
{
    exam_init();
    int q = 0;                 /* D 触发器的输出 */
    uint32_t cnt = 0;          /* 4 位计数器 */
    uint32_t shift = 0;        /* 4 位移位寄存器 */
    uint32_t run = 1;          /* 流水灯: 现在亮的那一个 (独热码) */
    static uint32_t t_cnt, t_run;

    for (;;) {
        key_update();

        if (key_pressed(KEY_S0))                  /* D 触发器: 只在"时钟沿"采样 */
            q = sw(0);

        if (every(&t_cnt, 500))                   /* 分频后的节拍 */
            cnt = (cnt + 1) & 0xF;                /* & 0xF: 只留 4 位, 15 + 1 回到 0 */

        if (key_pressed(KEY_S1))                  /* 移位寄存器 */
            shift = ((shift << 1) | sw(0)) & 0xF;

        if (every(&t_run, 250)) {                 /* 流水灯 = 循环移位 */
            if (sw(1) == 0)
                run = (run == 0x80) ? 0x01 : run << 1;
            else
                run = (run == 0x01) ? 0x80 : run >> 1;
        }

        leds(run | (cnt << 8) | ((shift & 7) << 12) | ((uint32_t)q << 15));
        /* 数码管: 最左 = q, 左边第 2 位 = 移位寄存器 (十六进制), 最右 = 计数器 */
        seg_hex0(((uint32_t)q << 28) | (shift << 24) | cnt);
        seg_enable(0xC1);
    }
}
