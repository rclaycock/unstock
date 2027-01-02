# SPDX-License-Identifier: GPL-3.0-or-later
"""Make a self-contained Unstock listening room from your own short WAV take."""
import argparse
from array import array
import base64
import io
import json
import math
from pathlib import Path
import sys
import tempfile
import wave
from listen import render, samples

PAIRS = {
    44100: [
        ("Stack Mini · Effect order", "brown-first", "spring-first", "Brown then spring",
         "Spring then Brown", "3.5 Hz · Depth 55",
         "Mute the strings and switch during the decay. In B the tremolo moves the whole reverb tail."),
        ("Zoom · Harmonic tremolo", "harm42", "ht", "Harm 42", "Stack HT", "3.49 Hz · Depth 55",
         "Listen for the middle of the chord. Harm 42 keeps the dry signal and adds a moving difference. Stack HT recombines the filtered bands."),
        ("Zoom · Echo", "tape", "valve", "StackTape+", "Valve Echo", "347 / 390 ms",
         "Compare the colour on the first pick attack, then let the repeats fade. These use different starting settings."),
    ],
    48000: [
        ("Stack Six · Vintage tremolo", "brown61", "black63", "Brown ’61", "Black ’63", "Width 65",
         "Compare the opposing bands in Brown with the optical movement in Black."),
        ("Stack Six · Harmonic tremolo", "original", "harmonic", "HT Original", "Stack harmonic", "Depth 55",
         "Try a sustained chord and listen to the middle strings as the bass recedes."),
    ],
}


def encode(blob, rate):
    with wave.open(io.BytesIO(blob), 'rb') as f:
        data = array('h', f.readframes(f.getnframes()))
    if sys.byteorder == 'big':
        data.byteswap()
    peak = max(map(abs, data))/32768
    rms = math.sqrt(sum(x*x for x in data[:rate*12])/(rate*12))/32768
    if not rms:
        raise ValueError("Silent excerpt. Pick a different start time.")
    return dict(wav=base64.b64encode(blob).decode('ascii'), peak=peak, rms=rms)


def page(source, destination, start=0):
    with wave.open(str(source), "rb") as f:
        rate = f.getframerate()
        if rate not in PAIRS or f.getnchannels() not in (1, 2) or f.getsampwidth() not in (2,3,4):
            raise ValueError("Use a 44.1 or 48 kHz mono or stereo integer PCM WAV (16, 24 or 32 bit)")
        if not math.isfinite(start) or start < 0 or start >= f.getnframes()/rate:
            raise ValueError("Start time is outside the take")
        f.setpos(int(start*rate))
        audio = samples(f.readframes(6*rate), f.getsampwidth(), f.getnchannels())
    pcm = array("h",(round(v*32767) for v in audio))
    pcm.extend(array("h",[0])*(rate*12-len(pcm)))
    with tempfile.TemporaryDirectory() as tmp:
        dry = Path(tmp)/"dry.wav"
        with wave.open(str(dry), "wb") as w:
            w.setparams((2,2,rate,0,"NONE","PCM"))
            w.writeframes(pcm.tobytes())
        full = io.BytesIO()
        with wave.open(full, "wb") as w:
            w.setparams((2,2,rate,0,"NONE","PCM"))
            w.writeframes(pcm.tobytes()+bytes(8*rate))
        data = {"dry": encode(full.getvalue(),rate)}
        gains = {"dry":1.0}
        for pair in PAIRS[rate]:
            for effect in pair[1:3]:
                out = Path(tmp)/(effect+".wav")
                _, gains[effect] = render(effect,dry,out)
                data[effect] = encode(out.read_bytes(),rate)
    target = min(.09, min(.67*x["rms"]/x["peak"] for x in data.values()))
    scale = .67 / max(x["peak"]/gains[k] for k,x in data.items())
    for key, item in data.items():
        item.update(link=target/item["rms"], raw=scale/gains[key])
    template = (Path(__file__).parent/"host/player.html.in").read_text()
    result = (template.replace("__RATE__",f"{rate/1000:g} kHz")
              .replace("__OPTIONS__", "".join(f"<option>{p[0]}</option>" for p in PAIRS[rate]))
              .replace("__SETS__",json.dumps([p[1:] for p in PAIRS[rate]]))
              .replace("/*audio*/{}",json.dumps(data)))
    with open(destination, "x", encoding="utf-8") as f:
        f.write(result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--start", type=float, default=0, help="Start in seconds")
    args = parser.parse_args()
    try:
        page(args.source, args.destination, args.start)
    except (wave.Error, ValueError, OSError, EOFError) as exc:
        sys.exit(f"Cannot build comparison. {exc}")
    print(f"Open {args.destination} locally. It contains a copy of your audio.")
