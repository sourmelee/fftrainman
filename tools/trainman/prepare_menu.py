"""Prepare private Mobile menu data from a supplied save slot; all payloads stay local."""
import argparse
import hashlib
import json
from pathlib import Path
import string
import struct
import subprocess
import sys
import threading
import zipfile
import zlib
from mobile_oracle_smoke import PIN

EXTRA_LABELS = [
    ("メニュー", "Menu"), ("戻る", "Back"), ("決定", "Confirm"), ("表示のみ", "Read only"),
    ("所持品はありません", "No items"), ("言語", "Language"), ("画面サイズ", "Window size"),
    ("フィールド操作表示", "Field help"), ("全画面", "Fullscreen"),
    ("右手", "Right hand"), ("左手", "Left hand"), ("頭", "Head"), ("体", "Body"), ("装飾", "Accessory"),
    ("LV", "LV"), ("HP", "HP"), ("MP", "MP"), ("力", "Strength"), ("速さ", "Speed"),
    ("体力", "Vitality"), ("知性", "Intellect"), ("精神", "Mind"), ("攻撃", "Attack"),
    ("命中", "Hit"), ("防御", "Defence"), ("回避", "Evade"), ("魔防", "Magic def."),
    ("魔回", "Magic evade"), ("EXP", "EXP"), ("ギル", "Gil"), ("TIME", "TIME"), ("詳細", "Details"),
    ("日本語", "Japanese"), ("英語", "English"), ("ON", "ON"), ("OFF", "OFF"),
    ("↑↓ 選択  Enter 決定  Esc 戻る", "Up/Down: select  Enter: confirm  Esc: back"),
    ("←→ または Enter で変更", "Left/Right or Enter: change"),
    ("←→ ページ  ↑↓ 仲間  Esc 戻る", "Left/Right: page  Up/Down: member  Esc: back"),
    ("表示のみ・使用は準備中", "Read only; item use pending"),
    ("表示のみ・装備変更は準備中", "Read only; equip changes pending"),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True)
    parser.add_argument("--slot", type=int, choices=[0, 1], default=0)
    parser.add_argument("--map", type=int, default=102)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    oracle, mobile = Path(args.oracle).resolve(), Path(args.mobile).resolve()
    output = root / "local" / "field"
    output.mkdir(parents=True, exist_ok=True)
    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("expected clean pinned FFOracle checkout")
    jar, scratchpad = mobile / "Final_Fantasy_Legends.jar", mobile / "Scratchpads/Chapter3.sp"
    sources = [jar, scratchpad, *sorted((mobile / "Decompiled_Java_Classes").glob("class_*.java"))]
    if any(p.stat().st_size>8*1024*1024 for p in sources):
        raise ValueError("source file size budget exceeded")
    def hashes():
        return {p.relative_to(mobile).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in sources}
    before = hashes()
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.mobile import jvm as J
    from ffd.mobile.symbols import build_index
    from ffd.mobile.tables import parse_table, section
    from ffd.mobile.text import parse_sysmes
    from ffd.containers.sp import parse_sp
    from ffd.mobile.maps import map_bytes, parse_map
    from ffd.mobile.field_chara import anim_section, parse_record
    from ffd.mobile.images import entry_image
    from ffd.mobile.anim import render_frame
    from PIL import Image, ImageDraw, ImageFont
    files = parse_sp(scratchpad)
    boot = files["boot_data.dat"]
    tables = {name: parse_table(boot, name) for name in ["items", "jobs"]}
    layout = section(boot, 15)
    with zipfile.ZipFile(jar) as archive:
        if archive.getinfo("sysmes.dat").file_size>1024*1024:
            raise ValueError("system text size budget exceeded")
        sysmes = parse_sysmes(archive.read("sysmes.dat"))
    labels, positions = [], []
    english = ["Job", "Abilities", "Items", "Magic/skills", "Equipment", "Status", "Formation", "Config", "Suspend", "Save"]
    for i in range(10):
        kind, message, x, y = struct.unpack_from(">BhBh", layout, 2+12*(77+i))
        if kind != 1:
            raise ValueError("unexpected Mobile command layout")
        labels.append([sysmes[message], english[i]])
        positions.append([x, y])
    labels.extend(EXTRA_LABELS)
    if len(labels) != 51:
        raise ValueError("label schema mismatch")
    index = build_index(mobile / "Decompiled_Java_Classes")
    def field(name):
        cls, member, desc = index["fields"][name]
        return [cls, member+":"+desc]
    J.BUILD_DIR = root / "local/menu-jvm-build"
    J.ensure_built()
    instance = J.MobileJVM(jar=jar)
    timer = threading.Timer(45, instance.proc.kill); timer.start()
    try:
        instance.boot(scratchpad, seed=1, upconvert_v6=False)
        instance.step(40)
        if not instance.call("j", "q", "(I)Z", args.slot)["ret"]:
            raise ValueError("supplied Mobile save slot could not be loaded; no fabricated party fallback")
        party_side = instance.get(field("class_20.field_997"))
        party = instance.get(field("class_20.field_998"))[party_side]
        bag_side = instance.get(field("class_20.field_1006"))
        gil = instance.get(field("class_20.field_999"))[bag_side]
        counts = instance.get(field("class_20.field_1009"))
        item_order = instance.get(field("class_20.field_1010"))
        inventory = [item for item in item_order if item > 0 and counts[item] > 0]
        if set(inventory) != {i for i, count in enumerate(counts) if i > 0 and count > 0}:
            raise ValueError("incomplete original inventory ordering")
        def expand(text):
            if "<" in text:
                text = instance.call(*index["methods"]["class_20.method_1052"], text)["ret"]
            return text.replace("\r\n", "\n").replace("\r", "\n").replace("\t", " ")
        members, sprites = [], []
        animations = anim_section(boot)
        for member_id in party:
            if member_id < 0:
                continue
            raw = instance.get(field("class_20.field_993")+[member_id], depth=2)
            def value(number):
                return raw[field("class_7.field_"+str(number))[1]]
            member = {"id": member_id, "name": expand(value(171)), "job": expand(tables["jobs"][value(176)]["field_241"]),
                      "level": value(200)+1, "hp": value(201), "mp": value(202), "experience": value(177),
                      "totals": value(212), "equipment": value(181)}
            members.append(member)
            sheet = entry_image(files["chpk.dat"], value(186), value(187))
            sprites.append(render_frame(parse_record(animations, value(188)), {0: sheet}, 2, 0,
                                        origin=(16,32), size=(32,48)))
        used_items = sorted(set(inventory) | {i for member in members for i in member["equipment"] if i})
        items = [{"id": i, "count": counts[i], "name": expand(tables["items"][i]["field_256"]),
                  "description": expand(tables["items"][i]["field_257"])} for i in used_items]
        draws = instance.rng()["draws"]
    finally:
        timer.cancel()
        if instance.proc.poll() is None:
            instance.proc.kill()
        instance.close()
    location = parse_map(map_bytes(files, args.map))["name"]
    snapshot = {"labels": labels, "command_positions": positions, "location": location, "gil": gil,
                "members": members, "items": items, "inventory": inventory}
    strings = [location, *[s for pair in labels for s in pair],
               *[s for member in members for s in [member["name"],member["job"]]],
               *[s for item in items for s in [item["name"],item["description"]]]]
    characters = sorted(set("".join(strings)+string.ascii_letters+string.digits+string.punctuation+" ")-{"\n"})
    if not 1 <= len(characters) <= 4096:
        raise ValueError("glyph budget exceeded")
    font = ImageFont.truetype(str(root / "third_party/pixelmplus/PixelMplus12-Regular.ttf"), 12)
    atlas = Image.new("RGBA", (1024, ((len(characters)+63)//64)*16))
    draw = ImageDraw.Draw(atlas)
    advances = []
    for i, char in enumerate(characters):
        advance = round(font.getlength(char))
        if not 1 <= advance <= 16:
            raise ValueError("unsupported menu glyph advance")
        advances.append(advance)
        draw.text((i%64*16,i//64*16), char, font=font, fill="white")
    body = bytearray()
    def word(*values):
        body.extend(struct.pack("<"+"I"*len(values),*values))
    def text(value):
        encoded = value.encode("utf-8")
        if len(encoded)>4096 or "\0" in value:
            raise ValueError("invalid menu string")
        word(len(encoded)); body.extend(encoded)
    def surface(image):
        word(*image.size); body.extend(image.tobytes("raw","BGRA"))
    word(len(labels))
    for pair in labels:
        for value in pair:
            text(value)
    for position in positions:
        word(*position)
    text(location); word(gil,len(members))
    for member,sprite in zip(members,sprites):
        word(member["id"]); text(member["name"]); text(member["job"])
        word(member["level"],member["hp"],member["mp"],member["experience"])
        word(*member["totals"]); word(*member["equipment"]); surface(sprite)
    word(len(items))
    for item in items:
        word(item["id"],item["count"]); text(item["name"]); text(item["description"])
    word(len(inventory)); word(*inventory)
    word(len(characters))
    for char,advance in zip(characters,advances):
        word(ord(char),advance)
    surface(atlas)
    if len(body)>8*1024*1024-12:
        raise ValueError("menu bundle size budget exceeded")
    if before != hashes():
        raise ValueError("read-only source identity changed")
    bundle = b"FTMENU01" + struct.pack("<I",zlib.crc32(body)) + body
    (output / "menu.ftm").write_bytes(bundle)
    (output / "menu-reference.json").write_text(json.dumps(snapshot,ensure_ascii=True,indent=2)+"\n",encoding="utf-8")
    atlas.save(output / "menu-font.png")
    report = {"contract":"trainman/menu/read-only-v1","oracle_revision":PIN,
              "jar_sha256":before[jar.relative_to(mobile).as_posix()],
              "scratchpad_sha256":before[scratchpad.relative_to(mobile).as_posix()],
              "decompile_manifest_sha256":hashlib.sha256(json.dumps(before,sort_keys=True).encode()).hexdigest(),
              "slot":args.slot,"original_slot_loaded":True,"party_members":len(members),"inventory_entries":len(inventory),
              "item_records":len(items),"glyphs":len(characters),"bundle_sha256":hashlib.sha256(bundle).hexdigest(),
              "original_execution":"40 boot frames then slot load via pinned DoJa stub harness",
              "scratchpad_patch":J.offline_patch(J.sp_header(scratchpad)),"resource_upconversion":False,
              "oracle_rng_draws":draws,"inputs_unchanged":True,"menu_behavior_verified":False,
              "limits":"Read-only slot snapshot; native controller/layout not original-game verified; default character art"}
    (output / "menu-manifest.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report,indent=2))


if __name__ == "__main__":
    main()
