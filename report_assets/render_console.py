import os
from PIL import Image, ImageDraw, ImageFont

txt = open(r'D:\SentinelGridv2\Sentinel-Grid-\report_assets\console_demo.txt', encoding='utf-8').read()
lines = txt.splitlines()
# take from FULL DEMONSTRATION banner to about 55 lines
start = next(i for i,l in enumerate(lines) if 'FULL DEMONSTRATION' in l) - 1
sel = lines[start:start+58]
font_path = r'C:\Windows\Fonts\consola.ttf'
font = ImageFont.truetype(font_path, 15)
bold = ImageFont.truetype(r'C:\Windows\Fonts\consolab.ttf', 16)
line_h = 21
w = 1250
h = 50 + line_h * len(sel)
img = Image.new('RGB', (w, h), (10, 15, 22))
d = ImageDraw.Draw(img)
# title bar
d.rectangle([0,0,w,34], fill=(32, 40, 52))
d.ellipse([12,11,22,21], fill=(235,90,80))
d.ellipse([28,11,38,21], fill=(240,190,70))
d.ellipse([44,11,54,21], fill=(80,200,110))
d.text((70, 8), 'cyber_monitor.exe  -  C++17 Console Full Demonstration', font=bold, fill=(215,225,235))
y = 44
for l in sel:
    col = (120, 225, 180) if ('DEMO STEP' in l or 'Full' in l) else ((130,195,245) if '####' in l or '====' in l else (205,215,225))
    d.text((16, y), l[:150], font=font, fill=col)
    y += line_h
out = r'D:\SentinelGridv2\Sentinel-Grid-\report_assets\screenshots\00_console_demo.png'
img.save(out)
print('saved', img.size, out, len(sel))
