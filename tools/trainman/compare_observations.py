"""Compare local normalized captures; never reports original-game verification."""
import argparse
import json

FIELDS = {"case_id", "return", "state", "exception", "rng_draws", "clock_ms",
          "frame_digest", "display_list_digest", "audio_requests"}
CONTEXT = {"schema", "contract", "edition", "game_sha256", "oracle_revision",
           "seed", "patches", "stub_settings"}


def validate(capture):
    if set(capture) != {"context", "cases"} or set(capture["context"]) != CONTEXT:
        raise ValueError("capture/context fields differ from schema")
    context = capture["context"]
    if context["schema"] != 1 or context["edition"] != "doja":
        raise ValueError("expected normalized DoJa schema 1")
    if not isinstance(capture["cases"], list) or not capture["cases"]:
        raise ValueError("empty or invalid capture")
    ids = set()
    for case in capture["cases"]:
        if set(case) != FIELDS or not isinstance(case["case_id"], str) or not case["case_id"]:
            raise ValueError("invalid observation")
        if case["case_id"] in ids:
            raise ValueError("duplicate case")
        ids.add(case["case_id"])
        for field in ("rng_draws", "clock_ms"):
            if type(case[field]) is not int or case[field] < 0:
                raise ValueError("invalid counter")
    return {case["case_id"]: case for case in capture["cases"]}


def compare(reference, candidate):
    left, right = validate(reference), validate(candidate)
    if reference["context"] != candidate["context"] or left.keys() != right.keys():
        raise ValueError("context or case coverage mismatch")
    return [f"{case_id}:{field}" for case_id in sorted(left) for field in sorted(FIELDS)
            if json.dumps(left[case_id][field], sort_keys=True) !=
               json.dumps(right[case_id][field], sort_keys=True)]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference")
    parser.add_argument("candidate")
    args = parser.parse_args()
    try:
        with open(args.reference, encoding="utf-8") as source:
            reference = json.load(source)
        with open(args.candidate, encoding="utf-8") as source:
            candidate = json.load(source)
        differences = compare(reference, candidate)
        print(json.dumps({"differences": differences, "mobile_verified": False}))
        raise SystemExit(1 if differences else 0)
    except (ValueError, KeyError, TypeError, OSError) as error:
        parser.exit(2, f"Invalid comparison: {error}\n")
