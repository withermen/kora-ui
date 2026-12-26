"""Exercise the desktop port on an isolated Xvfb screen only."""
import ctypes as c
import time,subprocess,tempfile,pathlib,os
exe=pathlib.Path("build/forma").resolve()
x=c.CDLL('libX11.so.6')
t=c.CDLL('libXtst.so.6')
x.XOpenDisplay.restype=c.c_void_p
d=c.c_void_p(x.XOpenDisplay(None))
assert d.value
def click(a,b):
    t.XTestFakeMotionEvent(d,0,a,b,0)
    t.XTestFakeButtonEvent(d,1,1,0)
    t.XTestFakeButtonEvent(d,1,0,0)
    x.XFlush(d)
    time.sleep(0.45)
with tempfile.TemporaryDirectory() as td:
    p=subprocess.Popen([exe],cwd=td)
    try:
        time.sleep(1)
        assert p.poll() is None
        win=subprocess.check_output(['xwininfo','-root','-tree'],text=True)
        assert 'Forma | Kora' in win,win
        click(1200,640)
        click(1080,254)
        click(1078,357)
        click(1140,43)
        time.sleep(.5)
        path=pathlib.Path(td,'Forma-0001.bmp')
        assert path.stat().st_size==4096054
        buf=path.read_bytes()
        def px(x,y):
            off=54+4*((799-y)*1280+x)
            return int.from_bytes(buf[off:off+3],'little')
        assert px(1050,230)==0x49415f,hex(px(1050,230))
        assert px(1218,640)==0x42414f,hex(px(1218,640))
        code=x.XKeysymToKeycode(d,65307)
        t.XTestFakeKeyEvent(d,code,1,0)
        t.XTestFakeKeyEvent(d,code,0,0)
        x.XFlush(d)
        assert p.wait(timeout=4)==0
        print('X11, pause, geometry, BMP and exit OK')
    finally:
        if p.poll() is None: p.terminate()
