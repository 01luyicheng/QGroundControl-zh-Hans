#!/usr/bin/env python3
"""Regenerate the zh-CN regression baseline after an intentional upstream sync.

The baseline freezes the current unfinished/fake counts, whitelists the fake
entries that are intentionally left as source text, and samples every fifth
message (starting at index 0) with its location for order/location checks.

Run only after reviewing the current catalogs:

    python3 tools/i18n/gen_baseline.py
"""

import json
import os
import re
import xml.etree.ElementTree as ET

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BASE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "baseline")
TS_FILES = ["translations/qgc_source_zh_CN.ts", "translations/qgc_json_zh_CN.ts"]
CORPORA = {"px4": "src/MAVLink/statustext_px4.json"}
SAMPLE_STRIDE = 5


def parse_ts(rel):
    root = ET.parse(os.path.join(REPO, rel)).getroot()
    seq = []
    for ctx in root.findall("context"):
        cname = ctx.findtext("name", "")
        for msg in ctx.findall("message"):
            src = msg.findtext("source") or ""
            trn = msg.find("translation")
            zh = (trn.text or "") if trn is not None else ""
            unfinished = trn is not None and trn.get("type") == "unfinished"
            locs = [[loc.get("filename"), loc.get("line")] for loc in msg.findall("location")]
            seq.append(
                {"ctx": cname, "src": src, "zh": zh.strip(), "unfinished": unfinished, "locs": locs}
            )
    return seq


def main():
    baseline = {"files": {}, "order_sample": {}, "statustext_corpora": {}}

    for rel in TS_FILES:
        seq = parse_ts(rel)
        unfinished = sum(1 for e in seq if e["unfinished"])
        fake = [
            (e["ctx"], e["src"])
            for e in seq
            if not e["unfinished"]
            and e["zh"] == e["src"].strip()
            and re.search(r"[A-Za-z]{2}", e["src"])
        ]
        baseline["files"][rel] = {"total": len(seq), "unfinished": unfinished, "fake": fake}
        baseline["order_sample"][rel] = [
            [e["ctx"], e["src"], e["locs"]] for e in seq[::SAMPLE_STRIDE]
        ]
        print(
            f"{rel}: total={len(seq)} unfinished={unfinished} fake={len(fake)} "
            f"sample={len(baseline['order_sample'][rel])}"
        )

    for name, rel in CORPORA.items():
        try:
            with open(os.path.join(REPO, rel), encoding="utf-8") as fh:
                baseline["statustext_corpora"][name] = len(json.load(fh))
        except (OSError, ValueError) as exc:
            raise SystemExit(f"cannot read corpus {rel}: {exc}") from exc

    out = os.path.join(BASE, "qgc_ts_baseline.json")
    with open(out, "w", encoding="utf-8") as fh:
        json.dump(baseline, fh, ensure_ascii=False, indent=2)
        fh.write("\n")
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
