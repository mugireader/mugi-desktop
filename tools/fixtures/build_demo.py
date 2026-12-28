#!/usr/bin/env python3
"""Builds made-up demo videos for README screenshots into tools/fixtures/out/demo-ja/ and demo-zh/.

A gradient video (no copyrighted frames) with external subtitles next to it: Japanese or Chinese to scan,
English on top. Needs ffmpeg.
"""
import os, subprocess

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "out")

def srt(cues):
    def t(s): return f"00:00:{int(s):02d},{int(round((s % 1) * 1000)):03d}"
    return "".join(f"{i}\n{t(a)} --> {t(b)}\n{text}\n\n" for i, (a, b, text) in enumerate(cues, 1))

SETS = {
    "demo-ja": ("ja", [(2, 8, "今日は学校へ行くつもりです"), (9, 14, "ご飯を食べたいですか")],
                [(2, 8, "I'm planning to go to school today."), (9, 14, "Do you want to eat?")]),
    "demo-zh": ("zh", [(2, 8, "我们一起去学校吧"), (9, 14, "你想吃饭吗")],
                [(2, 8, "Let's go to school together."), (9, 14, "Do you want to eat?")]),
}

for name, (lang, main, en) in SETS.items():
    d = os.path.join(OUT, name)
    os.makedirs(d, exist_ok=True)
    open(os.path.join(d, f"demo.{lang}.srt"), "w", encoding="utf-8").write(srt(main))
    open(os.path.join(d, "demo.en.srt"), "w", encoding="utf-8").write(srt(en))
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "lavfi", "-i",
                    "gradients=s=1280x720:r=24:d=20:c0=0x120a24:c1=0x0b2a4a:c2=0x3b0a6e:c3=0x0a0a0a:n=4:speed=0.02",
                    "-c:v", "libx264", "-preset", "veryfast", "-pix_fmt", "yuv420p", os.path.join(d, "demo.mkv")], check=True)
print("ok")
