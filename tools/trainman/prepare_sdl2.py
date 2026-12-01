"""Prepare official hash-pinned SDL2 Windows SDK locally, without system installation."""
import hashlib
import io
from pathlib import Path
from urllib.request import urlopen
import zipfile

URL = "https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-VC.zip"
SHA256 = "af347939395a58b365846aaea27391e69f9ec9d4dd650d6ac40802159b418a6e"


def main():
    root = Path(__file__).resolve().parents[2] / "local" / "deps"
    root.mkdir(parents=True, exist_ok=True)
    package = root / "SDL2-devel-2.32.10-VC.zip"
    if package.exists():
        data = package.read_bytes()
    else:
        with urlopen(URL, timeout=60) as source:
            data = source.read(64 * 1024 * 1024 + 1)
    if len(data) > 64 * 1024 * 1024 or hashlib.sha256(data).hexdigest() != SHA256:
        raise ValueError("official SDL2 package identity mismatch")
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        for item in archive.infolist():
            target = (root / item.filename).resolve()
            if root.resolve() not in target.parents or item.file_size > 64 * 1024 * 1024:
                raise ValueError("invalid SDK archive path/size")
            if item.is_dir():
                target.mkdir(parents=True, exist_ok=True)
            else:
                content = archive.read(item)
                target.parent.mkdir(parents=True, exist_ok=True)
                if target.exists() and target.read_bytes() != content:
                    raise ValueError("local SDK member was modified: " + item.filename)
                if not target.exists():
                    target.write_bytes(content)
    if not package.exists():
        package.write_bytes(data)
    print(root / "SDL2-2.32.10" / "cmake")


if __name__ == "__main__":
    main()
