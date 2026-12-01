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
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    output = root / "local" / "field"
    oracle, scratchpad = Path(args.oracle).resolve(), Path(args.scratchpad).resolve()
    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("expected clean pinned FFOracle checkout")
    source_hash = hashlib.sha256(scratchpad.read_bytes()).hexdigest()
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.containers.sp import parse_sp
    from ffd.mobile.maps import map_bytes, parse_map, parse_capk
    from ffd.tilesets.parser import MobileTilesetResolver
    from ffd.mobile.field_chara import anim_section, parse_record, chara_set_users
    from ffd.mobile.images import entry_image
    from ffd.mobile.anim import render_frame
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
    help_image = panel("FFTrainman フィールド試作版\n矢印 / WASD: 移動　Enter / Z: 調べる\nR: 初期位置　C: 当たり判定　H: 操作\nマップ移動・戦闘・会話は準備中", 84)
    info = panel("このオブジェクトのイベントは未実装です。\n移動と表示を確認できます。", 56)
    nothing = panel("ここには調べられる対象がありません。", 56)
    npcs = []
    for npc in scene["npcs"]:
        data = npc["record"]
        sheet_id = int.from_bytes(data[43:45],"big",signed=True)
        if data[40] > 0 and sheet_id > 0 and data[2] < w and data[3] < h:
            npcs.append((data[2], data[3], sprite(data[40],sheet_id,data[45],data[41])))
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
    for x,y,image in npcs:
        body.extend(struct.pack("<II",x,y)); surface(image)
    bundle = b"FTFIELD1" + struct.pack("<I",zlib.crc32(body)) + body
    (output / "scene.ftf").write_bytes(bundle)
    preview = Image.alpha_composite(*layers)
    preview.save(output / "map.png"); atlas.save(output / "avatar.png")
    report = {"map_id":args.map,"scratchpad_sha256":source_hash,"oracle_revision":PIN,
              "bundle_sha256":hashlib.sha256(bundle).hexdigest(),"grid":[w,h],"spawn":list(spawn),
              "visible_objects":len(npcs),"avatar_member":4,"collision_policy":"provisional layer-0 cardinal pass bits",
              "script_vm":False,"dialogue":False,"audio":False,
              "inputs_unchanged":hashlib.sha256(scratchpad.read_bytes()).hexdigest()==source_hash}
    (output / "manifest.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report,indent=2))
    if not report["inputs_unchanged"]:
        raise RuntimeError("source changed")


if __name__ == "__main__":
    main()
