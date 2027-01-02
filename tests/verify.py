# SPDX-License-Identifier: GPL-3.0-or-later
"""Offline impulse, envelope and file checks. All inputs generated in memory."""
import math
from array import array
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import wave

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from listen import BINARY, RATES, render
from core import coefficients, signal_plan


def run(name, inputs):
    response = subprocess.run([str(BINARY), name], input=inputs.tobytes(),
                              stdout=subprocess.PIPE, check=True)
    output = array("f", response.stdout)
    assert len(inputs) == len(output) and all(map(math.isfinite, output)), name
    return output


def impulses():
    signal = array("f", [0.25, 0] + [0.] * (384*500-2))
    tails = {}
    for name in RATES:
        output = run(name, signal)
        assert 0 < max(map(abs, output)) < 1, name
        assert output != signal, name
        if name in ("ht", "trem", "harm42", "harmonic"):
            assert not any(output[1::2]), name
        if name.startswith(("pocket-", "mini-")) or name.endswith("-first"):
            assert output[::2] == output[1::2], name
        if name in ("spring63", "spring42", "verb", "valve", "tape", "zoom-trio",
                    "pocket-echo", "pocket-plate", "mini-spring", "mini-oil",
                    "mini-drum", "mini-pitch", "spring-first", "brown-first"):
            tail = output[44100:88200:2]  # half a second to one second
            assert max(map(abs, tail)) > 1e-7, name
            if name.endswith("-first"):
                tails[name] = tail
    a, b = tails.values()
    error = math.sqrt(sum((x-y)**2 for x, y in zip(a, b))/len(a))
    assert error > 1e-6
    print(f"{len(RATES)} renders   spring order tail difference RMS {error:.8f}")


def modulation():
    # Measure how the energies of independent bass and treble tests move
    # together. Average across 100 ms windows containing whole cycles.
    def energy(freq):
        data = array("f")
        for j in range(44100*3):
            data.extend((.25*math.sin(2*math.pi*freq*j/44100), 0))
        data.extend([0.]*((-len(data)) % 384))
        y = run("ht", data)[::2]
        power = [sum(v*v for v in y[n:n+4410]) for n in range(4410, 44100*3, 4410)]
        return [v-sum(power)/len(power) for v in power]
    low, high = energy(90), energy(4000)
    corr = sum(a*b for a,b in zip(low,high))/math.sqrt(sum(a*a for a in low)*sum(b*b for b in high))
    assert corr < -.9, corr
    print(f"Zoom Stack HT   bass / treble power correlation {corr:.4f}")


def files(tmp):
    for width in (2,3,4):
        for channels in (1,2):
            src = tmp / "input.wav"
            output = tmp / f"take-{width}-{channels}.wav"
            with wave.open(str(src), "wb") as w:
                w.setparams((channels,width,44100,0,"NONE","PCM"))
                w.writeframes((bytes(width-1)+b'\x10')*channels*1234)
            render("ht", src, output, .1)
            with wave.open(str(output), "rb") as result:
                assert (result.getnchannels(), result.getsampwidth(), result.getnframes()) == (2,2,5644)
                assert any(result.readframes(1234))
    original = output.read_bytes()
    for name, exc in (("ht", FileExistsError), ("brown61", ValueError)):
        try:
            render(name, src, output, 0)
        except exc:
            pass
        else:
            raise AssertionError(name)
    assert output.read_bytes()==original
    print("WAV   six input formats, tail length, rate rejection and overwrite protection")


def tables(tmp):
    dst = tmp / "coeff.h"
    coefficients.write(dst)
    assert dst.read_bytes() == (ROOT / "core/coeff.h").read_bytes()
    def values(text):
        return [float(s) for s in re.findall(r'[-+]?\d+\.\d+e[-+]\d+', text)]
    def generate(file):
        return subprocess.check_output([sys.executable, "-B", ROOT / file], text=True)
    def same(expected, actual):
        assert len(expected)==len(actual) and len(expected)>100
        assert all(math.isclose(x,y,rel_tol=2e-6,abs_tol=1e-8) for x,y in zip(expected,actual))
    same(values(generate("stack-six/FiveTrem/curves.py")), values((ROOT/"stack-six/valve_tables.h").read_text()))
    same(values(generate("stack-six/Six/echo_curves.py")), values((ROOT/"zoom/valveecho_tables.h").read_text()))
    contour = values(generate("stack-six/Six/contour.py"))
    same(contour, values((ROOT/"stack-six/f6_trem.h").read_text())[:len(contour)])
    print("Tables   coefficients, oscillators, valve echo and contour")


def signal_layout():
    code = [22, 0, 1, 0, 4, 1, 2, 29, 2, 1, 0, 5, 99, 3]
    values = [0, 1, 0, 0]
    assert signal_plan.validate(1, values, code, 104, 3) == 100
    bad = [(values, code[:-1], 104, 3), ([math.nan]*4, code, 104, 3),
           (values, code, 105, 3), (values, code, 103, 3), (values, code, 104, 2)]
    for index, value in [(0, 34), (1, -1), (2, 4), (4, 5), (5, 0), (6, 3),
                         (11, 4), (12, 98), (13, True)]:
        changed = code.copy()
        changed[index] = value
        bad.append((values, changed, 104, 3))
    for initial, nodes, words, out in bad:
        try:
            signal_plan.validate(1, initial, nodes, words, out)
        except ValueError:
            continue
        raise AssertionError("Malformed plan accepted")
    print(f"Signal layout   two nodes and {len(bad)} rejected plans")


if __name__ == "__main__":
    signal_layout()
    impulses()
    modulation()
    with tempfile.TemporaryDirectory() as tmp:
        files(Path(tmp))
        tables(Path(tmp))

    from compare import page
    with tempfile.TemporaryDirectory() as tmp:
        for rate in (44100,48000):
            src = Path(tmp)/"source.wav"
            output = Path(tmp)/f"{rate}.html"
            with wave.open(str(src),"wb") as f:
                f.setparams((1,2,rate,0,"NONE","PCM"))
                f.writeframes(b"\x00\x10"+bytes(1024))
            page(src,output)
            text = output.read_text()
            assert "<title>Unstock | Listening room</title>" in text
            assert "<header><span>Unstock " in text
            assert ("Stack Mini" if rate == 44100 else "Stack Six") in text
            assert ("Stack HT" if rate == 44100 else "Stack harmonic") in text
            assert "__SETS__" not in text and "__RATE__" not in text and "__OPTIONS__" not in text
            assert "/*audio*/{}" not in text and text.count('"wav":') == (7 if rate==44100 else 5)
            assert str(src) not in text and "https://" not in text
    print("Listening room   two self-contained comparisons with no input paths")
