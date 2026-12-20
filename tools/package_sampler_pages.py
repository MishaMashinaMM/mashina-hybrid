#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the public sampler site from one validated standalone archive."""
from pathlib import Path
from html.parser import HTMLParser
from urllib.parse import urlsplit, unquote
import hashlib,json,os,shutil
root=Path(__file__).resolve().parents[1]
p=root/"build/pages"
inst=p/"webapp/installer"
inst.mkdir(parents=True,exist_ok=True)
for name in ("index.html","drums-installer.css","drum-sampler-installer.mjs","drums-installer-progress.mjs","fm1pkg.mjs","fm1ota.mjs"):
    shutil.copy(p/name,inst/name)
h=inst/"index.html"
s=h.read_text(encoding="utf-8")
for path in ("manual/","web-library/","emu/","firmware/"):
    s=s.replace('href="'+path,'href="../../'+path)
s=s.replace('<p><a href="../../manual/">','<p><a href="../../">Home</a> · <a href="../../manual/">')
h.write_text(s,encoding="utf-8")
j=inst/"drum-sampler-installer.mjs"
j.write_text(j.read_text().replace("'./firmware/","'../../firmware/"))
for m in (p/"manual").glob("*.html"):
    m.write_text(m.read_text(encoding="utf-8").replace('href="../">Installer','href="../webapp/installer/">Installer').replace('<nav class="site-nav">','<nav class="site-nav"><a href="../">Home</a>'),encoding="utf-8")
meta=json.loads((p/"firmware/manifest.json").read_text())
assert meta["commit"]==os.environ["GITHUB_SHA"] and meta["product"]=="FM-1_920"
assert hashlib.sha256((p/"firmware"/meta["file"]).read_bytes()).hexdigest()==meta["sha256"]
for name in ("felucca.wasm","starter-samples.bin","starter-samples.json"):
    assert (p/"emu"/name).read_bytes()==(p/"web-library"/name).read_bytes(),name
(p/"index.html").write_text((root/"web/sampler-home.html").read_text().replace("@COMMIT@",meta["commit"][:7]),encoding="utf-8")
shutil.copy(root/"web/sampler-site.css",p/"sampler-site.css")
(p/"firmware/SOURCE_COMMIT").write_text(meta["commit"]+"\n")
(p/".nojekyll").touch()
for name in ("index.html","webapp/installer/index.html","webapp/installer/drum-sampler-installer.mjs","webapp/installer/fm1ota.mjs","web-library/index.html","web-library/drums-library-protocol.mjs","web-library/drum-sampler-backup.mjs","web-library/guide.html","manual/index.html","manual/es.html","manual/ja.html","manual/ru.html","manual/sr.html","manual/hi.html","emu/index.html","emu/felucca.wasm"):
    assert (p/name).stat().st_size>0,name
assert "../../firmware/manifest.json" in j.read_text()
for file in ("sampler-site.css","webapp/installer/drums-installer.css","web-library/drums-library.css","emu/index.html","emu/mashina-nav.css","manual/sampler-site.css"):
    assert "#f2420c" in (p/file).read_text(),file
class Links(HTMLParser):
    def __init__(self): super().__init__();self.links=[]
    def handle_starttag(self,tag,attrs):
        for k,v in attrs:
            if k in ("src","href") and v:self.links.append(v)
for page in p.rglob("*.html"):
    parser=Links();parser.feed(page.read_text(encoding="utf-8"))
    for href in parser.links:
        url=urlsplit(href)
        if url.scheme or url.netloc or not url.path:continue
        target=(page.parent/unquote(url.path)).resolve()
        if target.is_dir():target/= "index.html"
        assert target.is_relative_to(p.resolve()) and target.is_file(),(page.relative_to(p),href)
print("PASS: sampler pages, six manuals, common accent, all local HTML links and identical same-commit firmware/WASM/bank artifacts")
