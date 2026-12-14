# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Register captures by measured safe view and uniform design fit only."""
from pathlib import Path
from PIL import Image
import json
import numpy as np
from smoke import ART, STATES

DESKTOP = Path("artifacts/mdb-m4.5-visual-fidelity/screenshots")
DESIGN = {"quotes": (432, 768), "dashboard": (800, 480), "gallery": (960, 600)}
# Left, top, width, height in physical pixels after system UI has settled.
VIEWS = {
    ("android", 1080, 2400): (0, 128, 1080, 2209),
    ("android", 2400, 1080): (128, 63, 2272, 954),
    ("ios", 1206, 2622): (0, 186, 1206, 2334),
    ("ios", 2622, 1206): (186, 0, 2250, 1146),
}


def crop(image, platform, scene):
    x, y, w, h = VIEWS[platform, *image.size]
    dw, dh = DESIGN[scene]
    fit = min(w / dw, h / dh)
    left = x + (w - dw * fit) / 2
    top = y + (h - dh * fit) / 2
    box = (left, top, left + fit * dw, top + fit * dh)
    return image.resize((dw, dh), Image.Resampling.LANCZOS, box=box), box


def measure():
    results = {}
    for source in sorted(ART.glob("*-*")):
        if not (source / "runtime.tsv").exists():
            continue
        platform = source.name.split("-")[0]
        for state in STATES:
            file = source / (state + ".png")
            if not file.exists():
                continue
            scene = state.split("-")[0]
            frame, bounds = crop(Image.open(file).convert("RGB"), platform, scene)
            reference = Image.open(DESKTOP / f"c-{state}.png").convert("RGB").resize(
                frame.size, Image.Resampling.LANCZOS)
            diff = np.abs(np.array(reference, dtype=np.int16) - np.array(frame))
            results.setdefault(state, {})[source.name] = {
                "box": bounds, "mae": round(float(diff.mean()), 3),
                "above16": int(np.count_nonzero(diff.max(axis=2) > 16)),
                "size": list(frame.size)}
            local = Path("build/m46/normalized") / source.name
            local.mkdir(exist_ok=True, parents=True)
            frame.save(local / file.name)
            if diff.mean() > 4:
                print("Review", state, source.name, diff.mean(), flush=True)
    return results


HTML = """<!doctype html>
<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->
<html lang=en><meta charset=utf-8>
<meta name=viewport content="width=device-width, initial-scale=1">
<title>MDB • Native mobile review</title>
<style>
body{font:16px system-ui;background:#f6f2e9;color:#102541;margin:3vw}
h1{letter-spacing:-.04em;margin:.3em 0}header{display:flex;gap:20px;flex-wrap:wrap;align-items:center}
select,button{font:inherit;border-radius:8px;padding:9px;border:1px solid #8693a3;background:white}
main{display:grid;grid-template-columns:1fr 1fr;gap:1rem}
figure{margin:0}canvas,img{display:block;width:100%;height:42vh;object-fit:contain;background:#e3e7eb}
figcaption{padding:8px 0;font-weight:bold}#over{position:relative;width:min(100%,1100px);margin:auto}
#over canvas{height:auto}input{width:100%}a{color:#006c62}small{font-weight:400}
@media(max-width:680px){main{grid-template-columns:1fr}canvas,img{height:auto}}
</style><header><h1>Native mobile review</h1><select id=state aria-label=State></select>
<select id=backend aria-label=Backend></select></header>
<p>Choose a state to inspect the original concept and the approved desktop C frame alongside the phone captures.
Accelerated views are available for six key states. Open a platform name to see the full device. Error is mean absolute RGB difference on a 0–255 scale after fitting.</p>
<main><figure><figcaption>Concept</figcaption><img id=mock alt="Original mockup"></figure>
<figure><figcaption>Desktop C · M4.5</figcaption><img id=desktop alt="Approved desktop"></figure>
<figure><figcaption id=androidTitle></figcaption><canvas id=android></canvas></figure>
<figure><figcaption id=iosTitle></figcaption><canvas id=ios></canvas></figure></main>
<h2>Inspect the alignment</h2><select id=side aria-label="Comparison platform"><option>android</option><option>ios</option></select>
<p>Drag the divider to compare the desktop on the left with the selected phone on the right.</p>
<div id=over><input aria-label=Divider type=range id=slider value=50><canvas id=wipe></canvas></div>
<script>
const data=DATA;
const by=id=>document.getElementById(id);
const context=id=>by(id).getContext('2d');
for(const key of Object.keys(data))by('state').add(new Option(key,key));
for(const key of ['cpu','opengl','native GPU'])by('backend').add(new Option(key,key));
function wipe(){
 const id=by('side').value,c=by(id),w=c.width,h=c.height,ctx=context('wipe');
 by('wipe').width=w; by('wipe').height=h;ctx.drawImage(c,0,0);
 const x=w*by('slider').value/100;ctx.save();ctx.beginPath();ctx.rect(0,0,x,h);ctx.clip();
 ctx.drawImage(by('desktop'),0,0,w,h);ctx.restore();ctx.fillStyle='#e54';ctx.fillRect(x,0,2,h)
}
let seq=0;
async function render(){
 const tick=++seq,s=by('state').value,scene=s.split('-')[0];
 const select=by('backend');
 select.options[1].disabled=!data[s]['android-opengl'] || !data[s]['ios-opengl'];
 select.options[2].disabled=!data[s]['android-vulkan'] || !data[s]['ios-metal'];
 if(select.selectedOptions[0].disabled)select.value='cpu';
 const b=select.value;
 by('mock').src='../../plans/references/mdb-'+scene+'-mockup.png';
 by('desktop').src='../mdb-m4.5-visual-fidelity/screenshots/c-'+s+'.png';
 await Promise.all(['android','ios'].map(async id=>{
 const key=id+'-'+(b==='native GPU'?(id==='android'?'vulkan':'metal'):b),v=data[s][key],c=by(id);
 c.width=640;c.height=400;by(id+'Title').textContent=key+' • no capture';
 if(!v)return;
 const image=new Image();image.src=key+'/'+s+'.png';await image.decode();if(tick!==seq)return;
 const [x,y,r,t]=v.box;[c.width,c.height]=v.size;
 context(id).drawImage(image,x,y,r-x,t-y,0,0,c.width,c.height);
 by(id+'Title').innerHTML='<a href="'+image.src+'">'+key+'</a> <small> · error '+v.mae+'</small>'
 }));
 await by('desktop').decode();if(tick===seq)wipe();
}
by('state').onchange=by('backend').onchange=render;
by('slider').oninput=by('side').onchange=wipe;render();
</script></html>
"""

if __name__ == "__main__":
    data = measure()
    (ART / "comparisons.json").write_text(json.dumps(data, indent=2) + "\n")
    (ART / "index.html").write_text(HTML.replace("=DATA;", "=" + json.dumps(data) + ";"))
