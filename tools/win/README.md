# Windows 版 (含 Win7、离线机房)

`ama` 要用 uv, 而 uv 和新版 Python 在 Windows 7 上跑不了。这里是一套不用安装的替代品: 便携 RISC-V GCC + Python 3.8 embeddable + 几个 .bat, 解压到纯英文路径就能编译、经串口下载、看输出。2026-12 在机房 Win7 SP1 x64 上实测可用。

只支持 `ego1-lite` (EGO1 + `exam.h`)。打好的压缩包在 Release 里; 自己打包:

```sh
tools/win/pack.py                       # 输出 build/win/ama-win-ego1.zip
tools/win/pack.py --bit <ego1 位流>      # 顺便把位流放进 soc\ego1_soc.bit
```

`pack.py` 下载 xPack riscv-none-elf-gcc 12.4.0-2、Python 3.8.10 embeddable、pyserial 3.5 (核对 sha256, 缓存在 `build/win/dl`), 编译器按 `toolchain-keep.txt` 只留编 C 用的文件 (1.2 GB → 约 100 MB), 再加上:

| 压缩包里 | 来自 |
| --- | --- |
| `ama-lite\build.bat` `run.bat` `download.py` | 本目录 `ama-lite/` (download.py 是 `tools/ama/load.py` 的 Python 3.8 版) |
| `ama-lite\C说明.txt` | 本目录 (转成 GBK + CRLF, Win7 记事本才认) |
| `ama-lite\sw\` | 仓库的 `sw/` (只取 exam.h 用到的文件) |
| `ama-lite\exam\main.c` | 空模板 |
| `answers\` | `sw/app/basketball`、`timer`、`counter`、`lab1_comb`~`lab6_wave` |
| `riscv-selftest\` | 本目录 `selftest/`: 只检查编译器能不能跑 |

坑 (都踩过):
- 路径里有中文时链接找不到 libgcc。
- xPack 没有 `rv32i_zicsr` 的 multilib, `-lgcc` 会链到默认 (带 C 扩展压缩指令) 的 libgcc, 程序一做除法就非法指令重启; 所以 bat 里写 `rv32i/ilp32/libgcc.a` 的全路径。
- 中文 .txt 要 GBK, .bat 要 CRLF。
