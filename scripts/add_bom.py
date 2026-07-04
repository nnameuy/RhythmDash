"""给 UTF-8 文件添加 BOM（仅当文件没有 BOM 且是有效 UTF-8 时）"""
import os

SRC = r"c:\nnameuy's project\RhythmDash\src"
files = ["MainWindow.cpp", "Player.h"]

for fname in files:
    fpath = os.path.join(SRC, fname)
    with open(fpath, "rb") as f:
        data = f.read()

    if data[:3] == b"\xef\xbb\xbf":
        print(f"SKIP {fname}: already has BOM")
        continue

    # Verify it's valid UTF-8
    try:
        data.decode("utf-8")
    except Exception as e:
        print(f"SKIP {fname}: not valid UTF-8 - {e}")
        continue

    with open(fpath, "wb") as f:
        f.write(b"\xef\xbb\xbf" + data)
    print(f"OK  {fname}: BOM added")
