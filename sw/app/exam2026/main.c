/* 2026-12-05 电创B 期末上机考试, 在考场 Win7 上用 ama-lite 写的原样程序 (从 U 盘拷回)。
 * S3: a 加 1, S0: b 加 1 (0~9 循环, 长按连加); 数码管显示 a - b 和结果;
 * S4: 显示 c = a - b (结果为负时不更新, 16 个 LED 全亮); S1: 全部清零。
 */
/* Your program. See C说明.txt for the functions. Finished earlier work is in the done folder. */
#include "exam.h"

uint8_t soft_seg_decode(int n) {
	switch (n) {
		case (0): {
			return 0b11111100;
		}
		case (1): {
			return 0b01100000;
		}
		case (2): {
			return 0b11011010;
		}
		case (3): {
			return 0b11110010;
		}
		case (4): {
			return 0b01100110;
		}
		case (5): {
			return 0b10110110;
		}
		case (6): {
			return 0b10111110;
		}
		case (7): {
			return 0b11100000;
		}
		case (8): {
			return 0b11111110;
		}
		case (9): {
			return 0b11110110;
		}
		default:
			return 0b00000000;
	}
}

void disp(int a, int b, int c) {
	uint8_t da = soft_seg_decode(a);
	uint8_t db = soft_seg_decode(b);
	uint8_t dc = soft_seg_decode(c);
	uint8_t symbol = 0b0000010;
	uint32_t hi = (da << 24) | (symbol << 16) | (db << 8) | 0;
	uint32_t lo = (dc << 16) | 0;
	seg_raw(lo, hi);
}
	
	

int main(void)
{
    exam_init();
	int a = 0, b = 0;
	int c = 0;
	int invalid = 0;
	int mask = 0b11100100;
	int disp_c = 0;
    for (;;) {
        key_update();
        /* write here */
		c = a - b;
		if (c < 0) invalid = 1;
		else invalid = 0;
		
		if (key_repeat(KEY_S3, 500, 100)) {
			if (a < 9) a++;
			else a = 0;
		}
		if (key_repeat(KEY_S0, 500, 100)) {
			if (b < 9) b++;
			else b = 0;
		}
		
		if (invalid) {
			leds(0xFFFF);
		} else {
			leds(0x0);
		}
		
		
		if (key_pressed(KEY_S4) && !invalid) {
			disp_c = c;
		}
		if (key_pressed(KEY_S1)) {
			a = 0;
			b = 0;
			c = 0;
			disp_c = 0;
			invalid = 0;
		}
		
		disp(a, b, disp_c);
		seg_enable(mask);
	}
}