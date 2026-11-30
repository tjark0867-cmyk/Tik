"""Untertitel + Hintergrundmusik + Endmontage.

python3 pipeline/finish.py <story>

Liest  stories/<story>/out/{video_noaudio.mp4, voice.wav, timeline.json}
Schreibt stories/<story>/out/{captions.ass, music.wav} und stories/<story>/<story>.mp4 (1080x1920, fertig zum Hochladen)
"""
import json
import re
import subprocess
import sys
from pathlib import Path

import numpy as np
import soundfile as sf

ROOT = Path(__file__).resolve().parent.parent


# ------------------------------------------------------------------ Untertitel
def ass_time(t):
    t = max(0.0, t)
    h, m = int(t // 3600), int(t % 3600 // 60)
    s = t % 60
    return f"{h}:{m:02d}:{s:05.2f}"


def chunks(words, max_words=2, max_chars=13):
    """1–2 Woerter pro Untertitel (wie Vorlage); nie ueber max_chars, Satzzeichen beendet den Block."""
    out, cur = [], []
    for w in words:
        if cur and len(" ".join(x["w"] for x in cur + [w])) > max_chars:
            out.append(cur)
            cur = []
        cur.append(w)
        if len(cur) >= max_words or re.search(r"[,.!?]$", w["w"]):
            out.append(cur)
            cur = []
    if cur:
        out.append(cur)
    return out


def write_ass(words, path, duration):
    head = """[Script Info]
ScriptType: v4.00+
PlayResX: 1080
PlayResY: 1920
WrapStyle: 2
ScaledBorderAndShadow: yes

[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Cap,Inter ExtraBold,72,&H00FFFFFF,&H00FFFFFF,&H00161010,&H8C000000,0,0,0,0,100,100,0,0,1,4.5,2.5,5,60,60,0,1

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""
    lines = []
    cs = chunks(words)
    for i, c in enumerate(cs):
        start = c[0]["start"]
        nxt = cs[i + 1][0]["start"] if i + 1 < len(cs) else duration
        end = min(nxt, c[-1]["end"] + 0.6)
        text = " ".join(x["w"] for x in c).replace('"', "").replace("“", "").replace("”", "")
        pop = r"{\pos(540,1350)\fscx92\fscy92\t(0,80,\fscx100\fscy100)}"
        lines.append(f"Dialogue: 0,{ass_time(start)},{ass_time(end)},Cap,,0,0,0,,{pop}{text}")
    path.write_text(head + "\n".join(lines) + "\n")
    return len(lines)


# ------------------------------------------------------------------ Musik
def music(duration, sr=44100, bpm=104, seed=3):
    """Leise, verschmitzte Pizzicato-Schleich-Musik – komplett synthetisch erzeugt."""
    rng = np.random.default_rng(seed)
    n = int(duration * sr)
    out = np.zeros(n + sr * 2)
    beat = 60 / bpm

    def note(freq, t0, length, amp, decay, harmonics=(1, 0.5, 0.25, 0.12)):
        i0 = int(t0 * sr)
        tt = np.arange(int(length * sr)) / sr
        env = np.exp(-tt / decay) * np.minimum(1, tt / 0.004)
        sig = sum(a * np.sin(2 * np.pi * freq * (k + 1) * tt) for k, a in enumerate(harmonics))
        seg = out[i0:i0 + len(tt)]
        seg += (amp * env * sig)[: len(seg)]

    hz = lambda m: 440 * 2 ** ((m - 69) / 12)
    # D-Moll Schleich-Bass (Pizzicato), 2-Takt-Muster
    bass = [50, 53, 57, 53, 50, 53, 56, 57, 48, 52, 55, 52, 49, 52, 55, 57]
    melody = [(74, 0), (77, 1.5), (76, 2), (74, 3), (73, 4.5), (74, 5), (69, 6)]
    t = 0.0
    bar = 0
    while t < duration + 1:
        for k in range(8):
            m = bass[(bar % 2) * 8 + k]
            note(hz(m - 12), t + k * beat / 2 + (0.012 if k % 2 else 0), 0.35, 0.55, 0.11)
        if bar % 2 == 0 and bar > 0:
            for m, off in melody:
                note(hz(m), t + off * beat / 2, 0.9, 0.16, 0.28, harmonics=(1, 0.3, 0.1))
        # leiser Shaker auf den Offbeats
        for k in range(8):
            i0 = int((t + k * beat / 2 + beat / 4) * sr)
            L = int(0.05 * sr)
            noise = rng.standard_normal(L) * np.exp(-np.arange(L) / (0.012 * sr)) * 0.05
            out[i0:i0 + L] += np.diff(np.concatenate([[0], noise]))[: len(out[i0:i0 + L])]
        t += beat * 4
        bar += 1
    out = out[:n]
    fade = int(1.5 * sr)
    out[-fade:] *= np.linspace(1, 0, fade)
    out[: int(0.3 * sr)] *= np.linspace(0, 1, int(0.3 * sr))
    out /= np.max(np.abs(out)) + 1e-9
    return (out * 0.8).astype(np.float32), sr


def music_piano(duration, sr=44100, bpm=70, seed=5):
    """Ruhige, emotionale Klavier-Arpeggien (Am – F – C – G) mit weichem Flaechenklang."""
    n = int(duration * sr)
    out = np.zeros(n + sr * 6)
    beat = 60 / bpm
    hz = lambda m: 440 * 2 ** ((m - 69) / 12)

    def piano(freq, t0, amp, length=2.6):
        i0 = int(t0 * sr)
        tt = np.arange(int(length * sr)) / sr
        env = np.exp(-tt / 0.9) * np.minimum(1, tt / 0.006)
        sig = sum(a * np.sin(2 * np.pi * freq * k * (1 + 0.0004 * k * k) * tt) * np.exp(-tt * k * 0.6)
                  for k, a in [(1, 1.0), (2, 0.45), (3, 0.22), (4, 0.12), (5, 0.06)])
        seg = out[i0:i0 + len(tt)]
        seg += (amp * env * sig)[: len(seg)]

    chords = [[57, 60, 64], [53, 57, 60], [48, 52, 55], [55, 59, 62]]  # Am F C G
    pattern = [0, 1, 2, 1, 0 + 12, 2, 1, 2]
    t, bar = 0.0, 0
    while t < duration + 2:
        ch = chords[bar % 4]
        piano(hz(ch[0] - 12), t, 0.5, 4.0)
        for k, idx in enumerate(pattern):
            m = ch[idx % 3] + (12 if idx >= 12 else 0) + 12
            piano(hz(m), t + k * beat / 2, 0.22 + 0.05 * (k == 0))
        if bar >= 2 and bar % 2 == 0:
            piano(hz(ch[2] + 24), t + beat * 2, 0.12, 3.0)
        # weiche Flaeche
        i0 = int(t * sr); L = int(beat * 4 * sr); tt = np.arange(L) / sr
        pad = sum(np.sin(2 * np.pi * hz(m) * tt) for m in ch) * 0.05 * np.sin(np.pi * tt / (beat * 4)) ** 2
        out[i0:i0 + L] += pad[: len(out[i0:i0 + L])]
        t += beat * 4
        bar += 1
    out = out[:n]
    fade = int(2.0 * sr)
    out[-fade:] *= np.linspace(1, 0, fade)
    out[: int(0.5 * sr)] *= np.linspace(0, 1, int(0.5 * sr))
    out /= np.max(np.abs(out)) + 1e-9
    return (out * 0.8).astype(np.float32), sr


def main(story):
    sdir = ROOT / "stories" / story
    out = sdir / "out"
    tl = json.loads((out / "timeline.json").read_text())
    dur = tl["frames"] / tl["fps"]
    n = write_ass(tl["words"], out / "captions.ass", dur)
    style = json.loads((sdir / "story.json").read_text()).get("music", "pizzicato")
    m, sr = music_piano(dur) if style == "piano" else music(dur)
    sf.write(out / "music.wav", m, sr)
    final = sdir / f"{story}.mp4"
    fc = (
        "[0:v]scale=1080:1920:flags=lanczos,vignette=angle=PI/5:mode=forward,"
        f"ass={out / 'captions.ass'},format=yuv420p[v];"
        f"[1:a]aresample=44100,asplit=2[vo][vk];[2:a]volume={0.24 if style == 'piano' else 0.15}[mu];"
        "[mu][vk]sidechaincompress=threshold=0.05:ratio=4:attack=20:release=300[duck];"
        "[vo][duck]amix=inputs=2:duration=longest:normalize=0,loudnorm=I=-12.3:TP=-1.2:LRA=11,aresample=44100[a]"
    )
    cmd = ["ffmpeg", "-y", "-v", "error", "-i", str(out / "video_noaudio.mp4"), "-i", str(out / "voice.wav"), "-i", str(out / "music.wav"),
           "-filter_complex", fc, "-map", "[v]", "-map", "[a]", "-t", f"{dur:.3f}",
           "-c:v", "libx264", "-preset", "slow", "-crf", str(json.loads((sdir / "story.json").read_text()).get("crf", 18)), "-maxrate", "6M", "-bufsize", "12M", "-profile:v", "high", "-r", "30",
           "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", str(final)]
    subprocess.run(cmd, check=True)
    print(f"{n} Untertitel, Musik {dur:.1f}s → {final.relative_to(ROOT)}")


if __name__ == "__main__":
    main(sys.argv[1])
