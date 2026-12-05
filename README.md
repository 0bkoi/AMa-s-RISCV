# AMa-s-RISCV

2026 年全国大学生嵌入式芯片与系统设计竞赛 FPGA 创新设计赛道 (紫光同创 RISC-V CPU 选题) 的参赛作品: 在紫光同创盘古 100HP 上, 用自己的 RISC-V SoC 做一台小游戏机. 赛后以 Apache-2.0 开源.

![作品组成](docs/img/demo-overview.jpg)

> 想在 EGO1 上用 C 写数字电路课的实验 (计数器、数码管、按键、DAC 波形…), 包括 Win7 机房的离线工具包, 见 [`ego1-lite`](../../tree/ego1-lite) 分支.

## 作品

| 手势操控弹幕游戏 | 手势操控切水果 | 无线手柄 |
| --- | --- | --- |
| ![弹幕](docs/img/demo-shmup.jpg) | ![切水果](docs/img/demo-fruit.jpg) | ![手柄](docs/img/demo-pad.jpg) |

- **处理器**: RV32IM + Zicsr, IF/ID/EX 三级, 取指有预取队列; 哈佛结构 (ROM 0x0、RAM 0x1000_0000、外设 0x4000_x000). 部分模块来自上游 tinyriscv 的移植, 见 [来源与致谢](#来源与致谢).
- **图形**: HDMI 输出, 硬件图块 + 精灵, 720p 逐行渲染 ([video.md](docs/video.md)、[display.md](docs/display.md)).
- **声音**: PCM 声道, HDMI 音频 + I2S 功放 ([audio.md](docs/audio.md)).
- **视觉**: HDMI 输入缩成小图、硬件颜色跟踪 ([vision.md](docs/vision.md)); 实验性的片上 int8 神经网络加速器 handnet 和自己训练的手势小网络 ([nn.md](docs/nn.md)、[hand-model.md](docs/hand-model.md)).
- **游戏**: 东方式弹幕和水果忍者式两个游戏, 同一份 C 代码在电脑 (SDL) 和板子上都能跑 ([game/README.md](game/README.md)).
- **外设扩展板 GameShield**: HOST 版接功放和无线模块, PAD 版是盘古 50K 做的手柄 (9 个键 + 摇杆), 两边用 WS63 模块无线连接 (`sw/app/shield_host`、`shield_pad`).

整套怎么接、怎么开机、怎么玩, 见 [上手指南](docs/guide.md).

## 开发工具 `ama`

仓库根目录的 `ama` 负责编译、下载、仿真和测试, 由 [uv](https://docs.astral.sh/uv/) 运行 (第一次自动装依赖). `./ama --help` 看全部命令, `./ama doctor` 检查工具链; 说明见 [tools/ama/README.md](tools/ama/README.md).

| 什么时候 | 命令 |
| --- | --- |
| 改了 C | `./ama run <程序>`: 编译, 经串口 bootloader 下载运行, 显示串口输出. 几秒钟 |
| 新建程序 | `./ama new <程序>` (从 `sw/app/hello` 复制) |
| 改了 `rtl/`、`boards/`、`sw/boot/` | `./ama fpga build -b <板>`, 再 `./ama fpga program`. 几分钟到十几分钟 |
| 游戏 | `./ama fpga build -b mes2l100hp --app game`、`./ama fpga program --app game`, 之后 `./ama run game -b mes2l100hp --pad` |
| 没有板子 | `./ama sim <程序>`: Verilator 仿真整个 SoC, 窗口显示屏幕和 HDMI 画面 |
| 测试 | `./ama test` (CPU 回归、外设测试台、Spike 离线 difftest) |

- 位流里固化了串口 bootloader, 改 C 不用重新综合; 下载前会核对板上位流和本地源码的硬件版本号 ([bootloader](docs/bootloader.md)).
- 板上引脚经 GPIO 矩阵接到 GPIO、UART、SPI 等外设, 换接线只改 C 代码 ([GPIO 矩阵](docs/gpio-matrix.md)).
- 板子按 USB 串口芯片自动识别 (CP2102 = 盘古, FT2232 = EGO1); 工具不在 PATH 里时参考 `ama.local.toml.example`.

## 支持的板子

| 板子 | FPGA | 工具 | 说明 |
| --- | --- | --- | --- |
| [盘古 100HP](boards/mes2l100hp/) | 紫光同创 PG2L100H | PDS | 游戏主机: HDMI 输入输出 |
| [盘古 50K](boards/mes50hp/README.md) | 紫光同创 PGL50H | PDS | 手柄 (GameShield PAD 版) |
| [EGO1](boards/ego1/README.md) | Xilinx XC7A35T | Vivado | 完整 SoC 块 RAM 放不下, 用 [`ego1-lite`](../../tree/ego1-lite) 分支 |

## 目录

| 路径 | 内容 |
| --- | --- |
| `rtl/core/` | CPU 核 |
| `rtl/perips/`、`rtl/utils/` | 外设与通用模块 |
| `rtl/soc_top/` | SoC 顶层 |
| `rtl/display/`、`rtl/vision/`、`rtl/nn/` | 显示、视觉、神经网络加速器 |
| `boards/` | 各板顶层、引脚表 (`pins.csv` 生成约束和 C 头文件) |
| `sw/` | C 程序: `device/` (寄存器) → `drivers/` → `bsp/` → `app/`, 见 [sw/README.md](sw/README.md) |
| `game/` | 游戏 (电脑版 + 板上版) |
| `tools/ama/` | 开发工具 |
| `model/` | 视觉算法的 Python 原型和参考模型 |
| `tests/` | CPU 回归、外设测试台、directed tests |
| `third_party/` | CoreMark、Spike 补丁、上游 RTL 清单 |

## 文档

- [上手指南](docs/guide.md) · [赛题要点](docs/competition.md) · [参考项目](docs/references.md)
- [CPU 基线与验证边界](docs/cpu-baseline.md) · [平台与地址](docs/platform.md) · [bootloader](docs/bootloader.md) · [GPIO 矩阵](docs/gpio-matrix.md) · [离线 difftest](docs/difftest.md)
- [视频外设](docs/video.md) · [新显示 (720p 逐行渲染)](docs/display.md) · [声音](docs/audio.md) · [视觉输入](docs/vision.md) · [SPI](docs/spi.md)
- [handnet 加速器](docs/nn.md) · [手势模型](docs/hand-model.md) · [OV7670 摄像头](docs/ov7670.md)

## 来源与致谢

- CPU 的部分模块来自 [JerryYin777/FPGA_Competition-RISC-V_Processor-in-PGL22G](https://github.com/JerryYin777/FPGA_Competition-RISC-V_Processor-in-PGL22G) (固定提交 `00a3334`), 它又源自 Blue Liang 的 [tinyriscv](https://github.com/liangkangnan/tinyriscv) (Apache-2.0). 导入时修正了取指/访存握手、返回 PC、JALR 和仿真兼容性, 原版权头均保留, 逐文件记录见 [docs/third-party.md](docs/third-party.md).
- `third_party/coremark` 是 EEMBC CoreMark 原样, 按其自身许可证发布.
- 参赛队员: [0bkoi](https://github.com/0bkoi)、VBlank、!Y11Han!.

## 许可证

[Apache-2.0](LICENSE). `third_party/` 下的文件按各自的许可证.
