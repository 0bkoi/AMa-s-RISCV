AMa-s-RISCV for EGO1 - Windows kit (works on Windows 7 SP1 x64 and later, offline, nothing to install)

1. Unzip everything to an ASCII-only path, e.g. C:\work\  (NO Chinese characters anywhere in the path:
   the compiler cannot find its libraries under a non-ASCII path).
2. Board: EGO1 with the AMa SoC bitstream in its flash (soc\ego1_soc.bit, or build it with "ama fpga build -b ego1").
   After power-on the 7-segment display shows HELLO: the soft core is waiting for a program.
3. Double-click riscv-selftest\selftest.bat  -> expect ALL OK.
4. Write your program in ama-lite\exam\main.c, double-click ama-lite\run.bat:
   compile + download over the USB serial port + show the serial output.
   The functions you can use: ama-lite\C说明.txt (open with Notepad) and ama-lite\sw\drivers\exam.h.
   Finished examples: answers\ (copy one to ama-lite\exam\main.c and run it).
5. Serial port stuck ("no port answered" / port busy): close the run.bat window;
   still stuck: taskkill /f /im python.exe ; still stuck: unplug and replug the board.
