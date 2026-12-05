# AMa-s-RISCV · ego1-lite

在 EGO1 (Xilinx XC7A35T) 上用 C 写数字电路课的那类实验: 计数器、数码管、按键、流水灯、交通灯、数字钟、DAC 波形. 位流里固定一个 RISC-V SoC, 程序经串口几秒钟下载运行, 改逻辑不用重新综合.

这是 [AMa-s-RISCV](../../tree/main) (2026 嵌入式芯片与系统设计竞赛 FPGA 赛道的参赛作品) 给 EGO1 剪裁的分支: 只保留 UART、GPIO 矩阵和数码管, 另加一层接口 `sw/drivers/exam.h`.

## 为什么

在某些特定的场景中: 验收只关注板上表现; 电脑配置低, 综合时间长; 业务多为状态机/控制逻辑, 时间紧迫, 不便写 testbench. 于是剪掉用不到的外设, 进行合理的软硬件划分: 位流里固定一个完整的 SoC, 借助 bootloader 和 GPIO 矩阵 (iomux), 把高成本的综合、下载转化为几秒钟的 C 编译与串口下载, 达到快速迭代的效果. 这里提供 EGO1 在这类场景下常用的板级支持: LED、开关、按键、数码管、DAC、串口, 以及计时器、秒表、协程等.

作者在 Win7 SP1 x64 的机房电脑上利用它完成了实操考试.

## 写起来什么样

```c
#include "exam.h"

int main(void)
{
    exam_init();
    int n = 0;
    for (;;) {
        key_update();
        if (key_repeat(KEY_S0, 500, 100)) n++;   // S0 加 1, 按住连加
        if (key_pressed(KEY_S1)) n = 0;          // S1 清零
        seg_dec(n);                              // 数码管显示, 扫描由硬件完成
        leds(1u << (millis() / 200 % 16));       // 16 个 LED 流水
    }
}
```

全部函数在 `sw/drivers/exam.h` 开头有一览:

| 类别 | 函数 |
| --- | --- |
| LED、开关 | `led(n, v)` `leds(mask)` `led_toggle(n)` `sw(n)` `sw_all()` |
| 按键 S0~S4 | `key_update()` 后用 `key_pressed(k)` `key_down(k)` `key_repeat(k, 首次 ms, 间隔 ms)`, 消抖 20 ms |
| 数码管 | `seg_dec(n)` `seg_dec0(n)` `seg_hex(n)` `seg_dp(mask)` `seg_enable(mask)` `seg_raw(lo, hi)`, 写一次就一直显示 |
| 时间 | `millis()` `delay_ms(n)` `every(&last, ms)` `phase(start, ms)` `changed(&last, v)` |
| 秒表、协程 | `tm_t` (`tm_start` `tm_pause` `tm_ms`…), `task_t` + `CO_BEGIN` / `CO_WAIT_MS` / `CO_END` |
| DAC0832 | `dac(v)`, v = 0..255, 输出在 J2 |
| 串口 115200 | `exam_puts("文字")` `uart_dec(n)` `uart_hex(n)` `uart_bin(n)` |
| 其他 | `soft_reset()`; 扩展口引脚用 `io_dir` / `io_write` / `io_read` |

例子在 `sw/app/`:

| 程序 | 内容 |
| --- | --- |
| `exam` | 新程序的模板 (秒表) |
| `counter` | 计数器 |
| `lab1_comb` ~ `lab6_wave` | 一门 FPGA 课程全部实验的 C 版: 组合电路、时序电路、动态显示、交通灯、数字钟、DDS 波形发生器 |
| `basketball` | 2025 年该课程期末题: 篮球 24 秒计时器 |
| `timer` | 多模式计时器: 秒表 (记圈)、倒计时、计数器、开关与流水灯 |
| `signal` | 扩展口引脚方向练习 (输出方波, 自己数上升沿) |
| `exam2026` | 作者 2026-12 期末上机考试时在考场写的程序, 原样保存 |

## 快速上手 (Linux / macOS / Windows 10+)

需要: [uv](https://docs.astral.sh/uv/)、RISC-V GCC (`riscv64-elf-gcc` 或 `riscv-none-elf-gcc`)、Vivado (只在生成位流时用到).

```sh
git clone -b ego1-lite <本仓库> && cd AMa-s-RISCV
./ama doctor                      # 检查工具链
./ama fpga build -b ego1          # 生成位流 (几分钟, 只需一次)
./ama fpga program -b ego1        # 写进板上 flash, 以后上电自动加载, 数码管显示 HELLO
./ama run counter                 # 编译、下载、运行, 显示串口输出
```

写新程序: 复制 `sw/app/exam` 为 `sw/app/<名字>`, 改 `main.c`, 再 `./ama run <名字>`. Windows 10/11 上把 `./ama` 换成 `uv run --script ama`. 板子按 USB 串口芯片 (FT2232) 自动识别; 工具不在 PATH 里时参考 `ama.local.toml.example`. 全部命令见 [tools/ama/README.md](tools/ama/README.md).

## Windows 7、离线机房

uv 和新版 Python 在 Win7 上跑不了. Release 里的 `ama-win-ego1.zip` 是一套免安装的替代品: 便携 RISC-V GCC + Python 3.8 + 几个 .bat, 也带了位流.

1. 解压到纯英文路径, 如 `C:\work` (路径里有中文会链接失败).
2. 板子上电, 数码管显示 HELLO (flash 里没有位流的话, 用 Vivado 下载 `soc\ego1_soc.bit`).
3. 双击 `riscv-selftest\selftest.bat`, 应显示 ALL OK.
4. 程序写在 `ama-lite\exam\main.c`, 双击 `ama-lite\run.bat`: 编译、下载、显示串口输出. 函数说明在 `ama-lite\C说明.txt`.

压缩包由 `tools/win/pack.py` 生成, 打包方法和踩过的坑见 [tools/win/README.md](tools/win/README.md).

## 硬件

SoC 跑在 50 MHz: 三级流水的 RISC-V CPU (程序按 RV32I + Zicsr 编译)、ROM + RAM、UART、GPIO 矩阵、数码管扫描外设; 串口 bootloader 固化在 ROM 末尾. 引脚见 [boards/ego1/README.md](boards/ego1/README.md), 平台和地址见 [docs/platform.md](docs/platform.md), 下载协议见 [docs/bootloader.md](docs/bootloader.md), 引脚分配见 [docs/gpio-matrix.md](docs/gpio-matrix.md).

完整的 SoC (HDMI、视觉、神经网络加速器、游戏) 在 [`main`](../../tree/main) 分支.

## 来源与许可证

CPU 的部分模块源自 Blue Liang 的 [tinyriscv](https://github.com/liangkangnan/tinyriscv) (经 [JerryYin777/FPGA_Competition-RISC-V_Processor-in-PGL22G](https://github.com/JerryYin777/FPGA_Competition-RISC-V_Processor-in-PGL22G) 移植, Apache-2.0), 原版权头均保留, 见 [docs/third-party.md](docs/third-party.md). 参赛队员: [0bkoi](https://github.com/0bkoi)、VBlank、!Y11Han!.

[Apache-2.0](LICENSE).
