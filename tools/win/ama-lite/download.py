# Serial bootloader downloader for AMa-s-RISCV (port of tools/ama/load.py), Python 3.8 + pyserial.
# usage: python download.py app.bin [COMx] [--no-term]
import struct, sys, time, zlib

APP_SIZE = 0xF800   # 62 KiB app area, see docs/bootloader.md


def die(msg):
    print("ERROR: " + msg)
    sys.exit(1)


def enter_bootloader(ser):
    """break resets the board; send 0x7F inside the 200 ms window; returns HW_ID or None"""
    for _ in range(3):
        ser.break_condition = True
        time.sleep(0.02)
        ser.break_condition = False
        time.sleep(0.005)
        ser.reset_input_buffer()
        ser.write(b"\x7f")
        reply = ser.read(12)
        if len(reply) == 12 and reply[:3] == b"AMB":
            version, hw, size = struct.unpack("<BII", reply[3:])
            if version != 1 or size != APP_SIZE:
                die("bootloader protocol v%d, app area %d bytes: not compatible" % (version, size))
            return hw
    return None


def pick_port(serial, wanted):
    import serial.tools.list_ports
    names = [wanted] if wanted else sorted(p.device for p in serial.tools.list_ports.comports())
    for name in names:
        try:
            ser = serial.Serial(name, 115200, timeout=0.3)
        except Exception as e:
            print("  %s: cannot open (%s)" % (name, e))
            continue
        hw = enter_bootloader(ser)
        if hw is not None:
            print("  %s: bootloader answered, HW_ID=0x%08x" % (name, hw))
            return ser
        print("  %s: no answer" % name)
        ser.close()
    die("no port answered. Is the bitstream (with bootloader) loaded? Try the other COM port / press S6 once.")


def download(ser, image):
    crc = zlib.crc32(image) & 0xFFFFFFFF
    for _ in range(2):
        ser.write(b"W" + struct.pack("<II", len(image), crc) + image)
        ser.timeout = 2 + len(image) * 10.0 / ser.baudrate
        reply = ser.read(1)
        if reply == b"K":
            return
        if reply == b"E":
            (board_crc,) = struct.unpack("<I", ser.read(4))
            print("CRC mismatch: pc 0x%08x board 0x%08x, retry" % (crc, board_crc))
    die("download failed")


def terminal(ser):
    print("--- %s 115200, Ctrl+C to quit (typed keys are sent to the board) ---" % ser.port)
    ser.timeout = 0.05
    try:
        import msvcrt
    except ImportError:
        msvcrt = None
    try:
        while True:
            data = ser.read(256)
            if data:
                sys.stdout.write(data.decode("utf-8", "replace"))
                sys.stdout.flush()
            if msvcrt and msvcrt.kbhit():
                ser.write(msvcrt.getwch().encode("utf-8"))
    except KeyboardInterrupt:
        pass


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not args:
        die("usage: download.py app.bin [COMx] [--no-term]")
    import serial
    data = open(args[0], "rb").read()
    if len(data) > APP_SIZE:
        die("program is %d bytes, app area is %d" % (len(data), APP_SIZE))
    image = data + b"\xa5" * (-len(data) % 4)
    print("probing serial ports...")
    ser = pick_port(serial, args[1] if len(args) > 1 else None)
    t0 = time.time()
    download(ser, image)
    ser.write(b"G")
    print("OK: %d bytes, %.1f s, program started" % (len(image), time.time() - t0))
    if "--no-term" not in sys.argv:
        terminal(ser)
    ser.close()


if __name__ == "__main__":
    main()
