/* 练习: 引脚方向和上升沿计数 (限时 10 分钟)
 *
 * 接线: 用一根杜邦线把扩展口 J5 的 1 脚和 2 脚连在一起 (PIN_J5_1 -> PIN_J5_2)。
 *
 * (1) PIN_J5_1 设为输出, 输出 2 Hz 方波 (每 250 ms 翻转一次)
 * (2) PIN_J5_2 设为输入, 数它的上升沿个数
 * (3) 数码管显示上升沿数, 正常应该每秒加 2
 * (4) S0 清零
 *
 * 想知道速度上限: 把方波改成 20 kHz, 看计数会不会丢。
 *
 * 要用的: io_dir(引脚, IO_OUTPUT / IO_INPUT)  io_write(引脚, 值)  io_read(引脚)
 * 运行: 843192
 */
#include "exam.h"

task_t toggle_co = {0};

void toggle(task_t* c) {
    CO_BEGIN(c);
    io_write(PIN_J5_1, 1 - io_read(PIN_J5_1));
    CO_WAIT_MS(c, 1);
    CO_END(c);
}

int main(void)
{
    exam_init();
    io_dir(PIN_J5_1, IO_OUTPUT);
    io_dir(PIN_J5_2, IO_INPUT);
    int last = 0, cnt = 0;

    for (;;) {
        millis();
        key_update();
        toggle(&toggle_co);
        int this = io_read(PIN_J5_2);
        if (changed(&last, this)) cnt++;
        if (key_pressed(KEY_S0)) cnt = 0;
        seg_dec(cnt);


    }
}
