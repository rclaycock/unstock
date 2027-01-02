# SPDX-License-Identifier: GPL-3.0-or-later
"""Render a local PCM WAV through one of the effects in Unstock. No audio device or network."""
import argparse
from array import array
import math
from pathlib import Path
import subprocess
import sys
import tempfile
import wave

BINARY = Path(__file__).resolve().parent / "build" / "stack"
FAMILIES = {
    "Zoom": "valve spring63 brown tape verb trem ht spring42 harm42 zoom-trio",
    "PocketStack": "pocket-brown pocket-echo pocket-plate",
    "Stack Mini": "mini-spring mini-drum mini-oil mini-pitch spring-first brown-first",
    "Stack 6": "sine harmonic opto original brown61 black63",
}
# Keep the original family keys for callers and rate selection.
FAMILY_LABELS = {"PocketStack": "PocketStack", "Stack Mini": "Stack Mini", "Stack 6": "Stack Six"}
RATES = {name: 48000 if family == "Stack 6" else 44100
         for family, names in FAMILIES.items() for name in names.split()}


def samples(data, width, channels):
    if len(data) % (channels * width):
        raise ValueError("Incomplete PCM frame")
    divisor = 1 << (8 * width - 1)
    result = array("f")
    for i in range(0, len(data), width):
        v = int.from_bytes(data[i:i+width], "little", signed=True) / divisor
        result.append(v)
        if channels == 1:
            result.append(v)
    return result


def render(effect, src, dest, tail=2.0):
    if not BINARY.is_file():
        raise ValueError("Run make in the project directory first")
    if not math.isfinite(tail) or tail < 0:
        raise ValueError("Tail length must be finite and non-negative")
    rate = RATES[effect]
    with wave.open(str(src), "rb") as audio, tempfile.TemporaryFile() as raw:
        if audio.getframerate() != rate:
            raise ValueError(f"{effect} takes a {rate} Hz WAV")
        ch, size = audio.getnchannels(), audio.getsampwidth()
        if ch not in (1, 2) or size not in (2, 3, 4):
            raise ValueError("Use mono or stereo 16, 24 or 32 bit integer PCM")
        frames = audio.getnframes()
        if not frames:
            raise ValueError("Empty input")
        if tail > 0xffffffff / (4 * rate):
            raise ValueError("Tail too long for a RIFF WAV")
        total = frames + round(rate * tail)
        if total * 4 + 36 > 0xffffffff:
            raise ValueError("Output too long for a RIFF WAV")
        # Use a temporary stream for the effect output. Keep RAM bounded
        # and check the whole take before creating the destination file.
        with subprocess.Popen([str(BINARY), effect], stdin=subprocess.PIPE, stdout=raw) as proc:
            with proc.stdin as pipe:
                for start in range(0, frames, 8192):
                    count = min(8192, frames-start)
                    data = audio.readframes(count)
                    if len(data) != count * ch * size:
                        raise ValueError("Truncated WAV")
                    pipe.write(samples(data, size, ch).tobytes())
                zeros = total-frames + (-total) % 192
                while zeros:
                    count = min(8192, zeros)
                    pipe.write(bytes(8*count))
                    zeros -= count
            status = proc.wait()
            if status or raw.tell() != ((total+191)//192)*192*8:
                raise ValueError(f"Render failed (status {status})")
        raw.seek(0)
        peak = 0.0
        for start in range(0, total, 8192):
            block = array("f", raw.read(8*min(8192, total-start)))
            peak = max(peak, max(map(abs, block)))
        scale = min(1.0, 0.98 / peak) if peak else 1.0
        raw.seek(0)
        with open(dest, "xb") as f, wave.open(f, "wb") as out:
            out.setparams((2, 2, rate, total, "NONE", "PCM"))
            for start in range(0, total, 8192):
                block = array("f", raw.read(8*min(8192, total-start)))
                pcm = array("h", (round(x * scale * 32767) for x in block))
                out.writeframesraw(pcm.tobytes())
    return peak, scale


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter,
        epilog="\n".join(f"{FAMILY_LABELS.get(family, family)} ({RATES[names.split()[0]]} Hz)  {names}"
                         for family, names in FAMILIES.items()))
    parser.add_argument("effect", choices=RATES, metavar="EFFECT")
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--tail", type=float, default=2, help="Seconds of extra decay (default 2)")
    args = parser.parse_args()
    try:
        peak, scale = render(args.effect, args.source, args.destination, args.tail)
    except (wave.Error, ValueError, OSError, EOFError) as exc:
        sys.exit(f"Cannot render. {exc}")
    print(f"{args.destination}   peak {peak:.4f} before trim   output gain {20*math.log10(scale):.2f} dB")
