"""Prepare one local Mobile exploration scene; copyrighted output stays under local/."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import zlib
from mobile_oracle_smoke import PIN


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--scratchpad", required=True)
    parser.add_argument("--map", type=int, default=102)
    parser.add_argument("--jar", help="explicit Mobile JAR, needed only for system-text references")
    parser.add_argument("--output", help="output directory (default local/field)")
    parser.add_argument("--expand-member-names", action="store_true",
                        help="resolve <chaN> with default chara_set names, as the native builder does (MEDIUM)")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    output = Path(args.output).resolve() if args.output else root / "local" / "field"
    oracle, scratchpad = Path(args.oracle).resolve(), Path(args.scratchpad).resolve()
    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("expected clean pinned FFOracle checkout")
    if scratchpad.stat().st_size > 8 * 1024 * 1024:
        raise ValueError("scratchpad size budget exceeded")
    source_hash = hashlib.sha256(scratchpad.read_bytes()).hexdigest()
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.containers.sp import parse_sp
    from ffd.mobile.maps import map_bytes, parse_map, parse_capk
    from ffd.tilesets.parser import MobileTilesetResolver
    from ffd.mobile.field_chara import anim_section, parse_record, chara_set_users
    from ffd.mobile.images import entry_image
    from ffd.mobile.anim import render_frame
    from ffd.mobile.tables import parse_names
    from PIL import Image, ImageDraw, ImageFont
    files = parse_sp(scratchpad)
    record = map_bytes(files, args.map)
    if record is None:
        raise ValueError("map missing from selected recovery")
    scene = parse_map(record)
    w, h = scene["w"], scene["h"]
    if not 1 <= w <= 128 or not 1 <= h <= 128 or scene["flags"] & 2048:
        raise ValueError("prototype supports bounded 2D maps only")
    resolver = MobileTilesetResolver(files)
    sheets = [resolver.get(tile, pal) if tile >= 0 else None for tile, pal in zip(scene["tilesets"], scene["palettes"])]
    attributes = [parse_capk(files["capk.dat"], tile, slot)["tiles"] if tile >= 0 else None
                  for slot, tile in enumerate(scene["tilesets"])]
    layers = []
    for layer_index, cells in enumerate(scene["layers"]):
        image = Image.new("RGBA", (w * 16, h * 16), (0,0,0,255) if layer_index == 0 else (0,0,0,0))
        if cells:
            for index, tile in enumerate(cells):
                sheet = sheets[tile >> 8]
                if sheet is None:
                    raise ValueError("tileset unavailable")
                x, y = (tile & 255) % 16 * 16, (tile & 255) // 16 * 16
                image.alpha_composite(sheet.crop((x,y,x+16,y+16)), (index % w * 16,index // w * 16))
        layers.append(image)
    # Deliberately narrow prototype policy: use layer-0 chip pass bits and check
    # both sides of each cardinal edge. Elevation, triggers and script state await VM integration.
    masks = bytes(attributes[tile >> 8][tile & 255][1] & 15 for tile in scene["layers"][0])
    animation_data = anim_section(files["boot_data.dat"])
    def sprite(record_id, sheet_id, palette, animation, frame=0):
        decoded = parse_record(animation_data, record_id)
        sheet = entry_image(files["chpk.dat"], sheet_id, palette)
        if sheet is None:
            raise ValueError("character sheet missing")
        return render_frame(decoded, {0: sheet}, animation, frame, origin=(16,32), size=(32,48))
    member = chara_set_users(files["chara_set.dat"])[4]
    atlas = Image.new("RGBA", (160,192), (0,0,0,0))
    for direction in range(4):
        atlas.alpha_composite(sprite(member["record"],member["sheet"],member["palette"],1+direction), (0,direction*48))
        for frame in range(4):
            atlas.alpha_composite(sprite(member["record"],member["sheet"],member["palette"],5+direction,frame), ((frame+1)*32,direction*48))
    font = ImageFont.truetype(str(root / "third_party/pixelmplus/PixelMplus12-Regular.ttf"), 12)
    def panel(text, height):
        image = Image.new("RGBA", (240,height), (13,24,52,240))
        draw = ImageDraw.Draw(image)
        draw.rectangle((0,0,239,height-1), outline=(160,181,215,255))
        y = 5
        for paragraph in text.split("\n"):
            line = ""
            for char in paragraph:
                if draw.textlength(line+char,font=font) > 226:
                    draw.text((7,y),line,font=font,fill="white"); y += 14; line = ""
                line += char
            draw.text((7,y),line,font=font,fill="white"); y += 14
        return image
    name = panel(scene["name"].replace("\n"," "), 24)
    help_image = panel("FFTrainman フィールド試作版\n矢印 / WASD: 移動　Enter / Z: 調べる\nTab / X / Esc: メニュー\nR: 初期位置　C: 当たり判定　H: 操作\nF10: 終了　セーブ・戦闘は準備中", 84)
    info = panel("このイベントは未対応です。\n移動と表示を確認できます。", 56)
    nothing = panel("ここには調べられる対象がありません。", 56)
    npcs = []
    for npc in scene["npcs"]:
        data = npc["record"]
        sheet_id = int.from_bytes(data[43:45],"big",signed=True)
        if data[40] > 0 and sheet_id > 0 and data[2] < w and data[3] < h:
            npcs.append((data[2], data[3], sprite(data[40],sheet_id,data[45],data[41]), npc["commands"]))
    field_text = parse_names(files["boot_data.dat"])
    system_text = None
    jar_hash = None
    if args.jar:
        import zipfile
        from ffd.mobile.text import parse_sysmes
        jar = Path(args.jar).resolve()
        if jar.stat().st_size > 8 * 1024 * 1024:
            raise ValueError("Mobile JAR size budget exceeded")
        jar_hash = hashlib.sha256(jar.read_bytes()).hexdigest()
        with zipfile.ZipFile(jar) as archive:
            if archive.getinfo("sysmes.dat").file_size > 1024 * 1024:
                raise ValueError("system text size budget exceeded")
            system_text = parse_sysmes(archive.read("sysmes.dat"))
    messages = {}
    if len(npcs)>64:
        raise ValueError("visible object budget exceeded")
    for _, _, _, commands in npcs:
        for command in commands:
            if not command or command[0] != 0:
                continue
            if len(command) != 7:
                raise ValueError("bad Mobile message command")
            bank, message_id = (0 if command[5] & 16 else 1), int.from_bytes(command[1:3],"big",signed=True)
            if message_id < 0:
                raise ValueError("negative message reference")
            if bank == 0:
                text, speaker = field_text[message_id]
            else:
                if system_text is None:
                    raise ValueError("system text needs an explicit --jar; no fallback is permitted")
                text, speaker = system_text[message_id], ""
            combined = ((speaker + "\n") if speaker else "") + text
            if "<" in combined or ">" in combined:
                if not args.expand_member_names:
                    raise ValueError("dynamic text tags need runtime resolution; refusing placeholder dialogue")
                from ffd.mobile.text import expand
                from ffd.characters.parser import parse_chara_set_mobile
                names = [r["name"] for r in parse_chara_set_mobile(files["chara_set.dat"])]
                def member(tag, number):
                    if tag != "cha" or not 0 <= number < len(names):
                        raise ValueError("tag needs game state")
                    return names[number]
                try:
                    combined = expand(combined, member)
                except ValueError:
                    continue
            lines = []
            measure = ImageDraw.Draw(info)
            for paragraph in combined.split("\n"):
                line = ""
                for char in paragraph:
                    if measure.textlength(line + char,font=font) > 226:
                        lines.append(line); line = ""
                    line += char
                lines.append(line)
            pages = [panel("\n".join(lines[start:start+3]),56) for start in range(0,len(lines),3)]
            if len(pages)>32:
                raise ValueError("message page budget exceeded")
            messages[(bank,message_id)] = pages
    if len(messages)>128:
        raise ValueError("message budget exceeded")
    spawn = (scene["entry"][1], scene["entry"][2])
    if not (spawn[0] < w and spawn[1] < h and masks[spawn[1]*w+spawn[0]]):
        raise ValueError("default prototype spawn is not walkable")
    output.mkdir(parents=True, exist_ok=True)
    body = bytearray(struct.pack("<IIII",w,h,*spawn)) + masks
    def surface(image):
        body.extend(struct.pack("<II", *image.size)); body.extend(image.tobytes("raw","BGRA"))
    for image in (*layers,atlas,name,help_image,info,nothing):
        surface(image)
    body.extend(struct.pack("<I",len(npcs)))
    for x,y,image,_ in npcs:
        body.extend(struct.pack("<II",x,y)); surface(image)
    body.extend(struct.pack("<I",len(npcs)))
    for _,_,_,commands in npcs:
        if len(commands)>1024:
            raise ValueError("event command budget exceeded")
        body.extend(struct.pack("<I",len(commands)))
        for command in commands:
            if not 1<=len(command)<=255:
                raise ValueError("event command length out of range")
            body.extend(struct.pack("<I",len(command))); body.extend(command)
    body.extend(struct.pack("<I",len(messages)))
    for (bank,message_id),pages in sorted(messages.items()):
        body.extend(struct.pack("<III",bank,message_id,len(pages)))
        for image in pages:
            surface(image)
    bundle = b"FTFIELD2" + struct.pack("<I",zlib.crc32(body)) + body
    (output / "scene.ftf").write_bytes(bundle)
    preview = Image.alpha_composite(*layers)
    preview.save(output / "map.png"); atlas.save(output / "avatar.png")
    report = {"map_id":args.map,"scratchpad_sha256":source_hash,"oracle_revision":PIN,
              "bundle_sha256":hashlib.sha256(bundle).hexdigest(),"grid":[w,h],"spawn":list(spawn),
              "visible_objects":len(npcs),"avatar_member":4,"collision_policy":"provisional layer-0 cardinal pass bits",
              "script_vm":"bounded native subset, interaction activation provisional",
              "messages":len(messages),"dialogue_rendering":"offline original text, prototype layout","audio":False,
              "inputs_unchanged":hashlib.sha256(scratchpad.read_bytes()).hexdigest()==source_hash}
    if args.jar:
        report["jar_sha256"] = jar_hash
        report["inputs_unchanged"] &= hashlib.sha256(jar.read_bytes()).hexdigest()==jar_hash
    (output / "manifest.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report,indent=2))
    if not report["inputs_unchanged"]:
        raise RuntimeError("source changed")


if __name__ == "__main__":
    main()
