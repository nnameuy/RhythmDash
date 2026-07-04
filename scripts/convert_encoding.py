"""将 src/ 下所有 GBK 编码的 .h/.cpp 转为 UTF-8 with BOM"""
import os

SRC_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "src")

for fname in os.listdir(SRC_DIR):
    if not (fname.endswith(".h") or fname.endswith(".cpp")):
        continue
    fpath = os.path.join(SRC_DIR, fname)
    with open(fpath, "rb") as f:
        raw = f.read()
    try:
        text = raw.decode("gbk")
    except Exception as e:
        print(f"SKIP {fname}: {e}")
        continue
    with open(fpath, "w", encoding="utf-8-sig", newline="\r\n") as f:
        f.write(text)
    print(f"OK  {fname}")

print("Done!")
