"""Launch a window or drive the real QEMU console via QMP. Python 3 standard library."""
import argparse, json, os, signal, struct, subprocess, tempfile, time, selectors
from pathlib import Path
from contextlib import ExitStack
ap=argparse.ArgumentParser()

ap.add_argument('--test',action='store_true')
ap.add_argument('--capture',action='store_true')
args=ap.parse_args()
testing=args.test or args.capture
build=Path('build').resolve()
log=build/'live.log'
log.unlink(missing_ok=True)
def terminate(p):
    if p.poll() is None:
        p.terminate()
        try:p.wait(timeout=4)
        except subprocess.TimeoutExpired:p.kill();p.wait()
def run(stack,td):
    cmd=[os.getenv('QEMU','qemu-system-x86_64'),'-m','64','-vga','none','-device','virtio-gpu-pci','-nic','none','-no-reboot','-kernel','build/desktop.elf','-debugcon','file:'+str(log)]
    if not testing:
        return subprocess.call(cmd)
    cmd+=['-display','none','-qmp','stdio']
    p=subprocess.Popen(cmd,stdin=subprocess.PIPE,stdout=subprocess.PIPE,bufsize=0)
    stack.callback(terminate,p)
    sel=selectors.DefaultSelector()
    sel.register(p.stdout,selectors.EVENT_READ)
    def response():
        if not sel.select(timeout=45):raise RuntimeError('QMP timed out')
        line=p.stdout.readline()
        if not line:raise RuntimeError('QEMU exited')
        return json.loads(line)
    def qmp(name,**kw):
        p.stdin.write(json.dumps({'execute':name,'arguments':kw}).encode()+b'\n')
        while True:
            reply=response()
            if 'return' in reply:return reply['return']
            if 'error' in reply:raise RuntimeError(reply)
    response()
    qmp('qmp_capabilities')
    def wait_frame(count):
        deadline=time.monotonic()+45
        while time.monotonic()<deadline:
            if log.exists() and log.read_text().count('FRAME')>count:return
            time.sleep(.006)
        raise RuntimeError(log.read_text()[-180:])
    wait_frame(0)
    assert 'VIRTIO CPU FRAME' in log.read_text(),log.read_text()
    frames=[]
    def capture(n=1,save=None):
        path=build/'capture.ppm'
        qmp('screendump',filename=str(path))
        data=path.read_bytes().split(b'\n',3)[3]
        assert len(data)==1280*800*3
        if save: (build/save).write_bytes(path.read_bytes())
        if args.capture:frames.append((data,n))
        return data
    def event(events,delay=1):
        seq=log.read_text().count('FRAME')
        qmp('input-send-event',events=events)
        wait_frame(seq)
        if args.capture and delay:capture(delay)
    def key(k,delay=1):
        for down in (True,False):
            e={'type':'key','data':{'down':down,'key':{'type':'qcode','data':k}}}
            if down:event([e],delay)
            else:qmp('input-send-event',events=[e])
    def button(down):event([{'type':'btn','data':{'down':down,'button':'left'}}],2)
    mx,my=640,400
    def move(x,y,n=1):
        nonlocal mx,my
        n=max(n,(abs(x-mx)+75)//76,(abs(y-my)+75)//76)
        for j in range(n,0,-1):
            dx,dy=round((x-mx)/j),round((y-my)/j)
            if dx or dy:
                event([{'type':'rel','data':{'axis':ax,'value':v}} for ax,v in [('x',dx),('y',dy)] if v])
                mx+=dx;my+=dy
    def click(x,y):
        move(x,y)
        button(True);button(False)
    def crop(frame,x,y,w,h):
        return b''.join(frame[3*(1280*j+x):3*(1280*j+x+w)] for j in range(y,y+h))
    initial=capture(10,'first.ppm')
    time.sleep(.55)
    assert crop(capture(2),0,60,1280,42)!=crop(initial,0,60,1280,42),'wallpaper'
    click(393,735)
    menu=capture(9,'menu.ppm')
    assert crop(menu,416,456,329,165)!=crop(initial,416,456,329,165)
    click(837,490)
    for ch in 'ls':key(ch,2)
    shell=capture(2)
    key('ret')
    listed=capture(10,'shell.ppm')
    assert crop(shell,835,300,300,30)!=crop(listed,835,300,300,30),'ls'
    click(747,732)
    calc=capture(2)
    key('8');key('slash');key('2');key('ret')
    result=capture(7)
    assert crop(calc,855,248,75,31)!=crop(result,855,248,75,31),'calc'
    click(818,732)
    mon=capture(9,'monitor.ppm')
    click(890,732)
    assert crop(mon,850,256,290,188)!=crop(capture(9),850,256,290,188),'settings'
    click(605,732)
    click(974,317)
    click(658,592)
    blue=capture(6)
    assert crop(initial,120,222,540,285)!=crop(blue,120,222,540,285),'palette click'
    move(330,382,7); button(True)
    move(450,382,10 if args.capture else 3);button(False)
    turned=capture(5)
    assert crop(blue,190,330,300,150)!=crop(turned,190,330,300,150),'orbit drag'
    click(1080,248)
    code=capture(8,'code.ppm')
    assert crop(code,836,305,180,130)!=crop(turned,836,305,180,130),'code tab'
    key('f5',4)
    assert crop(capture(3),837,338,200,85)!=crop(code,837,338,200,85),'fold'
    key('f5',2)
    click(890,248)
    click(879,321)
    for k in 'kora ui 0.7':
        key({' ':'spc','.':'dot'}.get(k,k),2)
    key('ret',2)
    key('f4')
    for k in ['g','bracket_right','n','spc','b','a','t','i','m','i','spc','v','e','spc','i','semicolon','i','k']:
        key(k,2)
    key('f4')
    key('left')
    key('right')
    typed=capture(8,'editor.ppm')
    assert crop(typed,835,343,130,40)!=crop(turned,835,343,130,40),'text'
    move(935,192,4);button(True);move(930,245,6);button(False)
    moved=capture(5)
    assert crop(typed,851,183,60,15)!=crop(moved,851,183,60,15),'window drag'
    key('f12',3)
    info=capture(9,'inspect.ppm')
    assert crop(info,840,145,230,48)!=crop(moved,840,145,230,48),'inspector'
    key('f6',4)
    assert capture(2)!=info,'style'
    key('f12',3)
    moved=capture(2)
    key('esc',4)
    closed=capture(3)
    key('f2',4)
    restored=capture(3)
    assert crop(closed,850,245,311,307)!=crop(restored,850,245,311,307) and crop(restored,850,245,311,307)==crop(moved,850,245,311,307),'restore'
    key('f3',7)
    warm=capture(3,'warm.ppm')
    assert warm!=restored,'theme'
    key('f3',3)
    move(688,591,6)
    click(714,592)
    key("left",2)
    key("left",2)
    click(603,592)
    key("left",2)
    key("left",2)
    move(731,656,3)
    key('f2',2)
    capture(12,'desktop.ppm')
    print('PASS: menu, shell, calculator, monitor, settings, file, fold, palette, 3D rotation, text, drag, close, restore, theme',flush=True)
    qmp('quit')
    p.wait(timeout=3)
    if frames:
        enc=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','1280x800','-r','12','-i','-','-c:v','libx264','-pix_fmt','yuv420p','-crf','16','-threads','4','-movflags','+faststart',str(build/'Kora-Liman.mp4')],stdin=subprocess.PIPE)
        for buf,n in frames:
            for _ in range(n):enc.stdin.write(buf)
        enc.stdin.close()
        assert enc.wait()==0
    return 0
with tempfile.TemporaryDirectory() as td,ExitStack() as stack:
    raise SystemExit(run(stack,td))
