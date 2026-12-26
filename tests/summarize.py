"""Validate the paired runs and generate a Chinese matchup report."""
import csv
from pathlib import Path
from itertools import combinations
from collections import Counter

root = Path(__file__).resolve().parents[1] / "docs" / "roundrobin"
names = "雷神 黑寡妇 奇异博士 蜘蛛侠 黑豹 绯红女巫 惊奇队长 洛基".split()
ids = "thor black_widow doctor_strange miles_morales black_panther scarlet_witch captain_marvel loki".split()
pairs = list(combinations(range(8), 2))


def results(file):
    c = Counter()
    with (root / file).open() as f:
        for r in csv.DictReader(f):
            a,b,n,first,x,y = (int(r[k]) for k in ("left","right","match","first","hp0","hp1"))
            h,g = (a,b) if n % 2 else (b,a)
            assert r["host"] == ids[h] and first in (0,1) and min(x,y) == 0
            assert (a,b) in pairs and 1 <= n <= 100 and not c[a,b,n]
            c[a,b,n] += 1
            c["hosted",h,g] += 1
            c["states"] += int(r["states"])
            c["turns"] += int(r["turns"])
            c["games"] += 1
            if not x and not y:
                c["ties"] += 1
                c["draw",a] += 1
                c["draw",b] += 1
                continue
            w,l = (h,g) if x else (g,h)
            c[w,l] += 1
            c["win",w] += 1
            c["loss",l] += 1
            c["host" if x else "guest"] += 1
            c["home" if x else "away",w] += 1
            c["home" if x else "away",w,l] += 1
            c["first" if int(y>0)==first else "second"] += 1
    assert c["games"] == 2800 and all(c["hosted",h,g] == 50 for a,b in pairs for h,g in [(a,b),(b,a)])
    print(file, *(f"{k}={c[k]}" for k in "host guest ties first second states".split()))
    return c


s = results("matches.csv")
old = results("baseline.csv")
lines = ["# 八英雄双客户端对战统计", "",
         "每组 100 局，双方各主场 50 局。胜率按胜场除以全部场次计算，平局不计胜。每个英雄合计 700 局。", "",
         f"房主 {s['host']} 胜，客端 {s['guest']} 胜，平局 {s['ties']}。先手 {s['first']} 胜，后手 {s['second']} 胜。逐次比对 {s['states']:,} 个公开局面。", "",
         "## 总榜", "", "|英雄|胜|负|平|胜率|房主胜场 / 350|客端胜场 / 350|首轮胜率|",
         "|---|---:|---:|---:|---:|---:|---:|---:|"]
for i in sorted(range(8),key=lambda i:-s["win",i]):
    w = s["win",i]
    assert w+s["loss",i]+s["draw",i]==700
    line = f"|{names[i]}|{w}|{s['loss',i]}|{s['draw',i]}|{w/7:.1f}%|{s['home',i]}|{s['away',i]}|{old['win',i]/7:.1f}%|"
    print(line)
    lines.append(line)
lines.extend(["","## 对位胜率","", "从行看列，单位为百分比。两格相加不足 100 的部分是平局。", "",
              "|英雄|"+"|".join(names)+"|","|---|"+"---:|"*8])
for a in range(8):
    lines.append("|"+names[a]+"|"+"|".join(str(s[a,b]) if a!=b else "—" for b in range(8))+"|")
lines.extend(["","## 分组明细","","|甲|乙|甲胜|乙胜|平|甲当房主胜场|乙当房主胜场|首轮甲胜|首轮乙胜|",
              "|---|---|---:|---:|---:|---:|---:|---:|---:|"])
for a,b in pairs:
    lines.append(f"|{names[a]}|{names[b]}|{s[a,b]}|{s[b,a]}|{100-s[a,b]-s[b,a]}|{s['home',a,b]}|{s['home',b,a]}|{old[a,b]}|{old[b,a]}|")
(root/"results.md").write_text("\n".join(lines)+"\n",encoding="utf8")

html = """<!doctype html><html lang="zh-CN"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>八英雄对战胜率</title>
<style>
body{background:#101521;color:#f1f5ff;font:16px/1.6 "Microsoft YaHei",sans-serif;margin:4vw auto;padding:0 2vw;max-width:1120px}
h1{margin:0}p,small{color:#b6c3da}section{overflow:auto}table{width:100%;border-spacing:4px;white-space:nowrap}
th,td{padding:8px;text-align:center;font-variant-numeric:tabular-nums}td{background:#1a2437}
button{display:block;width:100%;height:52px;border:none;color:white;font:bold 17px sans-serif;border-radius:5px;cursor:pointer}
button:focus,button:hover{outline:2px solid #ffdf87}output{display:block;background:#26354c;padding:15px;border-radius:6px;color:#ffe098}
em{font-style:normal;color:#7be5cf}strong{color:#ffab95}small{letter-spacing:2px}
</style><small>本机 TCP 测试　/　28 组　/　2,800 局</small><h1>八英雄对战胜率</h1>
<p>从左侧英雄看上方对手。每组 100 局，各当 50 局房主。<em>青色高于 50%</em>，<strong>橙色低于 50%</strong>。选择格子查看主客场结果。</p>
<section><table><tr><th>胜率</th>""" + "".join(f"<th>{n}</th>" for n in names) + "<th>总胜率</th></tr>"
for a in range(8):
    html += f"<tr><th>{names[a]}</th>"
    for b in range(8):
        if a == b:
            html += "<td>—</td>"
            continue
        w,l = s[a,b],s[b,a]
        color = 168 if w>50 else 15
        detail = f"{names[a]} 对 {names[b]}　{w} 胜 {l} 负 {100-w-l} 平　｜　当房主 {s['home',a,b]} 胜 / 50 局　｜　当客端 {s['away',a,b]} 胜 / 50 局"
        html += f'<td style="padding:0"><button title="{detail}" style="background:hsl({color},{min(75,abs(w-50)*4)}%,{21+min(13,abs(w-50)//2)}%)">{w}%</button></td>'
    html += f'<td>{s["win",a]/7:.1f}%</td></tr>'
html += """</table></section><output></output><p>平局计入分母。胜率只代表当前自动策略，无法直接预测真人对战表现。</p>
<script>
const out=document.querySelector("output");
for(const b of document.querySelectorAll("button")) b.onfocus=b.onmouseenter=b.onclick=()=>out.textContent=b.title;
document.querySelector("button").onclick();
</script></html>"""
(root/"matrix.html").write_text(html,encoding="utf8")
