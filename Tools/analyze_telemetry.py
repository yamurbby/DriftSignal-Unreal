#!/usr/bin/env python3
"""Summarize a DRIFT//SIGNAL telemetry CSV. Python 3 stdlib only."""

import csv
import statistics
import sys
from pathlib import Path

LOW_SPEED_KMH = 5.0
THROTTLE_HELD = 0.5


def load_rows(path):
    with path.open(newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def number(row, key, default=0.0):
    text = row.get(key, "")
    if text is None or text == "":
        return default
    return float(text)


def slip_for_max(row):
    if number(row, "speed_kmh") < LOW_SPEED_KMH:
        return None
    return abs(number(row, "slip_deg"))


def end_state_after(rows, last_index):
    if last_index + 1 < len(rows):
        return rows[last_index + 1].get("state", "")
    return rows[last_index].get("state", "")


def drift_spans(rows):
    """Return (first_index, last_index) for each drift. Prefer drift_id when the file has it."""
    if rows and "drift_id" in rows[0]:
        spans = []
        current_id = 0
        start = None
        for index, row in enumerate(rows):
            drift_id = int(number(row, "drift_id"))
            if drift_id > 0:
                if drift_id != current_id:
                    if start is not None:
                        spans.append((start, index - 1))
                    current_id = drift_id
                    start = index
            elif start is not None:
                spans.append((start, index - 1))
                current_id = 0
                start = None
        if start is not None:
            spans.append((start, len(rows) - 1))
        return spans

    spans = []
    start = None
    for index, row in enumerate(rows):
        if row.get("state") == "DRIFT":
            if start is None:
                start = index
        elif start is not None:
            spans.append((start, index - 1))
            start = None
    if start is not None:
        spans.append((start, len(rows) - 1))
    return spans


def bands_visited(rows, start, end):
    seen = []
    for row in rows[start:end + 1]:
        band = row.get("band", "")
        if band and band not in ("None", "OVER") and band not in seen:
            seen.append(band)
    return seen


def habit_line(label, rows):
    if not rows:
        return "%s: no rows" % label
    handbrake = sum(1 for row in rows if number(row, "handbrake") >= 1.0)
    throttles = [number(row, "throttle_input") for row in rows]
    held = sum(1 for value in throttles if value > THROTTLE_HELD)
    count = len(rows)
    return (
        "%s: handbrake on %.0f%% of rows, mean throttle %.2f, throttle > %.1f on %.0f%% of rows"
        % (label, 100.0 * handbrake / count, statistics.fmean(throttles), THROTTLE_HELD, 100.0 * held / count)
    )


def signal_lines(rows):
    if not rows or "signal_id" not in rows[0]:
        return ["signals: csv has no signal_id column"]

    dts = []
    for index, row in enumerate(rows):
        if index + 1 < len(rows):
            dts.append(max(0.0, number(rows[index + 1], "time") - number(row, "time")))
        elif dts:
            dts.append(dts[-1])
        else:
            dts.append(0.0)

    order = []
    stats = {}
    for index, row in enumerate(rows):
        signal_id = (row.get("signal_id") or "").strip()
        if signal_id in ("", "None"):
            continue
        if signal_id not in stats:
            order.append(signal_id)
            stats[signal_id] = {"inside": 0.0, "drifting": 0.0, "max_clarity": 0.0, "bands": {}}
        item = stats[signal_id]
        dt = dts[index]
        item["inside"] += dt
        item["max_clarity"] = max(item["max_clarity"], number(row, "clarity"))
        if row.get("state") == "DRIFT":
            item["drifting"] += dt
            band = row.get("band") or "None"
            item["bands"][band] = item["bands"].get(band, 0.0) + dt

    if not order:
        return ["signals: no signal_id samples"]

    lines = ["signals:"]
    for signal_id in order:
        item = stats[signal_id]
        band_bits = []
        for band, seconds in item["bands"].items():
            share = 100.0 * seconds / item["drifting"] if item["drifting"] > 0.0 else 0.0
            band_bits.append("%s %.0f%%" % (band, share))
        band_text = ", ".join(band_bits) if band_bits else "no drift inside"
        lines.append(
            "  %s  inside %.1fs  drifting %.1fs  max clarity %.0f%%  drift bands %s"
            % (signal_id, item["inside"], item["drifting"], item["max_clarity"] * 100.0, band_text)
        )
    return lines


def analyze(path):
    rows = load_rows(path)
    lines = ["file: %s" % path.name, "rows: %d" % len(rows)]
    if not rows:
        lines.append("no samples")
        return "\n".join(lines)

    drifts = []
    for start, end in drift_spans(rows):
        sample = rows[start:end + 1]
        slips = [value for value in (slip_for_max(row) for row in sample) if value is not None]
        end_state = end_state_after(rows, end)
        exit_speed = number(rows[end + 1], "speed_kmh") if end + 1 < len(rows) else number(rows[end], "speed_kmh")
        if end_state == "SPIN" and exit_speed < LOW_SPEED_KMH:
            end_state = "grip"
        drifts.append({
            "start": number(rows[start], "time"),
            "duration": number(rows[end], "time") - number(rows[start], "time"),
            "entry": number(rows[start], "speed_kmh"),
            "exit": exit_speed,
            "max_slip": max(slips) if slips else 0.0,
            "bands": bands_visited(rows, start, end),
            "end": end_state,
            "rows": sample,
        })

    lines.append("drifts: %d" % len(drifts))
    for index, drift in enumerate(drifts, start=1):
        band_text = ",".join(drift["bands"]) if drift["bands"] else "-"
        lines.append(
            "  %d  start %.2fs  duration %.2fs  entry %.0f km/h  exit %.0f km/h  max |slip| %.0f deg  bands %s  end %s"
            % (index, drift["start"], drift["duration"], drift["entry"], drift["exit"], drift["max_slip"], band_text, drift["end"])
        )

    durations = [drift["duration"] for drift in drifts]
    clean = sum(1 for drift in drifts if drift["end"] == "grip")
    spins = sum(1 for drift in drifts if drift["end"] == "SPIN")
    if durations:
        lines.append(
            "session: drifts %d  clean %d  spins %d  median %.2fs  max %.2fs"
            % (len(drifts), clean, spins, statistics.median(durations), max(durations))
        )
    else:
        lines.append("session: drifts 0  clean 0  spins 0  median 0  max 0")

    drift_rows = [row for drift in drifts for row in drift["rows"]]
    lines.append(habit_line("drift rows", drift_rows))
    lines.append(habit_line("session rows", rows))
    lines.append("|slip| samples below %.0f km/h are ignored" % LOW_SPEED_KMH)
    lines.extend(signal_lines(rows))
    return "\n".join(lines)


def newest_csv():
    found = []
    roots = [Path.cwd(), Path(__file__).resolve().parents[1]]
    for root in roots:
        folder = root / "Saved" / "Telemetry"
        if folder.is_dir():
            found.extend(folder.glob("drift_*.csv"))
    if not found:
        return None
    return max(found, key=lambda path: path.stat().st_mtime)


def main(argv):
    args = list(argv[1:])
    paths = []
    if "--latest" in args:
        args.remove("--latest")
        latest = newest_csv()
        if latest is None:
            print("no drift_*.csv under Saved/Telemetry", file=sys.stderr)
            return 1
        paths.append(latest)
    paths.extend(Path(arg) for arg in args)
    if not paths:
        print("usage: analyze_telemetry.py --latest [<csv> ...]", file=sys.stderr)
        print("       analyze_telemetry.py <csv> [<csv> ...]", file=sys.stderr)
        return 1
    exit_code = 0
    for path in paths:
        if not path.is_file():
            print("missing file: %s" % path, file=sys.stderr)
            exit_code = 1
            continue
        print(analyze(path))
        print()
    return exit_code


if __name__ == "__main__":
    sys.exit(main(sys.argv))
