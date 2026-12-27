from pathlib import Path
import ctypes as c,subprocess as sp,time
x=c.CDLL('libX11.so.6')
t=c.CDLL('libXtst.so.6')
x.XOpenDisplay.restype=c.c_void_p
d=c.c_void_p(x.XOpenDisplay(None));assert d.value
def event(xpos,ypos,down):
    t.XTestFakeMotionEvent(d,0,xpos,ypos,0)
    t.XTestFakeButtonEvent(d,1,down,0)
    x.XFlush(d);time.sleep(.16)
def click(xpos,ypos):
    event(xpos,ypos,1);event(xpos,ypos,0)
def key(code):
    for down in [1,0]:t.XTestFakeKeyEvent(d,x.XKeysymToKeycode(d,code),down,0)
    x.XFlush(d);time.sleep(.18)
def frame(name):
    dest=Path('build')/(name+'.png')
    sp.run(['import','-window','root','-crop','1000x640+0+0','+repage','-strip',dest],check=True)
    return dest.read_bytes()
p=sp.Popen(['build/direct/board'])
try:
    time.sleep(.45)
    a=frame('board')
    key(ord('s'))
    assert frame('page')!=a
    event(240,230,1);event(288,230,0)
    assert frame('split')!=a
    click(715,45)
    form=frame('components')
    assert form!=a
    click(624,305)
    modal=frame('dialog')
    assert modal!=form
    key(65293)
    event(373,40,1);event(524,40,0)
    tab=frame('tabs')
    assert tab!=form
    key(65481)
    assert frame('dev')!=tab
    key(65307)
    assert p.wait(timeout=4)==0
finally:
    if p.poll() is None:p.terminate();p.wait()
