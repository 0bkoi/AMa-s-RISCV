#include "bsp.h"

#define HW_ID (*(volatile uint32_t *)0x40004000)
#define ROM_WE (*(volatile uint32_t *)0x40004004)
extern char _app_size[];
#define APP_SIZE ((uint32_t)_app_size)

static uint32_t cycles(void)
{
    uint32_t c;
    __asm__ volatile("csrr %0, cycle" : "=r"(c));
    return c;
}

static int receive(uint32_t timeout)
{
    uint32_t start = cycles();
    do {
        if (UART1->STATUS & UART_STATUS_RXDONE) {
            uint32_t c = UART1->RXDATA;
            UART1->STATUS = 0;
            return c;
        }
    } while (cycles() - start < timeout);
    return -1;
}

static void send(uint32_t c)
{
    while (UART1->STATUS & UART_STATUS_TXBUSY)
        ;
    UART1->TXDATA = c;
}

static void send_word(uint32_t word)
{
    for (unsigned i = 0; i < 4; i++, word >>= 8)
        send(word & 255);
}

static int receive_word(uint32_t *word)
{
    *word = 0;
    for (unsigned i = 0; i < 32; i += 8) {
        int c = receive(100 * DELAY_CYCLES_PER_MS);
        if (c < 0)
            return 0;
        *word |= (uint32_t)c << i;
    }
    return 1;
}

static void go(void)
{
    __asm__ volatile("jalr zero, zero, 0" ::: "memory");
    __builtin_unreachable();
}

void main(void)
{
    if (*(volatile uint32_t *)0) {
        // 已经有程序 (按了 S6 或下载前的复位): 等待的 0.2 s 里数码管全灭, 像普通复位
        SEG7->EN = 0;
    } else {
        // 没有程序 (刚上电): 显示 "HELLO", 表示软核已加载、在等下载; 程序启动后由程序自己改显示
        // 段码 {a,b,c,d,e,f,g,dp}: H=6E E=9E L=1C O=FC; RAW_H 是左边 4 个管, 最高字节最左
        SEG7->RAW_H = 0x6E9E1C1Cu;
        SEG7->RAW_L = 0xFC000000u;
        SEG7->CTRL = SEG7_CTRL_RAW;
    }
    UART1->CTRL = 3;
    UART1->BAUD = SYSCLK_HZ / 115200 - 1;
    UART1->STATUS = 0;
    uint32_t start = cycles();
    uint32_t elapsed = 0;
    for (;;) {
        int c = receive(200 * DELAY_CYCLES_PER_MS - elapsed);
        if (c == 0x7f)
            break;
        elapsed = cycles() - start;
        if (elapsed >= 200 * DELAY_CYCLES_PER_MS) {
            // 程序区第一个字是 0 = 位流没带程序, 接着等下载
            if (*(volatile uint32_t *)0)
                go();
            start = cycles();
            elapsed = 0;
        }
    }
    for (;;) {
        send('A');
        send('M');
        send('B');
        send(1);
        send_word(HW_ID);
        send_word(APP_SIZE);
        for (;;) {
            int c = receive(100 * DELAY_CYCLES_PER_MS);
            if (c < 0)
                continue;
            if (c == 'G')
                go();
            if (c != 'W')
                break;
            uint32_t length, expected;
            if (!receive_word(&length) || !receive_word(&expected))
                break;
            if (length > APP_SIZE) {
                send('E');
                send_word(0xffffffffu);
                continue;
            }
            ROM_WE = 1;
            uint32_t word = 0, i;
            for (i = 0; i < length; i++) {
                c = receive(100 * DELAY_CYCLES_PER_MS);
                if (c < 0)
                    break;
                word |= (uint32_t)c << ((i & 3) << 3);
                if ((i & 3) == 3 || i + 1 == length) {
                    *(volatile uint32_t *)(i & ~3u) = word;
                    word = 0;
                }
            }
            ROM_WE = 0;
            if (i != length)
                break;
            uint32_t crc = 0xffffffffu;
            for (i = 0; i < length; i++) {
                crc ^= *(volatile uint8_t *)i;
                for (unsigned b = 0; b < 8; b++)
                    crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1)));
            }
            crc = ~crc;
            if (crc == expected)
                send('K');
            else {
                send('E');
                send_word(crc);
            }
        }
        while (receive(100 * DELAY_CYCLES_PER_MS) != 0x7f)
            ;
    }
}
