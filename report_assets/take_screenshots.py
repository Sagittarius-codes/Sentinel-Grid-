import os, shutil, subprocess, time, sys, signal

dist = r"D:\SentinelGridv2\Sentinel-Grid-\vite-app\dist"
out = r"D:\SentinelGridv2\Sentinel-Grid-\report_assets\screenshots"
edge = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
js_rel = r"assets\index-CNobz-Ie.js"
pages = [
    (0, "01_dashboard"),
    (1, "02_topology"),
    (2, "03_events"),
    (3, "04_detection"),
    (4, "05_alerts"),
    (5, "06_investigation"),
    (6, "07_analytics"),
    (7, "08_dryrun"),
    (8, "09_system"),
]
base_port = 8765
for idx, name in pages:
    tmp = rf"D:\SentinelGridv2\Sentinel-Grid-\report_assets\tmpdist_{idx}"
    if os.path.exists(tmp):
        shutil.rmtree(tmp)
    shutil.copytree(dist, tmp)
    js_path = os.path.join(tmp, js_rel)
    js = open(js_path, 'r', encoding='utf-8').read()
    needle = 'useState(0),r=h2[t]'
    assert needle in js, 'needle not found'
    js2 = js.replace(needle, f'useState({idx}),r=h2[t]', 1)
    open(js_path, 'w', encoding='utf-8').write(js2)
    port = base_port + idx
    srv = subprocess.Popen([sys.executable, '-m', 'http.server', str(port)], cwd=tmp, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(1.5)
    out_path = os.path.join(out, name + '.png')
    # remove old
    if os.path.exists(out_path):
        os.remove(out_path)
    cmd = [edge, '--headless=new', '--disable-gpu', '--window-size=1400,900', f'--screenshot={out_path}', f'http://localhost:{port}/']
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
    srv.terminate()
    try:
        srv.wait(timeout=3)
    except:
        srv.kill()
    ok = os.path.exists(out_path) and os.path.getsize(out_path) > 10000
    print(name, 'ok' if ok else 'FAIL', os.path.getsize(out_path) if os.path.exists(out_path) else 0)
