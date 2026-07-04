"""检查 MainWindow.cpp 和 Player.h 的编码问题"""
import os

SRC = r"c:\nnameuy's project\RhythmDash\src"

for fname in ["MainWindow.cpp", "Player.h"]:
    fpath = os.path.join(SRC, fname)
    with open(fpath, "rb") as f:
        data = f.read()

    print(f"=== {fname} ===")
    print(f"Size: {len(data)} bytes")
    print(f"First 3 bytes: {data[:3].hex()}")

    try:
        text = data.decode("utf-8")
        print("UTF-8 decode: OK")
    except Exception as e:
        print(f"UTF-8 decode FAIL: {e}")

    try:
        text = data.decode("gbk")
        print("GBK decode: OK")
    except Exception as e:
        print(f"GBK decode FAIL at byte {e.start}")

    print()
