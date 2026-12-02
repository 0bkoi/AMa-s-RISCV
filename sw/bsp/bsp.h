/* 板级支持: 时钟、延时、引脚名 */
#ifndef BSP_H
#define BSP_H

#include <stdint.h>
#include "amarisc.h"

#include "ego1_pins.h"

#define SYSCLK_HZ 50000000UL /* EGO1: 100MHz 经 MMCM 变 50MHz, 见 boards/ego1/ego1_top.v */

/* 仿真时把毫秒换算出的周期数按比例缩小, 默认 1 (实机); 仿真构建用 -DSIM_CYCLE_DIV=1000 */
#ifndef SIM_CYCLE_DIV
#define SIM_CYCLE_DIV 1
#endif

#define DELAY_CYCLES_PER_MS (SYSCLK_HZ / 1000 / SIM_CYCLE_DIV)

#define CONSOLE_UART UART1

void delay_ms(uint32_t ms);
/* 自上电以来的时钟周期数 (32 位, 50MHz 下约 85 秒回绕, 用减法比较即可) */
uint32_t bsp_cycles(void);
/* 毫秒换算成周期数; 仿真构建 (SIM_CYCLE_DIV) 时同比例缩小。
 * 写成 static inline: rv32i 没有乘法指令, 编成普通函数时有的 clang 版本
 * 会调用 __mulsi3, 而 -nostdlib 下没有这个函数 (链接失败)。内联后参数是常量,
 * 编译时就算好了。 */
static inline uint32_t bsp_ms_to_cycles(uint32_t ms)
{
    return ms * DELAY_CYCLES_PER_MS;
}

#endif
