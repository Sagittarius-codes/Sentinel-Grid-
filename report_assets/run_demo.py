import subprocess, os, sys
exe = r'D:\SentinelGridv2\Sentinel-Grid-\cyber_monitor.exe'
# Run full demonstration (option 8) then exit (0)
p = subprocess.run([exe], input='8\n0\n', text=True, capture_output=True, timeout=60, encoding='utf-8', errors='replace')
out = p.stdout
print('len', len(out), 'rc', p.returncode)
print(out[:3000])
open(r'D:\SentinelGridv2\Sentinel-Grid-\report_assets\console_demo.txt','w',encoding='utf-8').write(out)
