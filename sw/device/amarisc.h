/* AMa-s-RISCV 外设寄存器定义
 * 地址与 rtl/soc_top/soc_top.v 一致. */
#ifndef AMARISC_H
#define AMARISC_H

#include <stdint.h>

#define __I volatile const /* 只读 */
#define __O volatile       /* 只写 */
#define __IO volatile      /* 读写 */

/* ---------------- UART: 8N1, 接收 16 字节 FIFO ---------------- */
typedef struct {
    __IO uint32_t CTRL;   /* 0x00 bit0 发送使能, bit1 接收使能 */
    __IO uint32_t STATUS; /* 0x04 bit0 正在发送; bit1 接收 FIFO 非空 (写 0 取走一个字节) */
    __IO uint32_t BAUD;   /* 0x08 分频: 波特率 = clk / (BAUD + 1) */
    __O uint32_t TXDATA;  /* 0x0C 写入即开始发送 */
    __I uint32_t RXDATA;  /* 0x10 FIFO 里最早的字节 (空时是最后收到的) */
} UART_TypeDef;

#define UART_CTRL_TXEN (0x1UL << 0)
#define UART_CTRL_RXEN (0x1UL << 1)
#define UART_STATUS_TXBUSY (0x1UL << 0)
#define UART_STATUS_RXDONE (0x1UL << 1)

/* ---------------- GPIO 矩阵 ---------------- */
typedef struct {
    __IO uint32_t OUT[4];
    __O uint32_t OUT_W1TS[4];
    __O uint32_t OUT_W1TC[4];
    __IO uint32_t ENABLE[4];
    __O uint32_t ENABLE_W1TS[4];
    __O uint32_t ENABLE_W1TC[4];
    __I uint32_t IN[4];
    uint32_t reserved[100];
    __IO uint32_t FUNC_OUT_SEL[128];
    __IO uint32_t FUNC_IN_SEL[4]; /* 3 号保留 */
} IO_TypeDef;

#define IO_MATRIX ((IO_TypeDef *)0x40003000UL)

/* ---------------- 数码管 (8 位, 硬件扫描), 见 rtl/perips/seg7.v ---------------- */
typedef struct {
    __IO uint32_t DATA;  /* 0x00 每 4 位一个管, [3:0] 最右, [31:28] 最左 */
    __IO uint32_t DP;    /* 0x04 [7:0] 小数点, bit n 对应右数第 n 个管 */
    __IO uint32_t EN;    /* 0x08 [7:0] 哪些管亮, 复位后 0xFF */
    __IO uint32_t CTRL;  /* 0x0C bit0 RAW 直接给段码, bit1 DEC 硬件转十进制, bit2 BLANK 去前导 0 */
    __IO uint32_t RAW_L; /* 0x10 段码, 每字节一个管, byte0 最右 */
    __IO uint32_t RAW_H; /* 0x14 右数第 5 到第 8 个管 */
} SEG7_TypeDef;

#define SEG7_CTRL_RAW (0x1UL << 0)
#define SEG7_CTRL_DEC (0x1UL << 1)
#define SEG7_CTRL_BLANK (0x1UL << 2)

/* ---------------- 基址 ---------------- */
#define UART1_BASE 0x40001000UL
#define SEG7_BASE 0x40005000UL

#define UART1 ((UART_TypeDef *)UART1_BASE)
#define SEG7 ((SEG7_TypeDef *)SEG7_BASE)

#endif
