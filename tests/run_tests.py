"""Runs judge-mode integration tests against build/game.exe."""

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "build" / "game.exe"
CASES_DIR = Path(__file__).resolve().parent / "judge_cases"

EXPECTED = {
    "01_pvp_x_win.txt": {"rc": 0, "exact": "0 5"},
    "02_pvp_o_win.txt": {"rc": 0, "exact": "1 6"},
    "03_pvp_draw.txt": {"rc": 0, "exact": "-1 9"},
    "04_pve_5x5.txt": {"rc": 0, "regex": r"^(-1|0|1) ([1-9]|1[0-9]|2[0-5])$"},
    "05_eve_med_vs_hard.txt": {"rc": 0, "regex": r"^(-1|0|1) ([1-9]|1[0-9]|2[0-5])$"},
    "06_eve_11x11.txt": {"rc": 0, "regex": r"^(-1|0|1) ([1-9][0-9]*)$"},
    "07_truncated_eof.txt": {"rc": 1, "expect_empty_stdout": True},
}


def main() -> int:
    if not EXE.exists():
        print(f"ERROR: executable not found at {EXE}", file=sys.stderr)
        return 1

    passed = 0
    failed = 0

    for name, spec in sorted(EXPECTED.items()):
        case_path = CASES_DIR / name
        try:
            proc = subprocess.run(
                [str(EXE), "-j", "-l", "", "-i", str(case_path)],
                capture_output=True,
                text=True,
                timeout=5,
            )
        except subprocess.TimeoutExpired:
            print(f"[FAIL] {name}: timed out (possible infinite loop)")
            failed += 1
            continue

        out = proc.stdout.strip()
        ok = proc.returncode == spec["rc"]
        if ok and "exact" in spec:
            ok = out == spec["exact"]
        if ok and "regex" in spec:
            ok = re.fullmatch(spec["regex"], out) is not None
        if ok and spec.get("expect_empty_stdout"):
            ok = out == ""

        if ok:
            print(f"[PASS] {name}: rc={proc.returncode}, stdout={out!r}")
            passed += 1
        else:
            print(f"[FAIL] {name}: rc={proc.returncode} (expected {spec['rc']}), stdout={out!r}, stderr={proc.stderr.strip()!r}")
            failed += 1

    print(f"\nJudge tests passed: {passed}, failed: {failed}")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
