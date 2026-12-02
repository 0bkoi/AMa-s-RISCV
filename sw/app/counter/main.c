/* exam 示例: 秒表。S0 开始/暂停, S1 清零; 开关控制 LED; 数码管显示 0.01 秒 */
#include "exam.h"

int main(void)
{
    exam_init();
    int cnt = 0;

    for (;;) {
        key_update();
        if (key_pressed(KEY_S0)) {
            if (cnt == 99) cnt = 0;
            else cnt++;
        }
        if (key_pressed(KEY_S1)) {
            if (cnt !=0) cnt++;
        }
        if (sw(0)) seg_hex(cnt);
        else seg_dec(cnt);
        int mask = 0;
        if (cnt > 0 && cnt <= 16) {
            for (int i = 0; i < cnt; i++) {
                mask = mask | (1 << i);
            }
        } else if (cnt > 16) {
            mask = 0xFFFF;
        };
        mask = ((mask & 0xFF) << 8) | ((mask & 0xFF00) >> 8);
        leds(mask);
    }
}
