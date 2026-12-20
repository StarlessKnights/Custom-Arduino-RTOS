#!/usr/bin/env python3
"""Analyze a raw telemetry task stack dump (telemetry_stack.bin).

The telemetry task keeps a ring buffer of 240 LogSample {uint32 tick; int32 distanceMm}
on its stack. This script:
  * reports stack high-water mark (stack grows down; untouched words are 0),
  * locates the ring buffer by finding the longest run of records whose ticks
    are (circularly) increasing,
  * decodes samples in chronological order and prints distance stats.

Usage: analyze_telemetry.py [file] [--stack-bytes 2048] [--csv out.csv] [--all]
                            [--plot out.png | --show]   (plots need matplotlib)
"""
import argparse
import struct
import statistics

SAMPLES = 240
REC = 8
NO_READING = -1


def words(data):
    return struct.unpack_from(f"<{len(data) // 4}I", data)


def stack_usage(data, stack_bytes):
    """The stack occupies [0, stack_bytes) of the dump and grows down from the
    top, so usage = distance from the top to the lowest non-zero byte."""
    region = data[:stack_bytes]
    first = next((i for i, b in enumerate(region) if b), len(region))
    first -= first % 4
    # r4-r11 are often 0, which makes the first non-zero byte an over-estimate of
    # the free space. The saved context is [r4-r11][EXC_RETURN]..., so if we can
    # find EXC_RETURN, the real saved SP is 32 bytes below it.
    for off in range(first, len(region) - 3, 4):
        w = struct.unpack_from("<I", region, off)[0]
        if w in (0xFFFFFFFD, 0xFFFFFFED, 0xFFFFFFE9, 0xFFFFFFF9, 0xFFFFFFF1, 0xFFFFFFE1):
            first = max(off - 32, 0)
            fpu = w & 0x10 == 0
            print(f"saved context: EXC_RETURN=0x{w:08X} @ 0x{off:04x} -> saved SP 0x{first:04x}, "
                  f"{'FPU (extended) frame' if fpu else 'basic frame, no FPU state'}")
            break
    return first, len(region) - first


def find_buffer(data):
    """Find the longest chain of 8-byte records whose ticks rise by 1..1000.

    Returns (offset, count). Stack frames/saved registers around the buffer
    rarely form long chains like this, so the longest chain is the log.
    """
    best_off, best_len = None, 0
    for align in (0, 4):
        n = (len(data) - align) // REC
        recs = struct.unpack_from(f"<{n * 2}I", data, align)
        ticks = recs[0::2]
        i = 0
        while i < n:
            j = i
            while j + 1 < n and 0 < ticks[j + 1] - ticks[j] <= 1000:
                j += 1
            if j - i + 1 > best_len:
                best_off, best_len = align + i * REC, j - i + 1
            i = j + 1
    return best_off, best_len


def decode(data, off, count):
    out = []
    for i in range(count):
        tick, dist = struct.unpack_from("<Ii", data, off + i * REC)
        out.append((i, tick, dist))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("file", nargs="?", default="telemetry_stack.bin")
    ap.add_argument("--csv", help="write decoded samples to CSV")
    ap.add_argument("--stack-bytes", type=int, default=2048,
                    help="size of the task stack (Task<N>); the dump may be larger")
    ap.add_argument("--plot", metavar="PNG", help="save a plot to PNG")
    ap.add_argument("--show", action="store_true", help="show the plot in a window")
    ap.add_argument("--all", action="store_true", help="print every sample")
    a = ap.parse_args()

    data = open(a.file, "rb").read()
    print(f"file: {a.file}  size: {len(data)} B ({len(data) // 4} words)")

    sb = min(a.stack_bytes, len(data))
    first, used = stack_usage(data, sb)
    print(f"stack: {sb} B at dump[0:0x{sb:x}] (rest of dump is outside the stack)")
    print(f"stack high-water: {used} B used ({100 * used / sb:.1f}%), "
          f"{sb - used} B free, lowest touched @ 0x{first:04x}")

    off, count = find_buffer(data)
    if off is None or count < 3:
        print("no log samples found")
        return
    print(f"log samples: {count} records @ 0x{off:04x}..0x{off + count * REC:04x} "
          f"(buffer capacity {SAMPLES}, {'FULL/wrapped?' if count >= SAMPLES else 'not yet full'})")

    samples = decode(data, off, count)
    if not samples:
        print("ring buffer empty")
        return

    valid = [(t, d) for _, t, d in samples if d != NO_READING]
    print(f"samples written: {len(samples)}  valid: {len(valid)}  "
          f"no-reading (-1): {len(samples) - len(valid)}")
    t0, t1 = samples[0][1], samples[-1][1]
    steps = [b[1] - a_[1] for a_, b in zip(samples, samples[1:])]
    if steps:
        print(f"ticks: {t0}..{t1}  (span {t1 - t0})  "
              f"step min/median/max: {min(steps)}/{statistics.median(steps)}/{max(steps)}")
    if valid:
        ds = [d for _, d in valid]
        print(f"distance mm: min {min(ds)}  max {max(ds)}  "
              f"mean {statistics.mean(ds):.1f}  last {valid[-1][1]}")

    print(f"inferred logIndex: {count % SAMPLES}")
    buf_end = off + SAMPLES * REC
    print(f"full ring buffer: 0x{off:04x}..0x{buf_end:04x} = {SAMPLES * REC} B "
          f"({100 * SAMPLES * REC / sb:.0f}% of the stack); "
          f"other frames/context: {used - SAMPLES * REC} B")

    rows = samples if a.all else samples[:5] + samples[-5:]
    print("\nslot   tick   distance_mm" + ("" if a.all else "   (first/last 5; --all for everything)"))
    for slot, tick, dist in rows:
        print(f"{slot:4d} {tick:6d}   {'-' if dist == NO_READING else dist}")

    if a.csv:
        with open(a.csv, "w") as f:
            f.write("slot,tick,distance_mm\n")
            for slot, tick, dist in samples:
                f.write(f"{slot},{tick},{dist}\n")
        print(f"\nwrote {a.csv}")

    if a.plot or a.show:
        plot(samples, off, first, sb, a.plot, a.show)


def plot(samples, off, first, sb, out, show):
    try:
        import matplotlib
        if not show:
            matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        raise SystemExit("plotting needs matplotlib: pip install matplotlib")

    ticks = [t for _, t, _ in samples]
    dist = [d for _, _, d in samples]
    valid = [(t, d) for t, d in zip(ticks, dist) if d != NO_READING]
    ds = [d for _, d in valid]

    fig, ax = plt.subplots(3, 1, figsize=(10, 9),
                           gridspec_kw={"height_ratios": [3, 1.5, 1]})

    # 1) distance over time, no-reading samples shaded
    ax[0].plot(*zip(*valid), marker=".", lw=1)
    for t, d in zip(ticks, dist):
        if d == NO_READING:
            ax[0].axvspan(t - 50, t + 50, color="red", alpha=0.15, lw=0)
    ax[0].set(title="Distance over time (red = no reading, -1)",
              xlabel="tick", ylabel="distance (mm)")
    ax[0].grid(alpha=0.3)

    # 2) histogram of valid readings
    ax[1].hist(ds, bins=30)
    ax[1].set(title="Distance distribution", xlabel="mm", ylabel="samples")

    # 3) stack map: [0, sb) with the top at the right (stack grows down/left)
    buf_end = off + SAMPLES * REC
    written_end = off + len(samples) * REC
    segs = [(0, first, "#dddddd", "never touched"),
            (first, off - first, "#f4a261", "context/frames"),
            (off, written_end - off, "#2a9d8f", "log (written)"),
            (written_end, buf_end - written_end, "#a8dadc", "log (not yet written)"),
            (buf_end, sb - buf_end, "#f4a261", "frames/locals")]
    for x, w, c, label in segs:
        if w > 0:
            ax[2].barh(0, w, left=x, color=c, label=f"{label} ({w} B)")
    ax[2].set(title=f"Stack map ({sb} B, bottom=0 / top={sb})", yticks=[], xlim=(0, sb),
              xlabel="byte offset")
    ax[2].legend(ncol=3, fontsize=8, loc="upper center", bbox_to_anchor=(0.5, -0.4))

    fig.tight_layout()
    if out:
        fig.savefig(out, dpi=130)
        print(f"wrote {out}")
    if show:
        plt.show()


if __name__ == "__main__":
    main()
