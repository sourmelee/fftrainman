"""Run pinned external FFOracle read-only; outputs/build files stay in FFTrainman/local."""
import argparse
import hashlib
import io
import json
import subprocess
import sys
import threading
import zipfile
from pathlib import Path

PIN = "ead8b2c51698c78e43f06dcc869d0515239a8cd4"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()
    oracle, mobile, output = (Path(p).resolve() for p in (args.oracle, args.mobile, args.output))
    if output == oracle or oracle in output.parents or output == mobile or mobile in output.parents:
        parser.error("output must be outside read-only source directories")
    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("FFOracle must have the pinned HEAD and no tracked modifications")
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.mobile import jvm as J
    from ffd.mobile import rng as R
    from ffd.mobile.symbols import SYMBOLS
    from ffd.containers.sp import parse_sp
    output.mkdir(parents=True, exist_ok=True)
    J.BUILD_DIR = output / "jvm-build"
    J.ensure_built()
    paths = [mobile / "Final_Fantasy_Legends.jar", mobile / "Final_Fantasy_Legends.jam"]
    paths += sorted((mobile / "Scratchpads").glob("*.sp"))
    def hashes():
        return {p.relative_to(mobile).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}
    before = hashes()
    report = {"oracle_revision": PIN, "inputs": before, "frames_requested": 200,
              "seed": 1, "upconvert_v6": True, "network": "offline stub",
              "native_trainman_differential": False, "chapters": []}
    for sp in paths[2:]:
        result = {"scratchpad": sp.name, "patches": J.offline_patch(J.sp_header(sp)), "boot_step_ok": False}
        blobs = parse_sp(sp)
        result["resource_count"] = len(blobs)
        sound = blobs.get("snd.dat", b"")
        result["sound_zip_valid"] = zipfile.is_zipfile(io.BytesIO(sound)) if sound[:2] == b"PK" else None
        instance = None
        timer = None
        try:
            instance = J.MobileJVM(jar=paths[0])
            timer = threading.Timer(45, instance.proc.kill)
            timer.start()
            instance.boot(sp, seed=1)
            step = instance.step(200)
            result["boot_step_ok"] = step.get("frame") == 200 and not step.get("dead") and step.get("parked") is True
            result["step"] = step
            # Images are private diagnostics, never committed. Frame liveness alone
            # does not prove a successful title flow (the game may show an error).
            instance.screenshot(output / (sp.stem + ".png"))
            result["rng"] = instance.rng()
        except Exception as error:
            result["error_type"] = type(error).__name__
            # Full diagnostic is local only, may contain game strings.
            result["diagnostic"] = str(error)
        finally:
            if timer:
                timer.cancel()
            if instance:
                instance.proc.kill() if instance.proc.poll() is None else None
                instance.close()
        report["chapters"].append(result)
        print(f"{sp.name}: 200-frame liveness {'passed' if result['boot_step_ok'] else 'failed'}", flush=True)
    # A routine-only original-bytecode check against FFOracle's independent RNG model.
    with J.MobileJVM(jar=paths[0]) as instance:
        timer = threading.Timer(45, instance.proc.kill)
        timer.start()
        try:
            instance.load(paths[2])
            routine = SYMBOLS["rand"]
            mismatches, calls = 0, 0
            for seed in (0, 1, -1, 123456):
                instance.rng(seed=seed, reset_count=True)
                model = R.JavaRandom(seed)
                for bound in (0, 1, 2, 7, 255, 10000, 2147483647, -3):
                    observed = instance.call(routine.cls, routine.name, routine.desc, bound)["ret"]
                    expected = R.rand(model, bound)
                    mismatches += observed != expected
                    calls += 1
                mismatches += instance.rng()["draws"] != model.draws
            report["rng_contract"] = {"seeds": 4, "calls": calls, "mismatches": mismatches}
        finally:
            timer.cancel()
    report["inputs_unchanged"] = before == hashes()
    (output / "smoke.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if not report["inputs_unchanged"]:
        raise RuntimeError("input hashes changed")
    if report["rng_contract"]["mismatches"]:
        raise RuntimeError("original RNG contract mismatches")
    if not all(c["boot_step_ok"] for c in report["chapters"]):
        raise RuntimeError("chapter liveness failed; inspect local report")
    print(json.dumps({"rng_contract": report["rng_contract"], "inputs_unchanged": report["inputs_unchanged"]}))


if __name__ == "__main__":
    main()
