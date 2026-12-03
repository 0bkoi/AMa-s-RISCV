/* 2025 年电创B 考题: 篮球计时系统  (限时 40 分钟, 先别看 exam.h 的示例以外的东西)
 *
 * 本板约定: 开始/暂停 = S0, 重置 = S1, 到 0.0 点亮 LED0。学号后三位自己填到下面。
 *
 * (1) 数码管 24 秒倒计时, 最小位 0.1 秒        例: 24.0 / 9.7 / 0.0
 * (2) 复位(上电)后先显示学号后三位, 3 秒后显示 24.0 并待命 (不走)
 * (3) 倒计时到 0.0 时, 一个 LED 常亮
 * (4) 一个键实现 开始计时 / 暂停计时
 * (5) 按下重置键, 回到 24.0 并待命 (LED 熄灭)
 * (6) 暂停时判断: 剩余 < 14.0 s 则按开始后从 14.0 s 开始计时, 否则继续
 *
 * 运行: ./ama run basketball -b ego1
 */
#include "exam.h"

#define STUDENT_ID 426 /* 改成你的学号后三位 */


int main(void)
{
    exam_init();
    int hello = 1;
    tm_t timer = {0};
    tm_start(&timer);
    int remain, disp;
    for (;;) {
        if (hello) {
            if (tm_ms(&timer) >= 3000) {
                hello = 0;
                tm_pause(&timer);
                tm_reset(&timer);
            }
            seg_dec(STUDENT_ID);
            continue;
        }
        key_update();
        remain = 24 * 1000 - tm_ms(&timer);
        if (key_pressed(KEY_S0)) {
            if (remain == 0) {
                // do nothing
            }
            else if (timer.run) {
                tm_pause(&timer);
            } else {
                if (remain < 14 * 1000) {
                    tm_set(&timer, (24 - 14) * 1000);
                }
                tm_start(&timer);
            }
        }
        if (key_pressed(KEY_S1)) {
            led(0, 0);
            tm_reset(&timer);
        }

        if (remain < 0) {
            led(0, 1);
            tm_pause(&timer);
        }

        disp = remain / 100;

        seg_dp(0b10);
        seg_dec0(disp);
        // 为了处理剩余0.x秒时, 由于整体秒数以整数显示, 导致最高位熄灭
        if (disp / 100 < 1) {
            seg_enable(0b11);
        } else {
            seg_enable(0b111);
        }



    }

}
