import urllib.request, os

FONTS_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "fonts")
os.makedirs(FONTS_DIR, exist_ok=True)

urls = [
    "https://cdn.jsdelivr.net/gh/google/fonts@main/ofl/pressstart2p/PressStart2P-Regular.ttf",
    "https://raw.githubusercontent.com/google/fonts/main/ofl/pressstart2p/PressStart2P-Regular.ttf",
]

for url in urls:
    try:
        out = os.path.join(FONTS_DIR, "PressStart2P-Regular.ttf")
        print(f"Trying: {url}")
        req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
        data = urllib.request.urlopen(req, timeout=15).read()
        with open(out, "wb") as f:
            f.write(data)
        print(f"OK: {len(data)} bytes -> {out}")
        break
    except Exception as e:
        print(f"FAIL: {e}")
else:
    print("All URLs failed!")
