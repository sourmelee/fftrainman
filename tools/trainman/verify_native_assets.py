"""Compare native DoJa asset decoding with pinned FFOracle models (doja/assets/native-decode-v1).

Runs ``trainman_asset_probe`` on each supplied scratchpad (and the JAR's sysmes.dat),
computes the same checksums with FFOracle's Mobile readers, and reports agreement.
Only CRC32 values, counts and mismatch keys are written; no game content.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import random
import subprocess
import sys
import zipfile
import zlib
from mobile_oracle_smoke import PIN


def crc_text(text):
    return zlib.crc32(text.encode("utf-8"))


def crc_image(image):
    return None if image is None else [image.width, image.height, zlib.crc32(image.convert("RGBA").tobytes())]


def guarded(function):
    try:
        return function()
    except Exception:
        return {"error": True}


def reference_chapter(files, oracle):
    from ffd.mobile.tables import parse_pack_directory, parse_names
    from ffd.mobile.maps import map_bytes, parse_map, parse_capk
    from ffd.tilesets.parser import MobileTilesetResolver
    from ffd.mobile import images, anim
    from ffd.mobile.field_chara import anim_section, record_count, parse_record, chara_set_users
    from ffd.mobile.text import preview

    boot = files["boot_data.dat"]
    out = {"maps": {}, "capk": {}, "tilesets": {}, "packs": {}, "records": [], "members": [], "names": []}
    slots = set()
    directory = parse_pack_directory(boot)
    for map_id in sorted(directory):
        def one():
            record = map_bytes(files, map_id, directory)
            if not record:
                return None
            m = parse_map(record)
            npcs = []
            for npc in m["npcs"]:
                blob = bytes(npc["record"]) + b"".join(bytes([len(c)]) + c for c in npc["commands"])
                npcs.append(zlib.crc32(blob))
            for k, tileset in enumerate(m["tilesets"]):
                if tileset >= 0:
                    slots.add((tileset, k))
            triggers = "".join(f"{t['id']},{t['type']},{t['x0']},{t['y0']},{t['x1']},{t['y1']};" for t in m["triggers"])
            return {"name": crc_text(m["name"]), "w": m["w"], "h": m["h"], "tilesets": m["tilesets"],
                    "palettes": m["palettes"], "flags": m["flags"], "flags_a": m["flags_a"], "bgm": m["bgm"],
                    "entry": m["entry"],
                    "layers": [None if l is None else crc_text(",".join(map(str, l))) for l in m["layers"]],
                    "attrs": [None if a is None else zlib.crc32(bytes(a)) for a in m["attrs"]],
                    "triggers": crc_text(triggers), "npcs": npcs, "end": m["end"]}
        out["maps"][str(map_id)] = guarded(one)
    for tileset, slot in sorted(slots):
        def capk():
            record = parse_capk(files["capk.dat"], tileset, slot)
            text = "".join("".join(f"{v}," for v in tile) + ";" for tile in record["tiles"])
            return crc_text(text + "".join(f"{v}," for v in record["trailer"]))
        out["capk"][f"{tileset}:{slot}"] = guarded(capk)
    resolver = MobileTilesetResolver(files)
    for tileset_id in sorted(parse_pack_directory(boot, "chip_packs")):
        for palette in range(6):
            out["tilesets"][f"{tileset_id}:{palette}"] = guarded(lambda: crc_image(resolver.get(tileset_id, palette)))
    for name in ("chpk.dat", "ene.dat", "bg.dat", "bip.dat", "feimg.dat", "img_etc.dat"):
        if name not in files:
            continue
        pack, entries = files[name], {}
        for entry in range(images.entry_count(pack)):
            def one():
                return [crc_image(images.entry_image(pack, entry, variant)) for variant in range(4)]
            entries[str(entry)] = guarded(one)
        out["packs"][name] = entries
    section = anim_section(boot)
    def signature(a):
        text = "I" + ",".join(map(str, a.images)) + "S" + "".join(f"{x},{y},{w},{h},{s};" for x, y, w, h, s in a.sprites)
        for seq in a.anims:
            text += f"A{seq.loop_from},{seq.loop_to}"
            for frame in seq.frames:
                text += f"F{frame.duration}"
                for p in frame.parts:
                    text += (f"P{p.kind},{p.x},{p.y},{p.sprite},{p.attr},{p.alpha},{p.w},{p.h},"
                             f"{p.rgb[0]},{p.rgb[1]},{p.rgb[2]}")
        return crc_text(text)
    for k in range(record_count(section)):
        out["records"].append(guarded(lambda: signature(parse_record(section, k))))
    from ffd.characters.parser import parse_chara_set_mobile
    names = [r["name"] for r in parse_chara_set_mobile(files["chara_set.dat"])]
    for index, member in enumerate(chara_set_users(files["chara_set.dat"])):
        def one():
            record = parse_record(section, member["record"])
            sheet = images.entry_image(files["chpk.dat"], member["sheet"], member["palette"])
            if sheet is None:
                raise ValueError("sheet")
            frames = [zlib.crc32(anim.render_frame(record, {0: sheet}, a, f, origin=(16, 32), size=(32, 48)).tobytes())
                      for a in range(1, 9) for f in range(4)]
            return {"name": crc_text(names[index]), "sheet": member["sheet"], "palette": member["palette"],
                    "record": member["record"], "frames": frames}
        out["members"].append(guarded(one))
    def tags(text):
        try:
            return crc_text(preview(text))
        except Exception:
            return "error"
    for first, second in parse_names(boot):
        out["names"].append([crc_text(first), crc_text(second), tags(first), tags(second)])
    out["tables"] = guarded(lambda: reference_tables(boot))
    return out


def reference_tables(boot):
    """One CRC per record, same field order and text as mdata::record_signatures."""
    from ffd.mobile import tables as T
    def j(values):
        return "".join(f"{v}," for v in values)
    t = T.parse_all(boot)
    def fields(rec, layout, skip_strings=True):
        return j(rec[n.split("[")[0]][int(n[:-1].split("[")[1])] if "[" in n else rec[n]
                 for n, kind in layout if not kind.startswith("pstr"))
    out = {"data_version": t["data_version"]}
    out["items"] = [crc_text(f"{r['field_256']}|{r['field_257']}|" + fields(r, T.ITEM) + f";{r['field_270'][0]}")
                    for r in t["items"]]
    magic_layout = T.MAGIC_V6 if t["data_version"] == 6 else T.MAGIC
    out["magic"] = [crc_text(f"{r['field_148']}|{r['field_149']}|" + fields(r, magic_layout)) for r in t["magic"]]
    out["abilities"] = [crc_text(f"{r['field_34']}|{r['field_35']}|" + fields(r, T.ABILITY)) for r in t["abilities"]]
    out["commands"] = [crc_text(f"{r['field_500']}|{r['field_501']}|" + fields(r, T.COMMAND)) for r in t["commands"]]
    out["jobs"] = [crc_text(f"{r['field_241']}|{r['field_242']}|" + fields(r, T.JOB)) for r in t["jobs"]]
    out["sec6"] = [crc_text(fields(r, T.SEC6)) for r in t["sec6"]]
    out["monsters"] = [0 if r is None else crc_text(f"{r['field_479']}|" + fields(r, T.MONSTER)) for r in t["monsters"]]
    out["levels"] = [crc_text(j([r["hp"], r["mp"], r["stat"], r["exp"]])) for r in t["levels"]]
    chapters = []
    for r in t["chapters"]:
        text = "".join(f"{n}|" for n in r["names"])
        text += j(r[n] for n, _ in T.CHAPTER if not n.startswith("names"))
        text += j(r["detail"][n] for n, _ in T.CHAPTER_DETAIL)
        chapters.append(crc_text(text))
    out["chapters"] = chapters
    out["magic_tree"] = zlib.crc32(T.section(boot, 10))
    return out


def compare(native, reference, path, report):
    """Count agreeing leaves; both sides rejecting an item counts as agreement."""
    if isinstance(reference, dict) and reference.get("error") is True:
        if isinstance(native, dict) and "error" in native:
            report["both_rejected"] += 1
        else:
            report["mismatches"].append(path + " (reference rejected)")
        return
    if isinstance(native, dict) and "error" in native and not isinstance(reference, dict):
        report["mismatches"].append(path + " (native rejected: " + str(native["error"]) + ")")
        return
    if isinstance(reference, dict):
        if not isinstance(native, dict) or set(native) != set(reference):
            report["mismatches"].append(path + " (keys)")
            return
        for key in reference:
            compare(native[key], reference[key], f"{path}/{key}", report)
    elif isinstance(reference, list):
        if not isinstance(native, list) or len(native) != len(reference):
            report["mismatches"].append(path + " (length)")
            return
        for index, (a, b) in enumerate(zip(native, reference)):
            compare(a, b, f"{path}/{index}", report)
    else:
        if native == reference:
            report["agree"] += 1
        else:
            report["mismatches"].append(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True, help="directory with the JAR and Scratchpads/")
    parser.add_argument("--probe", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--chapters", nargs="*", default=["Chapter1", "Chapter3", "Chapter4", "Chapter5",
                                                         "ChapterGladiatorHall", "ChapterOnline"])
    parser.add_argument("--allow-unpinned", action="store_true", help="skip the FFOracle revision check")
    args = parser.parse_args()
    oracle, mobile = Path(args.oracle).resolve(), Path(args.mobile).resolve()
    revision = subprocess.check_output(["git", "-C", str(oracle), "rev-parse", "HEAD"], text=True).strip()
    dirty = subprocess.check_output(["git", "-C", str(oracle), "status", "--porcelain", "--untracked-files=no"], text=True).strip()
    if not args.allow_unpinned and (revision != PIN or dirty):
        parser.error("expected clean pinned FFOracle checkout")
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.containers.sp import parse_sp
    from ffd.mobile.text import parse_sysmes, preview

    inputs = {path: hashlib.sha256(path.read_bytes()).hexdigest()
              for path in [mobile / "Final_Fantasy_Legends.jar"] + [mobile / "Scratchpads" / f"{c}.sp" for c in args.chapters]}
    probe = Path(args.probe).resolve()
    result = {"contract": "doja/assets/native-decode-v1", "evidence": "M-ASSET", "oracle_revision": revision,
              "probe_sha256": hashlib.sha256(probe.read_bytes()).hexdigest(), "chapters": {}}
    total_mismatch = 0
    for chapter in args.chapters:
        path = mobile / "Scratchpads" / f"{chapter}.sp"
        run = subprocess.run([str(probe), "--sp", str(path)], capture_output=True, text=True, timeout=300)
        if run.returncode:
            result["chapters"][chapter] = {"probe_error": run.stderr.strip()[-200:]}
            total_mismatch += 1
            continue
        native = json.loads(run.stdout)
        reference = reference_chapter(parse_sp(path), oracle)
        report = {"agree": 0, "both_rejected": 0, "mismatches": []}
        compare(native["chapter"], reference, chapter, report)
        counts = {key: len(reference[key]) for key in reference}
        counts["pack_entries"] = sum(len(v) for v in reference["packs"].values())
        counts["unsupported_pictures"] = sum(1 for v in reference["packs"].values() for x in v.values() if x == "unsupported")
        result["chapters"][chapter] = {"app_data_version": native["app_data_version"], "counts": counts,
                                       "agree": report["agree"], "both_rejected": report["both_rejected"],
                                       "mismatch_count": len(report["mismatches"]),
                                       "mismatches": report["mismatches"][:50]}
        total_mismatch += len(report["mismatches"])
        print(chapter, report["agree"], "agree,", report["both_rejected"], "both rejected,",
              len(report["mismatches"]), "mismatches", file=sys.stderr)
    jar = mobile / "Final_Fantasy_Legends.jar"
    run = subprocess.run([str(probe), "--jar", str(jar)], capture_output=True, text=True, timeout=60)
    with zipfile.ZipFile(jar) as archive:
        messages = parse_sysmes(archive.read("sysmes.dat"))
    def tags(text):
        try:
            return crc_text(preview(text))
        except Exception:
            return "error"
    reference = [[crc_text(m), tags(m)] for m in messages]
    native = json.loads(run.stdout)["sysmes"] if run.returncode == 0 else None
    sysmes_mismatch = sum(1 for a, b in zip(native or [], reference) if a != b) + abs(len(native or []) - len(reference))
    result["sysmes"] = {"messages": len(reference), "mismatches": sysmes_mismatch}
    total_mismatch += sysmes_mismatch
    # Jar GIF/BMP pictures: Pillow decoding with DoJa's setTransparentIndex(0).
    from PIL import Image as PILImage
    native_pictures = json.loads(run.stdout).get("pictures", {}) if run.returncode == 0 else {}
    picture_mismatch, picture_names = 0, []
    with zipfile.ZipFile(jar) as archive:
        for name in sorted(archive.namelist()):
            if not name.lower().endswith((".gif", ".bmp")):
                continue
            picture_names.append(name)
            im = PILImage.open(io.BytesIO(archive.read(name)))
            im.load()
            rgba = im.convert("RGB").convert("RGBA")
            rgba.putalpha(im.point(lambda v: 0 if v == 0 else 255, "L"))
            if native_pictures.get(name) != crc_image(rgba):
                picture_mismatch += 1
    result["jar_pictures"] = {"pictures": picture_names, "mismatches": picture_mismatch}
    total_mismatch += picture_mismatch
    rng = random.Random(20261214)
    samples = [bytes(rng.randrange(256) for _ in range(rng.randrange(1, 24))) for _ in range(20000)]
    samples += [bytes([lead, trail]) for lead in range(0x80, 0x100) for trail in range(0x100)]
    samples += [bytes([b]) for b in range(256)]
    run = subprocess.run([str(probe), "--cp932"], input="\n".join(s.hex() for s in samples) + "\n",
                         capture_output=True, text=True, timeout=120)
    got = [int(v) for v in run.stdout.split()]
    expected = [crc_text(s.decode("cp932", errors="replace")) for s in samples]
    cp932_mismatch = sum(1 for a, b in zip(got, expected) if a != b) + abs(len(got) - len(expected))
    result["cp932"] = {"samples": len(samples), "mismatches": cp932_mismatch}
    total_mismatch += cp932_mismatch
    result["inputs_unchanged"] = all(hashlib.sha256(p.read_bytes()).hexdigest() == h for p, h in inputs.items())
    result["input_sha256"] = {p.name: h for p, h in inputs.items()}
    output = Path(args.output)
    output.mkdir(parents=True, exist_ok=True)
    (output / "native-assets.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in result.items() if k != "chapters"}, indent=2))
    if total_mismatch or not result["inputs_unchanged"]:
        raise SystemExit(f"{total_mismatch} mismatches")


if __name__ == "__main__":
    main()
