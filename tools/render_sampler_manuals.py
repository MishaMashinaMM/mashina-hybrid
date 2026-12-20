#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate the six current sampler manuals from the versioned Markdown."""
from pathlib import Path
import html
import shutil
import sys
import markdown
ROOT = Path(__file__).resolve().parents[1]
LANGS = [
    ("en", "English", "index.html", ""),
    ("es", "Español", "es.html", ".es"),
    ("ja", "日本語", "ja.html", ".ja"),
    ("ru", "Русский", "ru.html", ".ru"),
    ("sr-Cyrl", "Српски", "sr.html", ".sr"),
    ("hi", "हिन्दी", "hi.html", ".hi"),
]
def render(out):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    shutil.copy(ROOT / "web/sampler-site.css", out / "sampler-site.css")
    for lang, label, file, suffix in LANGS:
        md = (ROOT / f"docs/MASHINA_MANUAL{suffix}.md").read_text(encoding="utf-8")
        title = html.escape(md.splitlines()[0].removeprefix("# "))
        links = "".join(f'<a href="{f}" lang="{l}"'+(' aria-current="page"' if f == file else '')+f'>{n}</a>' for l,n,f,_ in LANGS)
        content = markdown.markdown(md, extensions=["tables","fenced_code"])
        page = f'''<!doctype html>
<html lang="{lang}"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>{title}</title><link rel="stylesheet" href="sampler-site.css"></head>
<body><main><nav class="site-nav"><a href="../">Installer</a><a href="../web-library/">Web Library</a><a href="../emu/">Emulator</a><a href="../web-library/guide.html">Library guide</a></nav><nav class="langs" aria-label="Languages">{links}</nav>{content}</main></body></html>'''
        (out / file).write_text(page, encoding="utf-8")
if __name__ == "__main__":
    render(sys.argv[1] if len(sys.argv) > 1 else ROOT / "build/manual")
