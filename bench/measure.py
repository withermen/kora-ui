"""Use an isolated 24-bit Xvfb. Both workloads are local, windowed and CPU-rendered."""
import ctypes as c, time, os, pathlib, statistics as st, subprocess as sp, tempfile, json, sys, signal
import psutil
from pathlib import Path
x=c.CDLL('libX11.so.6')
t=c.CDLL('libXtst.so.6')
x.XOpenDisplay.restype=c.c_void_p
x.XDefaultRootWindow.restype=c.c_ulong
x.XGetImage.restype=c.c_void_p
x.XGetPixel.restype=c.c_ulong
d=c.c_void_p(x.XOpenDisplay(None))
root=x.XDefaultRootWindow(d)
def pixel():
    im=c.c_void_p(x.XGetImage(d,root,710,52,1,1,c.c_ulong(-1),2))
    assert im.value
    v=x.XGetPixel(im,0,0)&0xffffff
    x.XDestroyImage(im)
    return v
def wait_pixel(rgb,limit):
    until=time.monotonic()+limit
    while pixel()!=rgb:
        if time.monotonic()>until: raise RuntimeError(f'no frame: expected {rgb:x}, got {pixel():x}')
        time.sleep(.0005)
    return time.perf_counter_ns()
def key(code):
    k=x.XKeysymToKeycode(d,code)
    t.XTestFakeKeyEvent(d,k,1,0)
    t.XTestFakeKeyEvent(d,k,0,0)
    x.XFlush(d)
def memory(pid):
    p=psutil.Process(pid)
    mem=[]
    for q in [p]+p.children(recursive=True):
        try:
            data=Path(f'/proc/{q.pid}/smaps_rollup').read_text()
            mem.append(int(next(a.split()[1] for a in data.splitlines() if a.startswith('Pss:'))))
        except (FileNotFoundError,ProcessLookupError): pass
    return sum(mem)/1024,len(mem)
def measure(label,cmd):
    assert pixel()!=0xb89afa
    start=time.perf_counter_ns()
    proc=sp.Popen(cmd,stderr=log,stdout=log,start_new_session=True)
    try:
        first=(wait_pixel(0xb89afa,18)-start)/1e6
        time.sleep(.55)
        lat=[]
        for i in range(24):
            time.sleep(.06)
            then=time.perf_counter_ns()
            key(97+i)
            lat.append((wait_pixel(0x48ccac if i%2==0 else 0xb89afa,3)-then)/1e6)
        time.sleep(.45)
        pss,count=memory(proc.pid)
        key(65307)
        proc.wait(timeout=6)
        return dict(name=label,start_ms=first,pss_mib=pss,processes=count,keys_ms=lat)
    finally:
        if proc.poll() is None: os.killpg(proc.pid,signal.SIGTERM)
        time.sleep(.2)
def summary(rows):
    res={}
    for name in ['Kora','Electron']:
        items=[r for r in rows if r['name']==name]
        if items:
            latency=sum([r['keys_ms'] for r in items],[])
            res[name]={k:round(st.median([r[k] for r in items]),3) for k in ['start_ms','pss_mib','processes']}
            res[name]['median_key_ms']=round(st.median(latency),3)
            res[name]['p95_key_ms']=round(sorted(latency)[int(.95*len(latency))],3)
    return res
with tempfile.TemporaryDirectory() as user, open('build/bench.log','w') as log:
    large=bool(os.getenv('CATALOG'))
    if large:
        Path('build/catalog.txt').write_bytes(''.join(f'{chr(97+i%26)} | Item {i:06d}\n' for i in range(100000)).encode())
    flags=['--disable-gpu','--disable-dev-shm-usage'] if os.getenv('BENCH_CPU') else []
    commands=[('Kora',['./build/catalog' if large else './build/note']),('Electron',[os.getenv('ELECTRON','electron'),*flags,'--user-data-dir='+user,str(Path('bench/electron').resolve())])]
    results=[]
    for i in range(1+int(os.getenv('REPEATS','6'))):
        for name,cmd in commands[::1 if not i%2 else -1]:
            row=measure(name,cmd)
            print(i,summary([row]),flush=True)
            if i: results.append(row)
        Path('build/catalog.json' if large else 'build/results.json').write_text(json.dumps(dict(summary=summary(results),runs=results),indent=2))
print(summary(results))
