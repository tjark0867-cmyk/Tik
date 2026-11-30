"""Kontaktbogen zur Pruefung vor dem Render.

python3 pipeline/preview_sheet.py <story> <frac[,frac..]> <out.jpg> [shot ids ...]
  frac: Zeitpunkte relativ zur Shot-Dauer, z. B. 0,0.5,1 = Anfang/Mitte/Ende (Pflicht vor dem Gesamt-Render)
"""
import json, subprocess, sys, os
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
story=sys.argv[1]; fracs=[float(x) for x in sys.argv[2].split(",")]; out=os.path.abspath(sys.argv[3]); ids=sys.argv[4:]
tl=json.load(open(f'stories/{story}/out/timeline.json'))
shots=[s for s in tl['shots'] if not ids or s['id'] in ids]
items=[]
for s in shots:
    d=s['frames']/30
    for f in fracs: items.append((s['id'], round(min(d-1/30, d*f),2), round(d,2)))
lst=",".join(f"{i}:{t}:{d}" for i,t,d in items)
r=subprocess.run(["node","pipeline/render.js",story,"--preview",lst],capture_output=True,text=True,timeout=3000)
err=[l for l in (r.stdout+r.stderr).splitlines() if not l.startswith("preview")]
if err: print("\n".join(err[:10]))
files=[f"stories/{story}/out/preview_{i}_{t}.jpg" for i,t,d in items]
n=len(files); cols=min(10,n); rows=(n+cols-1)//cols
inputs=[]; [inputs.extend(["-i",f]) for f in files]
flt="".join(f"[{k}]scale=216:384,drawtext=text='{items[k][0]} {items[k][1]}':x=4:y=4:fontsize=15:fontcolor=yellow:box=1:boxcolor=black@0.6[v{k}];" for k in range(n))
for j in range(n, rows*cols): flt+=f"color=black:s=216x384:d=1[v{j}];"
flt+="".join(f"[v{k}]" for k in range(rows*cols))+f"xstack=inputs={rows*cols}:layout="+"|".join(f"{(k%cols)*216}_{(k//cols)*384}" for k in range(rows*cols))
subprocess.run(["ffmpeg","-v","error","-y",*inputs,"-filter_complex",flt,"-frames:v","1",out],check=True)
print("ok", n)
