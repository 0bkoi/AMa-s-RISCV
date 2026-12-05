/* 实验四 交通灯管理器 (C 版)
 *
 *   主干道和次干道交替放行: 绿 GREEN 秒 -> 黄 YELLOW 秒 (黄灯闪) -> 红; 红灯时长 = 对方的绿 + 黄
 *   LED5 LED4 LED3 = 主干道 红 黄 绿;  LED2 LED1 LED0 = 次干道 红 黄 绿
 *   数码管: 左边 2 位 = 主干道剩余秒数, 右边 2 位 = 次干道剩余秒数
 *   S0 = 请求: 绿灯期间按下, 当前绿灯在下一秒结束, 转黄灯
 *   SW0 = 复位: 拨上时回到初始状态 INI (全灭), 拨下后 1 秒开始
 *
 * 状态机写法: state 记住"现在在哪个状态", left 记住"这个状态还剩几秒";
 *   每秒一次: left 减 1, 减到 0 (或有请求) 就换到下一个状态, 并装入下一个状态的时长。
 */
#include "exam.h"

#define GREEN 10  /* 改时长只改这两行 */
#define YELLOW 5

enum { INI, S1, S2, S3, S4 };  /* S1 主绿次红  S2 主黄次红  S3 主红次绿  S4 主红次黄 */

int main(void)
{
    exam_init();
    int state = INI;
    int left = 1;              /* INI 停 1 秒 */
    int req = 0;               /* 有没有人按过请求键 */
    static uint32_t t;         /* 每秒节拍 */

    for (;;) {
        key_update();

        if (sw(0)) {           /* 复位: 一直拨着就一直停在 INI */
            state = INI;
            left = 1;
            req = 0;
            t = millis();      /* 从拨下那一刻重新数 1 秒 */
        }
        if (key_pressed(KEY_S0) && (state == S1 || state == S3))
            req = 1;

        if (!sw(0) && every(&t, 1000)) {   /* ---- 每秒一次 ---- */
            left--;
            if (left <= 0 || req) {        /* 时间到, 或者绿灯期间有请求: 换下一个状态 */
                req = 0;
                if (state == INI || state == S4) {
                    state = S1;
                    left = GREEN;
                } else if (state == S1) {
                    state = S2;
                    left = YELLOW;
                } else if (state == S2) {
                    state = S3;
                    left = GREEN;
                } else {                   /* S3 */
                    state = S4;
                    left = YELLOW;
                }
            }
        }

        /* ---- 显示: 只看 state 和 left ---- */
        int blink = phase(0, 500);         /* 黄灯闪: 每 0.5 s 翻一次 */
        uint32_t light = 0;                /* bit5..3 主 红黄绿, bit2..0 次 红黄绿 */
        int show_m = 0, show_s = 0;        /* 两个方向要显示的秒数 */
        if (state == S1) {
            light = 0x0C;                  /* 001 100: 主绿 次红 */
            show_m = left;
            show_s = left + YELLOW;        /* 次干道红灯还要等主干道的黄灯 */
        } else if (state == S2) {
            light = (blink ? 0x10 : 0) | 0x04;   /* 主黄(闪) 次红 */
            show_m = show_s = left;
        } else if (state == S3) {
            light = 0x21;                  /* 100 001: 主红 次绿 */
            show_m = left + YELLOW;
            show_s = left;
        } else if (state == S4) {
            light = 0x20 | (blink ? 0x02 : 0);   /* 主红 次黄(闪) */
            show_m = show_s = left;
        }
        leds(light);

        if (state == INI) {
            seg_enable(0x00);              /* INI 全灭 */
        } else {
            seg_dec0(show_m * 1000000 + show_s);   /* 主: 左边 2 位, 次: 右边 2 位 */
            seg_enable(0xC3);                      /* 1100 0011 */
        }
    }
}
