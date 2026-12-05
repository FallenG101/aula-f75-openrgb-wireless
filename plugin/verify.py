import os, socket, struct, subprocess, time
from pathlib import Path
root = Path(__file__).resolve().parent.parent
os.chdir(root/'tooling')
output = Path.cwd()/'test'/'frame.bin'
output.unlink(missing_ok=True)
env = dict(os.environ, F75_PLUGIN_MOCK='1', F75_TEST_OUTPUT=str(output))
args = ['C:/Program Files/OpenRGB/OpenRGB.exe','--config','test','--nodetect','--noautoconnect','--loglevel','6','--gui','--startminimized']
args[2]=str(Path.cwd()/'test')
env['QT_DEBUG_PLUGINS']='1'
p = subprocess.Popen(args,env=env)
try:
    time.sleep(1.2)
    log=max(Path('test/logs').glob('*.log'),key=lambda x:x.stat().st_mtime)
    print([line for line in log.read_text(errors='replace').splitlines() if 'F75' in line or 'Registering RGB' in line])
    assert p.poll() is None
    for stage in range(3):
        if stage: time.sleep(1)
        data=output.read_bytes()
        print(len(data),data[:20].hex())
        assert len(data) in (20,140,160)
        for i in range(0,len(data),20):
            assert sum(data[i:i+19])%256==data[i+19]
        if stage==0: assert data[5:8]==bytes.fromhex('563412')
        if stage==1: assert data[5:10]==bytes([255,0,0,1,0])
        if stage==2: assert len(data)==160
finally:
    if p.poll() is None: p.terminate()
    p.wait()
