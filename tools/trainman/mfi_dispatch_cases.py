"""Asset-free scheduler cases shared by regression and independent comparison tools."""
import struct


def note(delta=1, pitch=0, gate=1):
    return bytes([delta, pitch, gate])


def dd(delta=0, slot=0, operation=0, repeats=0):
    return bytes([delta, 255, 221, (slot << 6) | (repeats << 2) | operation])


def end(delta=0):
    return bytes([delta,255,223,0])


def mfi(*tracks, note_extra=0):
    header = (b"vers\x00\x040500" + b"note\x00\x02" + struct.pack(">H", note_extra)
              + b"exst\x00\x02\x00\x00")
    body = struct.pack(">HBBB", 3 + len(header), 1, 1, len(tracks)) + header
    body += b"".join(b"trac" + struct.pack(">I", len(track)) + track for track in tracks)
    return b"melo" + struct.pack(">I", len(body)) + body


def reference_cases():
    return {
        "finite": mfi(dd() + note() + dd(1, operation=1, repeats=2) + end(1)),
        "cross_track": mfi(dd(1) + note() + dd(2, operation=1, repeats=1) + end(1), note(2) + note(2) + end(1)),
        "nested": mfi(dd() + note() + dd(slot=1) + note() + dd(1, slot=1, operation=1, repeats=1)
                      + dd(1, operation=1, repeats=1) + end(1)),
        "crossing": mfi(dd() + note() + dd(slot=1) + note() + dd(1, operation=1, repeats=1)
                        + note() + dd(1, slot=1, operation=1, repeats=1) + end(1)),
        "zero_duration": mfi(dd() + dd(operation=1, repeats=1), note(0) + end()),
        "nonzero_track_ignored": mfi(end(4), dd() + note() + dd(1, operation=1, repeats=1) + end(1)),
        "missing_start": mfi(dd(operation=1, repeats=1) + note() + end()),
        "infinite": mfi(dd() + note() + dd(1, operation=1) + end(1)),
    }
