# Design a Reef Winds voice from a recording

**For an AI agent with file access, Python and audio playback.** Use this guide to turn a user-supplied recording into a playable `.reef` preset for [Reef Winds 4.2.0 on Windows x64](https://github.com/Animnia/Reef-Winds/releases/tag/v4.2.0). All four Python programs are embedded in this document.

Start with a question you can answer by listening. When the player holds a note and blows harder, **what changes first?** One voice brightens at the attack and quickly rounds off. In another, a single upper harmonic builds after the fundamental has settled. Both can have the same average spectrum. They need different responses to breath.

[Setup](#1-set-up-a-clean-workspace) · [Select notes](#2-select-the-evidence) · [Measure](#3-measure-how-the-sound-moves) · [Fit](#4-fit-two-candidates) · [Listen](#5-decide-what-to-change) · [Validate](#6-verify-the-playable-preset) · [Engine changes](#7-when-the-model-needs-to-change) · [Python source](#embedded-python-source)

## 1. Set up a clean workspace

Save the raw Markdown as `Reef-Winds-GPT.md` in a new directory. If you received it as an attachment, use that copy. Keep reference recordings, analysis data and listening comparisons local. Use the supplied audio to identify the sound and the repository to understand how the instrument produces it.

Run the blocks in one PowerShell session with Git and 64-bit Python 3.12. Only the optional engine build needs a C++ compiler. On another platform, `lab.py` can still measure the recording. Run the DLL and listening checks on a Windows host.

```powershell
$ErrorActionPreference = 'Stop'
$repo = 'https://github.com/Animnia/Reef-Winds'
$asset = "$repo/releases/download/v4.2.0/Reef-Winds-4.2.0-Windows-x64.zip"
Invoke-WebRequest -Uri $asset -OutFile release.zip
$expected = 'd948b28f36e2c854c27f83c59a7e42cb02794bc7253294d471b80797e4b7394d'
if ((Get-FileHash release.zip -Algorithm SHA256).Hash -ne $expected) {
    throw 'Unexpected release file'
}
Expand-Archive -LiteralPath release.zip -DestinationPath release
git clone --depth 1 --branch v4.2.0 "$repo.git" source
if ((git -C source rev-parse HEAD) -ne 'abc700a429522d682390a9520bc26addb01a5609') {
    throw 'Unexpected source revision'
}
py -3.12 -m venv .venv
$py = '.\.venv\Scripts\python.exe'
& $py -m pip install numpy scipy soundfile
& $py -m pip freeze | Set-Content -Encoding ascii requirements-used.txt
```

The release contains `Reef Winds 4.dll` and eleven files in `Presets`. The checkout supplies the matching source and tests. The offline renderer uses the exact `FX` layout in [Winds4.cpp](https://github.com/Animnia/Reef-Winds/blob/v4.2.0/src/Winds4.cpp). Keep the version and hash checks in place. Run Python with assertions enabled.

### Extract the programs and check the signal path

Review the [embedded source](#embedded-python-source), then run this block. It writes four files beside the guide and stops if a filename is taken.

```powershell
@'
from pathlib import Path
import re

doc = Path("Reef-Winds-GPT.md").read_text(encoding="utf-8-sig")
pattern = r"(?ms)^### (lab|voice|report|model)\.py\n\n```python\n(.*?)^```$"
blocks = re.findall(pattern, doc)
assert sorted(name for name, _ in blocks) == ["lab", "model", "report", "voice"]
for name, script in blocks:
    compile(script, name + ".py", "exec")
    assert not Path(name + ".py").exists(), name
for name, script in blocks:
    with Path(name + ".py").open("x", encoding="utf-8") as f:
        f.write(script)
'@ | & $py -
if ($LASTEXITCODE) { throw 'Check the Markdown and the working directory' }
& $py voice.py probe 04 control.wav
& $py lab.py scout control.wav 0 5
Get-Content scout.csv
```

The first three rows should have keys **60, 72 and 84**. Listen to all 8.3 seconds. Expect three swells with bite, ten separate attacks on one pitch, then a fast two-note trill. If this fails, fix the environment before fitting a voice. The offline host works without FL Studio or a controller.

## 2. Select the evidence

Listen to a complete passage in the original mix. Record the file hash, sample rate, channel count and the times where the lead enters, changes sound or drops out. Mark a sustained note, a repeated attack and a legato connection. Find a second performance of the same gesture. A feature that follows the lead across both performances is a stronger clue than a peak that coincides with one snare hit.

Use separate selections for a solo and a theme if their responses differ. Keep the time origin at the first sample of the source. Replace the filename and the 40–80 second search interval below.

```powershell
$ref = (Resolve-Path -LiteralPath '.\reference.wav').Path
Get-FileHash -LiteralPath $ref
& $py -c "import soundfile as sf, sys; print(sf.info(sys.argv[1]))" $ref
& $py lab.py scout $ref 40 80
Copy-Item -LiteralPath scout.csv -Destination picks.csv
```

The scout estimates pitch every 20 ms. It favors the center of a stereo mix and scores peaks against the first six harmonics. `frames.csv` contains fractional MIDI keys and the side-to-mid ratio. `scout.csv` groups likely steady notes. Both files are replaced on the next scan. Keep your edits in `picks.csv`.

**Review the candidates yourself.** Listen at each timestamp and inspect the fundamental and its multiples on a spectrogram. If the strongest peak is H2, check for a weaker series one octave down. For a panned lead, audition each channel separately. A smooth pitch curve across several harmonics suggests a bend. A gap and a fresh transient on the same pitch suggest another tongue attack. Save these gestures for the performance check.

Edit `picks.csv` using the following schema. Replace the example rows with observations from the recording.

```csv
start,end,key,set
1.100,1.680,60,train
4.000,4.680,72,train
7.120,7.850,84,train
12.400,13.020,72,test
```

- Times are seconds. Use one non-overlapping interval per note, 95 ms to 4 s long, with an integer center key from 48 to 96. Leave uncertain rows marked `check` to skip them.
- Aim for 15–40 clear notes across low, middle and high registers at different strengths. The program needs at least three `train` rows and one `test` row. Exclude rapid bends, ambiguous octaves and overlapping instruments from steady-state fitting.
- Reserve a separate phrase or take for `test`. Splitting one held note across both sets gives you almost identical evidence. If you tune repeatedly against the test set, reserve another untouched passage for final listening.

## 3. Measure how the sound moves

```powershell
& $py lab.py measure $ref picks.csv measured01
Get-Content measured01/notes.json -TotalCount 36
```

Use a fresh output directory for each revision. `notes.json` maps timestamps to numbered NumPy files. Each `.npz` holds one note. A weak-fundamental error gives the start time. Check the octave, the stereo position and competing instruments before choosing a replacement.

The analyzer tracks the first six partials by phase advance, then samples up to 32 multiples of the refined fundamental. At 44.1 kHz, the Hann window spans 38 ms and advances 4.76 ms per frame. A fast hop helps track motion. The window still smears short attacks. For millisecond timing, inspect the waveform and MIDI events as well.

For each partial, `M` is the complex channel average, `S` is half the channel difference, and `N` estimates interference 79 Hz to either side. The weight `g = |M|² / (|M|² + 0.6|S|² + 0.8N² + ε)` reduces the influence of stereo spill and nearby peaks. It assumes a centered lead. Check that assumption against the mix.

| Question | Evidence to inspect | Decision |
| --- | --- | --- |
| Does a bright peak follow pitch? | Compare its harmonic number and absolute frequency on different notes. | A recurring H6 suggests a partial. A peak near the same frequency suggests a resonance. |
| Is brightness tied to breath? | Compare `env` and `hi` during a swell and a release. | A delay between the curves points to a slower response. |
| Is the attack a separate event? | Compare the first six frames with the latter half of the note. Check another attack. | A repeatable burst calls for an articulation adjustment. |
| Is there a second voice? | Listen in mono. Compare `width` and the phase of adjacent partials over time. | A disappearing layer may come from detuning or stereo processing. |
| Is pitch motion intentional? | Read `cents` against the note onset and compare repeated gestures. | Preserve a one-off bend in the performance. Tune recurring vibrato in the voice. |

For example, inspect H6 only on frames where both H1 and H6 have support. Run Python snippets in the workspace with the virtual environment interpreter.

```python
import numpy as np

with np.load("measured01/000.npz") as d:
    valid = d["keep"] & d["valid"][:, 5]
    time = d["t"]
    for label, region in [("attack", time < 0.04), ("body", time >= 0.08)]:
        values = d["levels"][valid & region, 5]
        if len(values) >= 4:
            print(label, "H6 relative to H1 (dB)", np.percentile(values, [10, 50, 90]))
```

Write down two predictions before changing controls. For example, *H6 should rise late even at fixed pitch* and *a hard tongue should brighten the first 30 ms without lifting the rest of the note*. Record the timestamps that support each prediction. A missing measurement means insufficient evidence. Leave that partial alone.

## 4. Fit two candidates

Pick two starting voices by their behavior. Use the same selected notes and controller events for both. The numbers below are the one-based file prefixes under `release/Presets`.

| Starting voice | Characteristic response | Test gesture |
| --- | --- | --- |
| 01 Air Lead / 10 Manual Bite | A short reed-like edge softens into a rounded core. Bite mode differs. | Tongue, hold and apply bite. |
| 02 Glass Flute | H6 can emerge independently of the fundamental. | Increase breath slowly at a fixed pitch. |
| 03 Brass / 07 High Brass | Stacked low partials with a pressure-dependent cutoff. | Compare soft and hard attacks in two registers. |
| 04 Pulse / 08 Solo | Odd and even partials respond differently to changes in airflow. | Alternate short notes, then sustain one high note. |
| 05 Silk Lead | Upper partials follow a slower envelope. | Swell smoothly, then back off quickly. |
| 06 Open Lead | The core stays stable as stronger breath adds an edge. | Compare quiet and loud sustained notes. |
| 09 Reed Solo | Resonances move with pressure and bite. | Change bite while holding breath steady. |
| 11 Init | Direct control of twelve additive partials. | Isolate one harmonic or build a simple tone. |

```powershell
& $py voice.py fit measured01 05 v01 - 2
& $py report.py $ref measured01 v01
& $py voice.py fit measured01 01 v02 - 2
& $py report.py $ref measured01 v02
```

The five arguments after `fit` are the measurements folder, starting number or preset path, new output folder, normalized overrides file (`-` skips it) and number of correction passes. Zero passes gives a baseline. The script sets Glide and Scoop to zero before applying overrides.

**How the fit works**

1. The offline host instantiates the real DLL at 48 kHz for each note. It replays the pitch contour with a ±2 semitone wheel range and temporarily silences delayed vibrato to avoid doubling the gesture. It estimates CC2 from the tracked energy and maps the 90th percentile of each note to about 101. This preserves within-note movement. Compare different breath strengths separately.
2. Each training pass sets Space, Echo and Width to zero. The renderer measures its own output with the same analyzer used for the reference. It computes the median target-minus-render error in dB for each partial. H1 anchors the ratios.
3. For H2–H12 the update is `clip(0.45 × error, −3, +3) / 66` in normalized units. Missing and explicitly edited harmonics stay fixed. A 4 dB deficit produces a first step of +1.8 dB, or about +0.0273. Re-render after each pass because partials interact with the body and gain normalization.
4. The program saves every pass and writes the last one to `voice.reef`. It reads the file back, renders `probe.wav` with the actual performance settings, and renders each test note with the measured pitch and breath gestures. `residual.json` separates the dry training results from the test results with effects enabled.

The preset can reproduce a **response**. A particular pitch bend, the exact start of a breath or the timing of a grace note belongs to the performance. Listen to `probe.wav` and to the test notes to judge those two things separately.

## 5. Decide what to change

`report.py` writes a pair of rows per test note in `compare.csv`. Each `*-AB.wav` plays the unseparated reference, 250 ms of silence and the synth. The files use approximate RMS matching with peak protection. A loud backing band can still make the original lead sound quieter. Check the balance by ear and replay the full source phrase.

### Worked example — a flat swell

These measurements came from a held note in a local test of voice 05. The comparison used 14 training notes and 11 held-out notes.

| Measure | Reference | Synth |
| --- | ---: | ---: |
| Median upper-to-lower harmonic energy | −20.10 dB | −20.00 dB |
| Change in that ratio, 90th minus 10th percentile | 16.14 dB | 8.65 dB |
| Attack brightness above the sustained portion | 9.12 dB | 2.63 dB |

The medians differ by just 0.10 dB. The synth loses about 7.5 dB of brightness variation. Raising Shine would also brighten the already close sustain. First check for a cymbal on the attack. If the discrepancy recurs on clean notes, compare a change to Tongue against a separate change to Bloom.

```powershell
'{"Tongue":0.55}' | Set-Content -Encoding utf8 tongue.json
'{"Bloom":0.93}' | Set-Content -Encoding utf8 bloom.json
& $py voice.py fit measured01 v01/voice.reef tongueTest tongue.json 0
& $py voice.py fit measured01 v01/voice.reef bloomTest bloom.json 0
& $py report.py $ref measured01 tongueTest
& $py report.py $ref measured01 bloomTest
```

Both experiments start from the same preset and use zero additional harmonic passes. Compare the same note IDs with the unmodified candidate. A useful Tongue change should alter `front_db` most. A useful Bloom change should improve the shape of `hi` throughout the swell. Keep a change only if the improvement survives listening to other notes.

In the worked example, the Tongue edit moved attack contrast from 2.63 to 2.87 dB. The Bloom edit moved it to 2.92 dB. Both left the brightness span near 8.65 dB. Those two small edits did little to recover the missing movement. Check a second note for percussion spill and inspect the individual partials before changing the engine.

### Troubleshooting by ear

| What you hear | First experiment | Check before keeping it |
| --- | --- | --- |
| A thin center | Raise Body, then try Double separately. | Fold to mono. Check H2 and H3 at low breath. |
| A sharp edge on every note | Lower Tongue or Air. Try a longer Attack separately. | Compare a fresh attack to a slurred note. |
| A nasal band across several pitches | Adjust Edge near 3 kHz or try 09. | Follow the peak in Hz across registers. |
| A trill turns into a wave | Set Glide and Scoop to zero. Center pitch bend. | Inspect overlapping Note On and Note Off events. |
| Vibrato begins too soon | Compare a replay with VibIn off and inspect CC1. | Rate sets speed. VibIn sets amount. The onset delay lives in `timing`. |
| The lead sounds distant | Start with Space and Echo off. Add Width last. | Check whether the room belongs to the whole mix. |
| More breath changes loudness but barely alters color | Compare Breath and Bloom independently. | Measure a fixed key at multiple CC2 values. |

Here `hi_db` compares energy in H5–H12 with H1–H4. `front_db` subtracts the median of the second half of the note from the median of the first six frames. `hi_span_db` and `env_span_db` use the 90th minus the 10th percentile. Treat the vibrato estimate on short notes as a lead to check by ear.

## 6. Verify the playable preset

### Check the data before loading it

A 4.2 preset is 156 bytes. It starts with the eight ASCII bytes `REEFW400` followed by 37 little-endian 32-bit floats in [0, 1]. The indices below are zero-based. The panel uses a different order. The override names match the Python examples.

| Index | Field | Interpretation |
| --- | --- | --- |
| 0–1 | Breath, Shine | Pressure exponent `1.65 − 1.3v` and harmonic tilt around 0.5 |
| 2–3 | Glide, Bite | `320v²` ms for tied notes. Bite below 0.5 selects Auto, otherwise Manual. |
| 4–6 | Rate, Depth, Bend | `3 + 4v` Hz, bite depth, and `max(1, round(12v))` semitones |
| 7–11 | Space, Air, Level, Edge, Echo | Early reflections, air noise, output, emphasis around 3050 Hz, delay level |
| 12–13 | Attack, Release | `0.9 + 43v²` and `3 + 110v²` ms. Fast retriggers and breath cuts have additional rules. |
| 14–17 | Width, Drift, Time, Scoop | Stereo spread, pitch drift, `50 + 500v` ms, initial pitch rise |
| 18 | Source | `(factory number − 1) / 10`. Choose a discrete model with the starting preset. |
| 19–30 | H1 through H12 | Displayed dB = `66v − 60`. Values below 0.0001 switch the partial off. |
| 31–36 | Body, Bloom, Tongue, Motion, Double, VibIn | Core, pressure response, attack color, internal movement, detuned layer, delayed vibrato amount |

For voices 01–10, the engine **adds a correction relative to the factory slider**. To lift H3 by 2 dB, add `2/66` to its current normalized value. Replacing the slider with an absolute measured dB value would count the underlying spectral table twice. H12 also affects H13–H32. Init uses absolute levels for twelve additive partials. Body and Double can contribute energy even after a slider is off.

### Test the gesture independently

The following example changes only breath pressure. It reads the saved preset, renders separate notes with identical velocity and prints the sustained RMS and upper-to-lower harmonic ratio. Keep the output at its natural level for this test.

```python
from pathlib import Path
import numpy as np
from scipy.signal import resample_poly
from lab import db, measure
from voice import render, unpack

preset = unpack(Path("v01/voice.reef"))
for key in (60, 72, 84):
    for cc2 in (24, 52, 84, 112, 127):
        events = [
            (0, [176, 2, cc2]),
            (0, [144, key, 105]),
            (0.9, [128, key, 0]),
            (0.901, [176, 2, 0]),
        ]
        y = render(events, preset, 1.25)
        rms = np.sqrt(np.mean(y[9600:38400] ** 2))
        d = measure(resample_poly(y, 147, 160, axis=0), 0.2, 0.8, key)
        print(key, cc2, round(db(rms), 1), round(np.median(d["hi"][d["keep"]]), 1))
```

If weak notes sound too loud, adjust Breath. If the level curve is convincing but the tone opens too little, adjust Bloom or choose a different response model. Keep the controller input fixed while comparing presets.

### Play it in FL Studio

1. Scan the official DLL as a VST2 instrument. Enable EWI-USB in FL Studio and assign the device and the plugin wrapper to the same available MIDI input port, such as 21. Use one direct USB route. Open the candidate with **OPEN**, then **SAVE AS** under a new name and reopen it. See the [setup guide](https://github.com/Animnia/Reef-Winds/blob/v4.2.0/docs/setup.md#english).
2. Watch BREATH, BITE, BEND and OUTPUT while playing. CC2 controls breath. Before any CC2 arrives the engine can use channel pressure, then velocity as a fallback. Bite uses `clamp((CC1 − 16) / 111, 0, 1)`. Auto drives cyclic vibrato. Manual lowers pitch directly.
3. Test same-key tonguing, held-key breath cuts and a trill with Glide at zero. If breath is high and output is silent, log note identity and event order. Check duplicate routes, late note-offs and whether a key is still active. In [gate.h](https://github.com/Animnia/Reef-Winds/blob/v4.2.0/src/gate.h), a drop to 0–1 can close the gate. A rise to 4 or higher can retrigger a held key. Breath alone supplies no pitch.
4. Compare a complete held-out phrase from the supplied audio with the synth using the same timing. Listen for the start, release, pauses and transitions. Then play fresh notes at other pitches. If a host or controller is unavailable, identify exactly which tests used the offline renderer.

If the user also requests a performance track, keep articulation in MIDI. For a bend of `s` semitones and wheel range `R`, send `clip(round(8192 + 8192 × s / R), 0, 16383)`, low seven bits first. Center the wheel between independent gestures. Preserve CC2 valleys between repeated attacks. For a slur, press the next key just before releasing the previous one. Reopen the DAW project and check that the controller curves survived import.

## 7. When the model needs to change

Only consider an engine change after a discrepancy repeats across several clean observations. Save the best stock-compatible preset first. **A .reef stores controls and a source index. The DLL holds the sound model.** A preset that depends on modified tables will sound different on the official DLL.

| Evidence | Where to work |
| --- | --- |
| The harmonic profile changes by register or breath strength in a way one set of sliders cannot follow. | `atlas.h` holds 33 pitch positions from MIDI 58 to 90, six layers and 32 partials per source. The layers store soft, medium, loud, attack offset and two phase components. |
| The note starts correctly but loses its internal movement. | `takes.h` holds three registers of 80 frames each. Each frame contains amplitude deviation, phase rotation and the real and imaginary side-to-mid ratios for 16 partials. |
| The right partial responds at the wrong time or the resonance follows the wrong variable. | In [express.h](https://github.com/Animnia/Reef-Winds/blob/v4.2.0/src/express.h), inspect `spectrum` and `wave4`. In `patches.h`, the columns of `timing` control vibrato delay, detuning and attack decay. |

For a controlled experiment, substitute one slot in an **isolated source copy**. Choose three clean `train` notes at least 220 ms long with more than 55% usable frames. Read the numeric file IDs from `measured01/notes.json`. The example uses files `001`, `002` and `000` with keys 70, 76 and 82. Keys below 73 use the low region, 73–78 use the middle region and 79 or higher use the high region. Replace those values with your own. Use MinGW-w64 targeting `x86_64-w64-mingw32`.

```powershell
& $py model.py measured01 05 73 79 001 002 000
if ($LASTEXITCODE) { throw 'Check the selected notes and register boundaries' }
Get-Content experimental/audit.json
& ./experimental/build.ps1 -Test
& $py voice.py fit measured01 05 custom01 - 2 --custom
& $py report.py $ref measured01 custom01
& $py voice.py probe custom01/voice.reef custom01/check.wav --custom
```

The table builder pools notes within three semitones of each pitch node. It requires three notes and 45 usable sustain frames for a partial. It retains the existing phase when the observations disagree. For each register, it removes the common pitch phase, smooths relative motion, then resamples that motion to 80 frames. The program verifies that the other nine slots stay intact. Inspect `audit.json` to see which nodes changed. Uncovered nodes still use the starting voice.

Compare stock and experimental builds with identical MIDI. If only H6 should open late, change the slow envelope for H6 and retest. If a peak stays fixed in Hz as the player moves up an octave, change the frequency-dependent resonance. Rebuild with `-Test` after each change. The repository tests cover gate behavior and menu layout. Judge the sound separately.

The experimental build shares the official VST identity and original menu labels. Keep it in the offline host. Leave installed instruments and existing sessions untouched. Archive the experiment before making another copy in `experimental`.

## 8. Deliver a reproducible result

Give the user the selected preset, a short render made from that saved file, the required DLL version, the useful register and any remaining audible difference. Identify the control gestures that bring out the intended sound. If a custom build is essential, include its matching source changes, build instructions and license, and label the dependency clearly.

Keep a local record of the reference hash, selected time ranges, train/test split, preset and DLL hashes, exact commands and one sentence per experiment explaining what changed by ear. Distinguish measured properties from inferred breath and inferred bite. If you could only measure the audio, state which listening checks remain.

## Embedded Python source

The extraction block reads the four code fences below from the raw Markdown. Keep their headings and filenames intact.

<details>
<summary>Find candidate notes and measure partials</summary>

### lab.py

```python
"""Find stable candidates and measure pitch-following partials."""

import csv
import hashlib
import json
import math
import sys
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy.fft import rfft
from scipy.ndimage import gaussian_filter1d as smooth
from scipy.signal import find_peaks, resample_poly

S = 44100


def db(x):
    return 20 * np.log10(np.maximum(abs(x), 1e-8))


def hz(k):
    return 440 * 2 ** ((k - 69) / 12)


def read(path):
    x, s = sf.read(path, always_2d=True, dtype="float32")
    assert x.shape[1] in (1, 2) and np.isfinite(x).all() and np.std(x) > 1e-6
    if x.shape[1] == 1:
        x = np.repeat(x, 2, axis=1)
    if s != S:
        x = resample_poly(x, S // math.gcd(S, s), s // math.gcd(S, s), axis=0)
    return x


def scout(x, start, end):
    frames = []
    for t in np.arange(max(0.04, start), min(end, len(x) / S - 0.04), 0.02):
        z = rfft(
            x[round(t * S) + np.arange(-1764, 1764)] * np.hanning(3528)[:, None], 8192, axis=0
        )
        m = abs(z.mean(1))
        side = abs(z[:, 0] - z[:, 1]) / 2
        a = np.maximum(m - 0.61 * side, 0)
        peaks = find_peaks(a[:350], distance=5, height=max(1e-5, 0.045 * a.max()))[0]
        p = peaks[peaks > 25]
        if not len(p):
            continue
        q = p + np.clip(
            0.5 * (m[p + 1] - m[p - 1]) / (2 * m[p] - m[p - 1] - m[p + 1] + 1e-8), -0.5, 0.5
        )
        bins = np.rint(q[:, None] * np.arange(1, 7)).astype(int)
        h = np.maximum.reduce([a[bins + d] for d in range(-2, 3)])
        rank = h @ [1, 0.85, 0.7, 0.5, 0.35, 0.2]
        j = rank.argmax()
        frames.append(
            (t, 69 + 12 * np.log2(q[j] * S / 8192 / 440), rank[j], side[p[j]] / (m[p[j]] + 1e-6))
        )
    if not frames:
        raise ValueError("No pitch candidates")
    t, k, a, q = np.array(frames).T
    np.savetxt(
        "frames.csv",
        frames,
        delimiter=",",
        header="sec,key,score,side_ratio",
        comments="",
        fmt="%.5f",
    )
    ok = np.where((q < 0.59) & (a > np.percentile(a, 17)))[0]
    with open("scout.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["start", "end", "key", "set"])
        for ix in np.split(
            ok, 1 + np.where((np.diff(t[ok]) > 0.045) | (abs(np.diff(k[ok])) > 0.68))[0]
        ):
            if len(ix) < 5:
                continue
            w.writerow(
                [
                    round(t[ix[0]] - 0.01, 4),
                    round(t[ix[-1]] + 0.01, 4),
                    round(np.median(k[ix])),
                    "check",
                ]
            )


def measure(x, a, b, k):
    assert 0 <= a < b <= len(x) / S + 0.001 and b - a >= 0.095 and 48 <= k <= 96
    # Use absolute sample positions, including context on both sides of a note.
    centers = np.arange(round(a * S), round(b * S), 210)
    assert len(centers) < 850, "Use notes shorter than four seconds"
    n = 4096
    half = 840
    dt = 210 / S
    ix = centers[:, None] + np.arange(-half, half)
    buf = x[ix.clip(0, len(x) - 1)] * ((ix >= 0) & (ix < len(x)))[:, :, None]
    z = rfft(buf * np.hanning(half * 2)[None, :, None], n, axis=1)
    z *= np.exp(2j * np.pi * half * np.arange(n // 2 + 1) / n)[None, :, None] / half

    def at(freq):
        bins = (freq * n / S).clip(0, n // 2 - 1.01)
        i = bins.astype(int)
        t = np.arange(len(i))[:, None]
        A = z[t, i]
        B = z[t, i + 1]
        return np.where((freq <= 17700)[:, :, None], A + (bins - i)[:, :, None] * (B - A), 0)

    h = np.arange(1, 7)
    f = np.full(len(centers), hz(k))
    # Remove expected phase advance. Each partial estimates the same f0 correction.
    for _ in range(2):
        c = f[:, None] * h
        m = at(c).mean(2)
        err = np.angle(m[1:] * m[:-1].conj() * np.exp(-1j * np.pi * dt * (c[1:] + c[:-1]))) / (
            2 * np.pi * dt * h
        )
        w = np.minimum(abs(m[1:]), abs(m[:-1])) ** 2 * h * np.exp(-((err / 13) ** 2))
        diff = (w * err).sum(1) / (w.sum(1) + 1e-12)
        f += smooth(np.interp(np.arange(len(f)), np.arange(len(diff)) + 0.5, diff), 1.25)
    c = f[:, None] * np.arange(1, 33)
    z2 = at(c)
    m = z2.mean(2)
    side = (z2[:, :, 0] - z2[:, :, 1]) * 0.5
    noise = 0.5 * (abs(at(c - 79).mean(2)) + abs(at(c + 79).mean(2)))
    # Suppress energy shared with the side channel or near the partial.
    g = abs(m) ** 2 / (abs(m) ** 2 + 0.6 * abs(side) ** 2 + 0.8 * noise**2 + 1e-12)
    fg = abs(m) * g
    env = db(np.linalg.norm(fg[:, :12], axis=1))
    keep = (env > np.percentile(env, 80) - 13) & (g[:, 0] > 0.36)
    if keep.sum() < 9:
        raise ValueError("Weak fundamental or wrong octave at %.3f" % a)
    levels = db(fg) - db(fg[:, :1])
    hi = db(np.linalg.norm(fg[:, 4:12], axis=1)) - db(np.linalg.norm(fg[:, :4], axis=1))
    width = db(np.linalg.norm((side * g)[:, :8], axis=1)) - env
    cents = 1200 * np.log2(f / hz(k))
    return dict(
        t=centers / S - a,
        f=f,
        m=m,
        side=side,
        g=g,
        env=env,
        keep=keep,
        levels=levels,
        hi=hi,
        width=width,
        cents=cents,
        valid=(c <= 16500) & (g > 0.38),
    )


def profile(d):
    ix = d["keep"]
    h = d["levels"][:, :12]
    ok = d["valid"][:, :12] & ix[:, None]
    return np.array(
        [
            np.median(x[o]) if sum(o) >= max(4, 0.23 * sum(ix)) else np.nan
            for x, o in zip(h.T, ok.T, strict=True)
        ]
    )


def analyze(path, table, dest):
    x = read(path)
    with open(table, encoding="utf-8-sig") as f:
        rows = list(csv.DictReader(f))
    if sum(r["set"].strip() == "train" for r in rows) < 3 or not any(
        r["set"].strip() == "test" for r in rows
    ):
        raise ValueError("Label at least three train rows and one test row in your CSV.")
    dest.mkdir(exist_ok=False)
    notes = []
    for r in rows:
        split = r["set"].strip()
        if split not in ("train", "test"):
            continue
        a, b, k = float(r["start"]), float(r["end"]), int(r["key"])
        if any(a < r["b"] and b > r["a"] for r in notes):
            raise ValueError("Overlapping notes")
        d = measure(x, a, b, k)
        ix = d["keep"]
        file = "%03d.npz" % len(notes)
        np.savez_compressed(dest / file, **d)
        rec = dict(
            a=a,
            b=b,
            k=k,
            split=split,
            file=file,
            H=[round(v, 2) if np.isfinite(v) else None for v in profile(d)],
            high=float(np.median(d["hi"][ix])),
            high_span=float(np.ptp(np.percentile(d["hi"][ix], [10, 90]))),
            front=float(np.median(d["hi"][:6]) - np.median(d["hi"][len(ix) // 2 :])),
            width=float(np.median(d["width"][ix])),
            level=float(np.percentile(d["env"][ix], 85)),
            cents=float(np.median(d["cents"][ix])),
            usable=int(ix.sum()),
        )
        notes.append(rec)
    assert sum(r["split"] == "train" for r in notes) >= 3 and any(
        r["split"] == "test" for r in notes
    )
    (dest / "notes.json").write_text(
        json.dumps(
            dict(sha256=hashlib.sha256(Path(path).read_bytes()).hexdigest(), notes=notes),
            indent=2,
            allow_nan=False,
        )
    )
    print("Measured", len(notes), "notes in", dest)


def load(dest):
    rows = json.loads((dest / "notes.json").read_text())["notes"]
    data = []
    for row in rows:
        with np.load(dest / row["file"], allow_pickle=False) as note:
            data.append((row, dict(note)))
    return data


if __name__ == "__main__":
    op, path, *p = sys.argv[1:]
    if op == "scout":
        scout(read(path), float(p[0]), float(p[1]))
    elif op == "measure":
        analyze(path, p[0], Path(p[1]))
    else:
        raise ValueError(op)
```

</details>

<details>
<summary>Render the DLL, fit harmonics and write presets</summary>

### voice.py

```python
"""Render Reef Winds 4.2.0 on Windows x64 and fit relative harmonics."""

import ctypes as c
import hashlib
import json
import os
import struct
import sys
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy.signal import resample_poly

from lab import load, measure, profile, smooth

assert os.name == "nt" and c.sizeof(c.c_void_p) == 8
path = Path("release/Reef Winds 4.dll")
assert (
    hashlib.sha256(path.read_bytes()).hexdigest()
    == "5172c6e430640558efbf2e81e6d3d64a665eb9574c1395bc37c1adaad5c1805e"
)
if "--custom" in sys.argv:
    sys.argv.remove("--custom")
    path = Path("experimental/build/Reef Winds 4.dll")
P = c.c_void_p
I = c.c_ssize_t
F = c.c_float
N = c.c_int
invoke = c.CFUNCTYPE(I, P, N, N, I, P, F)
process = c.CFUNCTYPE(None, P, P, P, N)
setparam = c.CFUNCTYPE(None, P, N, F)
dll = c.CDLL(str(path.resolve()))
entry = dll.VSTPluginMain
entry.restype = P
entry.argtypes = [P]


def render(events, params, duration):
    """Events are sorted (seconds, [status, data1, data2]) tuples."""
    assert len(params) == 37 and np.all(np.isfinite(params))
    assert all(0 <= v <= 1 for v in params)
    assert all(0 <= t < duration and len(b) == 3 for t, b in events)
    assert all(left[0] <= right[0] for left, right in zip(events, events[1:], strict=False))
    # Offsets come from FX in src/Winds4.cpp for this Windows x64 build only.
    obj = entry(None)
    assert (
        obj and N.from_address(obj).value == 0x56737450 and N.from_address(obj + 44).value == 37
    )
    disp = invoke(c.c_void_p.from_address(obj + 8).value)
    run = process(c.c_void_p.from_address(obj + 120).value)
    setp = setparam(c.c_void_p.from_address(obj + 24).value)
    disp(obj, 0, 0, 0, None, 0)
    disp(obj, 10, 0, 0, None, 48000)
    disp(obj, 12, 0, 1, None, 0)
    for k, v in enumerate(params):
        setp(obj, k, v)
    y = np.zeros((2, int(48000 * duration)), dtype="f")
    it = 0
    # Keep MIDI buffers alive through the block. Time offsets are relative to this block.
    for pos in range(0, y.shape[1], 192):
        n = min(192, y.shape[1] - pos)
        ev = []
        while it < len(events) and round(events[it][0] * 48000) < pos + n:
            t, b = events[it]
            it += 1
            ev.append(
                c.create_string_buffer(
                    struct.pack("<6i", 1, 32, round(t * 48000) - pos, 0, 0, 0)
                    + bytes(b).ljust(8, b"\0")
                )
            )
        if ev:
            q = (I * (len(ev) + 2))(len(ev), 0, *map(c.addressof, ev))
            disp(obj, 25, 0, 0, q, 0)
        ptrs = (P * 2)(y[0].ctypes.data + 4 * pos, y[1].ctypes.data + 4 * pos)
        run(obj, None, ptrs, n)
    disp(obj, 1, 0, 0, None, 0)
    assert np.isfinite(y).all() and np.max(abs(y)) < 0.93
    return y.T


labels = "Breath Shine Glide Bite Rate Depth Bend Space Air Level Edge Echo Attack Release Width Drift Time Scoop Source H1 H2 H3 H4 H5 H6 H7 H8 H9 H10 H11 H12 Body Bloom Tongue Motion Double VibIn".split()


def unpack(p):
    tag, *params = struct.unpack("<8s37f", p.read_bytes())
    v = np.array(params)
    assert tag == b"REEFW400" and np.all((v >= 0) & (v <= 1))
    return v


def factory(n):
    assert 1 <= n <= 11
    p = next(Path("release/Presets").glob("%02d *.reef" % n))
    v = unpack(p)
    assert round(v[18] * 10) == n - 1
    return v


def save(p, v):
    assert len(v) == 37 and np.all((v >= 0) & (v <= 1))
    p.write_bytes(struct.pack("<8s37f", b"REEFW400", *v))
    assert np.allclose(unpack(p), v, atol=1e-7)
    p.with_suffix(".json").write_text(
        json.dumps(dict(zip(labels, v.tolist(), strict=True)), indent=2)
    )


def probe(v):
    ev = []
    on = []

    def emit(t, *m):
        ev.append((t, list(m)))

    for i, k in enumerate([60, 72, 84]):
        t = 1.7 * i
        emit(t, 176, 2, 25)
        emit(t, 144, k, 105)
        on.append(t + 0.25)
        for q in np.arange(0.005, 1.4, 0.005):
            emit(t + q, 176, 2, round(np.interp(q, [0, 0.5, 0.83, 1.4], [25, 106, 120, 38])))
            emit(t + q, 176, 1, round(np.interp(q, [0, 0.8, 1.1, 1.35], [0, 0, 86, 0])))
        emit(t + 1.4, 128, k, 0)
        emit(t + 1.41, 176, 2, 0)
    for i in range(10):
        t = 5.2 + i * 0.095
        emit(t, 176, 2, 108)
        emit(t, 144, 72, 100)
        on.append(t + 0.031)
        emit(t + 0.054, 128, 72, 0)
        emit(t + 0.056, 176, 2, 0)
    emit(6.4, 176, 2, 95)
    for i in range(12):
        t = 6.4 + i * 0.085
        k = 72 + 2 * (i % 2)
        emit(t, 144, k, 100)
        on.append(t + 0.035)
        emit(t + 0.087, 128, k, 0)
    emit(7.44, 176, 2, 0)
    y = render(sorted(ev, key=lambda z: z[0]), v, 8.3)
    assert all(np.std(y[round(t * 48000) : round((t + 0.018) * 48000)]) > 0.0002 for t in on)
    return y


def replay(r, d, v):
    # Replay the measured pitch curve once, with the built-in delayed vibrato off.
    p = v.copy()
    p[36] = 0
    p[6] = 2 / 12
    t = d["t"]
    amp = smooth(d["env"], 1.3)
    ref = np.percentile(amp[d["keep"]], 90)
    ev = []
    for time, level, cents in zip(t, amp, d["cents"], strict=True):
        b = int(np.clip(round(8192 + 4096 * cents / 100), 0, 16383))
        cc = int(np.clip(round(101 * 10 ** ((level - ref) / 20)), 3, 120))
        ev.extend([(time, [224, b % 128, b // 128]), (time, [176, 2, cc])])
    dur = r["b"] - r["a"]
    ev.extend([(0, [144, r["k"], 120]), (dur, [128, r["k"], 0]), (dur + 0.001, [176, 2, 0])])
    return render(sorted(ev, key=lambda e: e[0]), p, dur + 0.28)


def compare(rows, v):
    errors = []
    for r, d in rows:
        y = resample_poly(replay(r, d, v), 147, 160, axis=0)
        obs = measure(y, 0, r["b"] - r["a"], r["k"])
        errors.append(profile(d) - profile(obs))
    stack = np.stack(errors)
    med = [
        float(np.nanmedian(a)) if np.isfinite(a).sum() >= min(3, len(rows)) else None
        for a in stack.T
    ]
    return med


def fit(folder, base, dest, overrides, loops):
    assert int(loops) >= 0
    rows = load(folder)
    train = [z for z in rows if z[0]["split"] == "train"]
    test = [z for z in rows if z[0]["split"] == "test"]
    v = factory(int(base)) if base.isdigit() else unpack(Path(base))
    dest.mkdir(exist_ok=False)
    v[2] = v[17] = 0
    edits = (
        {} if overrides == "-" else json.loads(Path(overrides).read_text(encoding="utf-8-sig"))
    )
    for key, x in edits.items():
        assert key != "Source" and 0 <= x <= 1
        v[labels.index(key)] = x
    history = []
    for i in range(int(loops) + 1):
        dry = v.copy()
        dry[[7, 11, 14]] = 0
        err = compare(train, dry)
        history.append(err)
        print("pass", i, "dB", np.round([z if z is not None else np.nan for z in err], 1))
        save(dest / f"pass{i}.reef", v)
        if i < int(loops):
            # H1 anchors the spectrum. Edited harmonics stay fixed.
            for h in range(1, 12):
                if err[h] is None or labels[19 + h] in edits:
                    continue
                v[19 + h] = np.clip(v[19 + h] + np.clip(err[h] * 0.45, -3, 3) / 66, 0.001, 1)
    report = {
        "dll_sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        "train_dry": history,
        "test_wet": compare(test, v),
    }
    (dest / "residual.json").write_text(json.dumps(report, indent=2))
    save(dest / "voice.reef", v)
    p = unpack(dest / "voice.reef")
    sf.write(dest / "probe.wav", probe(p), 48000, "PCM_24")
    for r, d in test:
        sf.write(dest / (r["file"][:-4] + ".wav"), replay(r, d, p), 48000, "PCM_24")


if __name__ == "__main__":
    op, *args = sys.argv[1:]
    if op == "fit":
        folder, base, out, edits, n = args
        fit(Path(folder), base, Path(out), edits, n)
    elif op == "probe":
        p, out = args
        v = factory(int(p)) if p.isdigit() else unpack(Path(p))
        sf.write(out, probe(v), 48000, "PCM_24")
    else:
        raise ValueError(op)
```

</details>

<details>
<summary>Create listening pairs and compare note dynamics</summary>

### report.py

```python
"""Read-only comparison. A = unseparated stereo source. B = short isolated synth note."""

import csv
import hashlib
import json
import sys
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy.fft import rfft

from lab import S, db, load, measure, read, smooth

root = Path(sys.argv[2])
out = Path(sys.argv[3])
assert (
    hashlib.sha256(Path(sys.argv[1]).read_bytes()).hexdigest()
    == json.loads((root / "notes.json").read_text())["sha256"]
)
raw = read(sys.argv[1])


def detail(d):
    use = d["keep"]
    f = d["cents"]
    env = d["env"]
    hi = d["hi"]
    t = d["t"]
    y = f.copy()
    k = np.arange(len(y))
    y = np.interp(k, k[use], y[use])
    y = smooth(y, 1.15) - smooth(y, 11)
    speed = extent = None
    if t[-1] > 0.5:
        p = abs(rfft(y * np.hanning(len(y)), 2100)) * 4 / len(y)
        m = 35 + p[35:86].argmax()
        if p[m] > max(4, 1.05 * p[12:35].max(), p[86:140].max()):
            speed = m / 10
            extent = p[m]
    front = hi[:6]
    body = hi[len(hi) // 2 :]
    corr = None
    if use.sum() > 25 and d["valid"][use, 5].mean() > 0.6:
        a = db(d["m"][use, 0])
        b = db(d["m"][use, 5])
        if min(a.std(), b.std()) > 0.3:
            corr = np.corrcoef(a, b)[0, 1]

    def span(x):
        return np.ptp(np.percentile(x[use], [10, 90]))

    vals = [
        np.median(hi[use]),
        span(hi),
        np.median(front) - np.median(body),
        span(env),
        np.median(d["width"][use]),
        np.median(f[use]),
        span(f),
        speed,
        extent,
        corr,
    ]
    return ["" if v is None else round(float(v), 3) for v in vals]


def listen(x):
    x = x.copy()
    x *= min(0.085 / (np.std(x) + 1e-9), 0.88 / (abs(x).max() + 1e-9))
    x[:200] *= np.linspace(0, 1, 200)[:, None]
    x[-400:] *= np.linspace(1, 0, 400)[:, None]
    return x


with open(out / "compare.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(
        "id side hi_db hi_span_db front_db env_span_db side_db cents cents_span vib_hz vib_cents corr_h1_h6".split()
    )
    for r, d in load(root):
        if r["split"] != "test":
            continue
        idx = r["file"][:-4]
        a = raw[round(r["a"] * S) : round(r["b"] * S)]
        b = read(out / (idx + ".wav"))
        obs = measure(b, 0, r["b"] - r["a"], r["k"])
        w.writerow([idx, "original", *detail(d)])
        w.writerow([idx, "render", *detail(obs)])
        sf.write(
            out / (idx + "-AB.wav"),
            np.vstack([listen(a), np.zeros((int(0.25 * S), 2)), listen(b)]),
            S,
            "PCM_24",
        )
```

</details>

<details>
<summary>Build new tables in a separate source tree</summary>

### model.py

```python
"""Make an isolated 4.2 lab build. A slot is replaced in this copy only."""

import json
import shutil
import sys
from pathlib import Path

import numpy as np

from lab import db, load, smooth


def readtable(path, name, shape):
    s = path.read_text(encoding="utf8")
    p = s.index("=", s.index(" " + name + "[")) + 1
    q = s.index(";", p)
    x = np.fromstring(s[p:q].translate(str.maketrans("", "", "{}f \n\r")), sep=",").reshape(shape)

    def write(i, v):
        assert v.shape == shape[1:] and np.isfinite(v).all()
        integer = name != "atlas"

        def fmt(a):
            if a.ndim:
                return "{" + ",".join(fmt(y) for y in a) + "}"
            return str(round(float(a))) if integer else f"{a:.6f}f"

        level = 0
        bounds = []
        for j in range(p, q):
            if s[j] == "{":
                level += 1
                if level == 2:
                    start = j
            elif s[j] == "}":
                if level == 2:
                    bounds.append((start, j + 1))
                level -= 1
        assert len(bounds) == shape[0]
        left, right = bounds[i]
        path.write_text(s[:left] + fmt(v) + s[right:], encoding="utf8")
        got, _ = readtable(path, name, shape)
        assert np.allclose(got[i], v, atol=1e-6) and np.array_equal(
            np.delete(got, i, 0), np.delete(x, i, 0)
        )

    return x, write


def capture(d):
    # The release uses four int16 tracks per harmonic. Remove pitch and common phase.
    t = d["t"]
    h = d["m"][:, :16]
    side = d["side"][:, :16]
    gain = d["g"][:, :16]
    z = h * gain**0.7
    rel = z * np.exp(-1j * np.angle(z[:, :1]) * np.arange(1, 17))
    mag = db(rel) - db(rel[:, :1])
    mov = smooth(np.clip(mag - np.median(mag, axis=0), -10, 8), 1.45, axis=0)
    e = db(np.linalg.norm(z[:, :8], axis=1))
    mov[:, 0] = np.clip(smooth(e, 1.3) - smooth(e, 12), -4, 4)
    unit = rel / (abs(rel) + 1e-9)
    rot = np.angle(unit * np.exp(-1j * np.angle(unit.mean(0))))
    swing = smooth(np.clip(rot, -1.38, 1.38), 1.4, axis=0)
    side = side / (h + 1e-8)
    spatial = smooth(
        np.clip(side.real, -0.36, 0.36) + 1j * np.clip(side.imag, -0.36, 0.36), 1.7, axis=0
    )
    raw = np.stack([mov, swing, spatial.real, spatial.imag], axis=1)
    raw[:, :, np.mean(d["valid"][:, :16], axis=0) < 0.3] = 0
    z = np.array(
        [np.interp(np.linspace(t[0], t[-1], 80), t, v) for v in raw.reshape(len(t), -1).T]
    ).T.reshape(80, 4, 16)
    z = np.rint(z * np.array([2200, 20000, 30000, 30000])[None, :, None])
    assert abs(z).max() < 32766
    return z


def atlas(rows, old, i):
    # Only update supported pitches and harmonics. Uncovered regions retain the base.
    z = old.copy()
    stride = 1 if i == 8 else 2
    audit = []
    for slot in range(0, 33, stride):
        k = 58 + slot
        pool = [(r, d) for r, d in rows if abs(r["k"] - k) <= 3]
        if len(pool) < 3:
            continue
        changed = []
        for h in range(1, 32):
            mags = []
            heads = []
            ph = []
            amps = []
            for _, d in pool:
                ok = d["valid"][:, h] & d["keep"]
                body = ok & (d["t"] > 0.04)
                if body.sum() < 6:
                    continue
                val = d["levels"][:, h]
                mags.extend(val[body])
                amps.extend(d["env"][body])
                ph.append(
                    np.mean(
                        np.exp(
                            1j * (np.angle(d["m"][body, h]) - (h + 1) * np.angle(d["m"][body, 0]))
                        )
                    )
                )
                front = ok & (d["t"] < 0.03)
                if front.sum() >= 3:
                    heads.append(np.median(val[front]))
            if len(ph) < 3 or len(mags) < 45:
                continue
            y = np.clip(mags, -65, 5)
            lo, mid, hi = [np.median(y[u]) for u in np.array_split(np.argsort(amps), 3)]
            med = 0.78 * np.median(y) + 0.22 * mid
            bright = 0.46 * np.log2(h + 1)
            z[slot, :3, h] = [
                med + 0.67 * np.clip(lo - med, -6, 4) - bright,
                med,
                med + 0.72 * np.clip(hi - med, -4, 5) + bright * 0.52,
            ]
            if len(heads) >= 3:
                z[slot, 3, h] = 0.8 * np.clip(np.median(heads) - med, -5, 5)
            angle = np.mean(ph)
            if abs(angle) > 0.5:
                z[slot, 4:, h] = [np.cos(np.angle(angle)), np.sin(np.angle(angle))]
            changed.append(h + 1)
        if changed:
            audit.append([k, changed])
    assert audit, "Need more valid notes around each pitch"
    return z, audit


def make(folder, num, low, high, ids):
    i = int(num) - 1
    low = int(low)
    high = int(high)
    assert 0 <= i < 10 and low < high and len(ids) == 3
    rows = [(r, d) for r, d in load(Path(folder)) if r["split"] == "train"]
    by = {int(r["file"][:-4]): (r, d) for r, d in rows}
    picks = [by[int(j)] for j in ids]
    assert [int(r["k"] >= low) + int(r["k"] >= high) for r, d in picks] == [0, 1, 2]
    assert all(r["b"] - r["a"] >= 0.22 and d["keep"].mean() > 0.55 for r, d in picks)
    src = Path("experimental")
    src.mkdir()
    for sub in ["src", "tests"]:
        shutil.copytree(Path("source") / sub, src / sub)
    for f in ["build.ps1", "LICENSE"]:
        shutil.copy2(Path("source") / f, src / f)
    a = src / "src/atlas.h"
    t = src / "src/takes.h"
    old, save = readtable(a, "atlas", (10, 33, 6, 32))
    z, audit = atlas(rows, old[i], i)
    save(i, z)
    for name, shape, new in [
        ("takes", (10, 3, 80, 4, 16), np.array([capture(d) for r, d in picks])),
        ("takeLength", (10, 3), np.array([round(1000 * (r["b"] - r["a"])) for r, d in picks])),
        ("regions", (10, 2), np.array([low, high])),
    ]:
        _, save = readtable(t, name, shape)
        save(i, new)
    (src / "audit.json").write_text(
        json.dumps(
            dict(
                source_slot=i + 1,
                measurements=str(folder),
                takes=ids,
                regions=[low, high],
                changed_harmonics=audit,
            ),
            indent=2,
        )
    )
    print("Lab build only. Changed pitch nodes:", [k for k, _ in audit])


if __name__ == "__main__":
    make(*sys.argv[1:5], sys.argv[5:])
```

</details>
