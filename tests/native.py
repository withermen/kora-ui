"""Exercise a normal roca build with the installed library under Xvfb."""
import ctypes as c,subprocess as sp,time
x=c.CDLL('libX11.so.6')
t=c.CDLL('libXtst.so.6')
x.XOpenDisplay.restype=x.XGetImage.restype=c.c_void_p
d=c.c_void_p(x.XOpenDisplay(None)); assert d.value
root=x.XDefaultRootWindow(d)
def wait(color):
    for _ in range(150):
        im=c.c_void_p(x.XGetImage(d,root,100,180,1,1,c.c_ulong(-1),2))
        assert im.value
        seen=x.XGetPixel(im,0,0)&0xffffff
        x.XDestroyImage(im)
        if seen==color:return
        time.sleep(.02)
    raise AssertionError((hex(seen),p.poll()))
p=sp.Popen(['build/native/app'])
try:
    wait(0x927aff)
    t.XTestFakeMotionEvent(d,0,90,290,0)
    x.XFlush(d)
    time.sleep(.1)
    for state in (1,0):t.XTestFakeKeyEvent(d,x.XKeysymToKeycode(d,97),state,0)
    x.XFlush(d)
    wait(0x68dabe)
    t.XTestFakeMotionEvent(d,0,90,290,0)
    for state in (1,0):t.XTestFakeButtonEvent(d,1,state,0)
    x.XFlush(d)
    wait(0xfe8221)
    for state in (1,0):t.XTestFakeKeyEvent(d,x.XKeysymToKeycode(d,65307),state,0)
    x.XFlush(d)
    assert p.wait(timeout=5)==0
    print('native build: clipboard, worker, display, click and escape OK')
finally:
    if p.poll() is None:p.terminate();p.wait()
