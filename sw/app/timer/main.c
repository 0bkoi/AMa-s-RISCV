/* 题目二: 多功能计时器 */
#include "exam.h"

int get_mode(void)
{
    return (sw(1) << 1) | sw(0);
}
void toggle_led(int n)
{
    int stat = 1 - io_read(PIN_LD2_0);  // 这里n不是led的实际针脚枚举! 去看exam.h
    led(n, stat);
}

void set_all_pin(int state){
    for (int i = 0; i < 16; i++) {
        led(i, state);
    }
}


task_t stream_co = {0};
void stream(task_t* c) {
    CO_BEGIN(c);
    static uint16_t mask3 = 1;
    mask3 = mask3 << 1;
    if (mask3 == 0) {
        mask3 = 1;
    }
    leds(mask3);
    CO_WAIT_MS(c, 200);
    CO_END(c);
}

task_t blink_co = {0};
void blink(task_t* c, int* cnt){
    CO_BEGIN(c);
    leds(0xFFFF);
    CO_WAIT_MS(c, 250);
    leds(0);
    CO_WAIT_MS(c, 250);
    (*cnt)++;
    CO_END(c);
}

int main(void)
{
    exam_init();
    int mark = 0;
    seg_enable(0b10001111);
    int last_mode =  -1;

    tm_t timer0 = {0};
    tm_t timer1 = {0};

    for (;;) {
        key_update();


        int mode = get_mode();
        // mode0
        if (mode != last_mode) {
            set_all_pin(0);
            seg_dp(0);
        }


        // mode0 key logic end


        switch (mode){
            case (0): {
                static int scan;
                // key interpret
                if (key_pressed(KEY_S0))
                    tm_toggle(&timer0);
                if (!timer0.run && key_pressed(KEY_S1)) {
                    tm_reset(&timer0);
                }
                if (timer0.run && key_pressed(KEY_S2)) {
                    mark = millis();
                    scan = 0;
                }
                if ((millis() - mark) >= 2000) {
                    scan = 1;
                }
                // if (timer0.run && (tm_ms(&timer0) / 10 % 100 == 0 || tm_ms(&timer0) / 10 % 100 == 50)) {
                //    toggle_led(0);
                //}
                // 这种写法是错误的: 1百分秒内有多个循环执行, 0 和 50时不停翻转, 不可预料. 期望边缘翻转.
                led(0, (tm_ms(&timer0) / 500) % 2 == 0);


                //disp
                if (scan) {
                    seg_dec0(mode * 10000000 + tm_ms(&timer0) / 10);
                    seg_dp(0b100); // 注意b是二进制, 核对一下是x还是b
                }
                break;
            }
            case (1): {
                static int left, blink_cnt;
                left = 99 - tm_ms(&timer1) / 1000;
                if (key_pressed(KEY_S0)) tm_toggle(&timer1);
                if (left != 0 && key_repeat(KEY_S4, 500, 100) && left >=1) tm_set(&timer1, tm_ms(&timer1) + 1000);
                if (left != 0 && key_repeat(KEY_S3, 500, 100) && left < 99) tm_set(&timer1, tm_ms(&timer1) - 1000);
                seg_dec0(mode* 10000000 + left);
                // 放在后面, 这样可以显示到0
                if (left <= 0) {
                    left = 0;
                    tm_pause(&timer1);
                }
                if (left == 0 && blink_cnt < 6) {
                   blink(&blink_co, &blink_cnt);
                }

                if (left == 0 && key_pressed(KEY_S0)) {
                    tm_reset(&timer1);
                    tm_start(&timer1);
                    blink_cnt = 0;
                }
                break;
            }
            case (2): {
                static int cnt;
                if (key_repeat(KEY_S0, 500, 100)) {
                    if (cnt < 9999) cnt++;
                }
                if (key_repeat(KEY_S1, 500, 100)) {
                    if (cnt != 0) cnt--;
                }
                if (key_pressed(KEY_S2)) cnt = 0;
                if (sw(2)) seg_hex0((uint32_t) mode << 28 | cnt);
                else seg_dec0(cnt + mode * 10000000);
                int mask = ((cnt & 0xFF) << 8) | ((cnt & 0xFF00) >> 8);
                leds(mask); // leds似乎是每次调用以后, mask内的亮, 其他的熄灭
                break;
            }
            case (3): {
                seg_hex((uint32_t) mode << 28 | sw_all());
                stream(&stream_co);
                break;
            }
            default:
        }
        last_mode = mode;
        }

}
