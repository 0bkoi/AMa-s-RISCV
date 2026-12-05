#!/usr/bin/env python3
"""打包 Windows 版 (Win7 可用, 离线, 免安装): build/win/ama-win-ego1.zip

    tools/win/pack.py [--bit ego1_soc.bit] [--dl 缓存目录] [--out 输出目录]

下载 (核对 sha256, 缓存后不再下载): xPack riscv-none-elf-gcc 12.4.0-2 (win32-x64)、
Python 3.8.10 embeddable (Win7 能跑的最后一版)、pyserial 3.5。说明见 tools/win/README.md。
"""
import argparse
import hashlib
import shutil
import sys
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = ROOT / 'tools/win'

DOWNLOADS = {
    'gcc': ('https://github.com/xpack-dev-tools/riscv-none-elf-gcc-xpack/releases/download/v12.4.0-2/'
            'xpack-riscv-none-elf-gcc-12.4.0-2-win32-x64.zip',
            '7f218862cba503f8b3708358d2c95272c20bc71d25855609218ce8f01931fe75'),
    'python': ('https://www.python.org/ftp/python/3.8.10/python-3.8.10-embed-amd64.zip',
               'abbe314e9b41603dde0a823b76f5bbbe17b3de3e5ac4ef06b759da5466711271'),
    'pyserial': ('https://files.pythonhosted.org/packages/07/bc/587a445451b253b285629263eb51c2d8e9bcea4fc97826266d186f96f558/'
                 'pyserial-3.5-py2.py3-none-any.whl',
                 'c4451db6ba391ca6ca299fb3ec7bae67a5c55dde170964c7a14ceefec02f2cf0'),
}
GCC_TOP = 'xpack-riscv-none-elf-gcc-12.4.0-2/'

# ama-lite\sw\ 里放仓库 sw/ 的这些文件 (exam.h 和 build.bat 用到的全部)
SW_FILES = ['startup.S', 'link.ld', 'memory.ld', 'device/amarisc.h', 'bsp/bsp.c', 'bsp/bsp.h', 'bsp/ego1_pins.h',
            'drivers/exam.h', 'drivers/io.h', 'drivers/uart.c', 'drivers/uart.h']
# answers\ 里的例子: 包里的名字 -> sw/app/<程序>/main.c
ANSWERS = {'main_basketball.c': 'basketball', 'main_timer.c': 'timer', 'main_counter.c': 'counter',
           **{f'labs/{n}.c': n for n in ['lab1_comb', 'lab2_seq', 'lab3_seg', 'lab4_traffic', 'lab5_clock', 'lab6_wave']}}


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def fetch(name, dl):
    url, want = DOWNLOADS[name]
    path = dl / url.rsplit('/', 1)[1]
    if not (path.exists() and sha256(path) == want):
        print(f'下载 {url}')
        dl.mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix(path.suffix + '.part')
        with urllib.request.urlopen(url) as r, open(tmp, 'wb') as f:
            shutil.copyfileobj(r, f)
        got = sha256(tmp)
        if got != want:
            sys.exit(f'{tmp.name}: sha256 {got}, 应为 {want}')
        tmp.replace(path)
    return path


def text_dos(src, dst, encoding='utf-8'):
    """LF -> CRLF; encoding='gbk' 给 Win7 记事本看的中文 .txt"""
    dst.parent.mkdir(parents=True, exist_ok=True)
    text = src.read_text(encoding='utf-8').replace('\r\n', '\n')
    dst.write_bytes(text.replace('\n', '\r\n').encode(encoding))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--bit', type=Path, help='EGO1 的 SoC 位流, 放进 soc\\ego1_soc.bit')
    ap.add_argument('--dl', type=Path, default=ROOT / 'build/win/dl', help='下载缓存')
    ap.add_argument('--out', type=Path, default=ROOT / 'build/win', help='输出目录')
    args = ap.parse_args()

    kit = args.out / 'ama-win-ego1'
    shutil.rmtree(kit, ignore_errors=True)
    kit.mkdir(parents=True)

    # 编译器: 只留 toolchain-keep.txt 里的文件 (编 C 用的; 去掉 C++、gdb、newlib 和其他 multilib)
    keep = {l.strip() for l in (HERE / 'toolchain-keep.txt').read_text().splitlines() if l.strip()}
    with zipfile.ZipFile(fetch('gcc', args.dl)) as z:
        found = set()
        for info in z.infolist():
            rel = info.filename[len(GCC_TOP):] if info.filename.startswith(GCC_TOP) else None
            if rel in keep:
                dst = kit / 'riscv-toolchain' / rel
                dst.parent.mkdir(parents=True, exist_ok=True)
                dst.write_bytes(z.read(info))
                found.add(rel)
    if found != keep:
        sys.exit(f'编译器包里缺: {sorted(keep - found)[:5]}')

    # Python 3.8 embeddable + pyserial (解到 site\, ._pth 里加 site 和 import site)
    py = kit / 'python38'
    with zipfile.ZipFile(fetch('python', args.dl)) as z:
        z.extractall(py)
    with zipfile.ZipFile(fetch('pyserial', args.dl)) as z:
        z.extractall(py / 'site')
    (py / 'python38._pth').write_text('python38.zip\r\n.\r\nsite\r\nimport site\r\n')

    # ama-lite: 脚本 + sw 子集 + 空模板
    lite = kit / 'ama-lite'
    for name in ['build.bat', 'run.bat', 'download.py', 'exam/main.c']:
        text_dos(HERE / 'ama-lite' / name, lite / name)
    text_dos(HERE / 'ama-lite/C说明.txt', lite / 'C说明.txt', 'gbk')
    for name in SW_FILES:
        text_dos(ROOT / 'sw' / name, lite / 'sw' / name)
    (lite / 'done').mkdir()
    (lite / 'out').mkdir()

    for name, app in ANSWERS.items():
        text_dos(ROOT / 'sw/app' / app / 'main.c', kit / 'answers' / name)
    for name in ['selftest.bat', 'test.c', 'link.ld']:
        text_dos(HERE / 'selftest' / name, kit / 'riscv-selftest' / name)
    text_dos(HERE / 'README_FIRST.txt', kit / 'README_FIRST.txt')
    if args.bit:
        (kit / 'soc').mkdir()
        shutil.copyfile(args.bit, kit / 'soc/ego1_soc.bit')

    # 压缩包里保留空目录 (done\ out\), 解压就是能用的样子
    zpath = args.out / 'ama-win-ego1.zip'
    with zipfile.ZipFile(zpath, 'w', zipfile.ZIP_DEFLATED) as z:
        for p in sorted(kit.rglob('*')):
            arc = p.relative_to(args.out).as_posix()
            z.write(p, arc + '/' if p.is_dir() else arc)
    files = sum(1 for p in kit.rglob('*') if p.is_file())
    print(f'{zpath}: {files} 个文件, {zpath.stat().st_size / 1e6:.1f} MB')


if __name__ == '__main__':
    main()
