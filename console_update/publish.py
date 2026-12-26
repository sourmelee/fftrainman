"""Build a static site from this run's seven verified package archives only."""
import hashlib
import io
import pathlib
import re
import sys
import urllib.request
import zipfile

PLATFORMS = ("switch", "3ds", "wiiu", "vita", "ps3", "ps4", "xbox360")
MAX = 64 * 1024 * 1024

def require(ok, reason):
    if not ok:
        raise ValueError(reason)

def extract(archive, app, platform):
    ext = {"3ds": "3dsx", "switch": "nro", "wiiu": "wuhb" if app == "FFSeraph" else "rpx",
           "vita": "vpk", "ps3": "pkg", "ps4": "pkg", "xbox360": "xex"}[platform]
    name = "default.xex" if ext == "xex" else f"{app}.{ext}"
    with zipfile.ZipFile(archive) as z:
        entries = [e for e in z.infolist() if pathlib.PurePosixPath(e.filename).name == name]
        require(len(entries) == 1 and 64 <= entries[0].file_size <= MAX, "missing or ambiguous player")
        data = z.read(entries[0])
    validate(data, app, platform)
    return data

def validate(data, app, platform):
    title = b"FFSE00001" if app == "FFSeraph" else b"FFTR00001"
    simple = {"3ds": b"3DSX", "wiiu": b"WUHB" if app == "FFSeraph" else b"\x7fELF", "xbox360": b"XEX2"}
    require(64 <= len(data) <= MAX, "invalid length")
    if platform in simple:
        require(data.startswith(simple[platform]), "wrong binary format")
    elif platform == "switch":
        require(data[16:20] == b"NRO0" and 128 <= int.from_bytes(data[24:28], "little") <= len(data), "wrong NRO")
    elif platform == "vita":
        require(zipfile.is_zipfile(io.BytesIO(data)), "invalid VPK archive")
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            require("eboot.bin" in z.namelist() and title in z.read("sce_sys/param.sfo"), "wrong Vita title")
            require(z.testzip() is None, "corrupt VPK")
    elif platform in ("ps3", "ps4"):
        magic = b"\x7fPKG" if platform == "ps3" else b"\x7fCNT"
        require(data.startswith(magic) and title in data[:512], "wrong PlayStation title")
    else:
        raise ValueError("unknown platform")

def fetch(url, limit):
    with urllib.request.urlopen(url, timeout=90) as response:
        require(response.geturl() == url, "feed redirect")
        data = response.read(limit + 1)
        require(len(data) <= limit, "oversized feed file")
        return data

def publish(app, channel, version, build, packages, output, bootstrap=False):
    require(app in ("FFSeraph", "FFTrainman") and channel in ("preview", "stable"), "unknown feed")
    require(re.fullmatch(r"\d+\.\d+\.\d+", version) and re.fullmatch(r"[1-9]\d*", build), "bad version")
    base = f"https://sourmelee.github.io/{app.lower()}/"
    other = "preview" if channel == "stable" else "stable"
    for folder in ("files", "preview", "stable"):
        (output / folder).mkdir(parents=True)
    for platform in PLATFORMS:
        archives = list((packages / ("player-" + platform)).glob("*.zip"))
        require(len(archives) == 1, "expected one archive for " + platform)
        data = extract(archives[0], app, platform)
        digest = hashlib.sha256(data).hexdigest()
        (output / "files" / (digest + ".bin")).write_bytes(data)
        prefix = f"FFU1 {app} {platform} "
        (output / channel / (platform + ".txt")).write_text(
            f"{prefix}{channel} {version} {build} {len(data)} {digest}\n", encoding="ascii")
        # A deployment replaces the entire site. Preserve the opposite channel
        # only after validating identity, declared size and SHA-256 again.
        path = f"{other}/{platform}.txt"
        expected = prefix + other + " "
        line = expected + "none" if bootstrap else fetch(base + path, 512).decode("ascii").strip()
        require(line.startswith(expected), "wrong channel")
        if line != expected + "none":
            fields = line[len(expected):].split()
            require(len(fields) == 4 and re.fullmatch(r"\d+\.\d+\.\d+", fields[0]) and
                    re.fullmatch(r"[1-9]\d*", fields[1]) and re.fullmatch(r"[0-9a-f]{64}", fields[3]), "bad manifest")
            old = "files/" + fields[3] + ".bin"
            data = fetch(base + old, MAX)
            require(str(len(data)) == fields[2] and hashlib.sha256(data).hexdigest() == fields[3], "bad retained payload")
            validate(data, app, platform)
            (output / old).write_bytes(data)
        (output / path).write_text(line + "\n", encoding="ascii")

if __name__ == "__main__":
    publish(*sys.argv[1:5], pathlib.Path("packages"), pathlib.Path("site"), sys.argv[5] == "true")
