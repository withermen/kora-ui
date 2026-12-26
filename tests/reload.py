"""Xvfb only. Confirm the same X window and state survive a Roca edit."""
import ctypes as c
from pathlib import Path
import os,signal,subprocess as sp,tempfile,time
x=c.CDLL('libX11.so.6')
t=c.CDLL('libXtst.so.6')
x.XOpenDisplay.restype=x.XGetImage.restype=c.c_void_p
d=c.c_void_p(x.XOpenDisplay(None))
root=x.XDefaultRootWindow(d)
def pixel(u,v):
    image=c.c_void_p(x.XGetImage(d,root,u,v,1,1,c.c_ulong(-1),2))
    rgb=x.XGetPixel(image,0,0)&0xffffff
    x.XDestroyImage(image)
    return rgb
def wait(check):
    for _ in range(120):
        if check(): return
        time.sleep(.05)
    raise AssertionError("frame timeout")
def window():
    return sp.check_output(['xwininfo','-root','-tree']).split(b'Kora Studio')[0].splitlines()[-1]
with tempfile.TemporaryDirectory() as temp:
    folder=Path(temp)/'sample'
    sp.run(['./kora','create',folder],check=True)
    sp.run(['./kora','build',folder],check=True)
    proc=sp.Popen(['./kora','dev',folder],start_new_session=True)
    try:
        wait(lambda: pixel(100,100)==0x121424 and pixel(157,263)!=0x242741)
        win=window()
        capture=os.getenv('RECORD')
        if capture:
            recorder=sp.Popen(['ffmpeg','-y','-loglevel','error','-f','x11grab','-framerate','30',
                 '-video_size','800x500','-i',os.getenv('DISPLAY'),'-t','5','-threads','3','-c:v','libx264',
                 '-pix_fmt','yuv420p','-movflags','+faststart','build/Hot-Reload.mp4'])
            time.sleep(1.1)
        t.XTestFakeMotionEvent(d,0,200,300,0)
        for down in (1,0):t.XTestFakeButtonEvent(d,1,down,0)
        x.XFlush(d)
        wait(lambda: pixel(157,263)==0x242741 and pixel(643,263)!=0x242741)
        time.sleep(.5)
        source=folder/'app.rca'
        initial=source.read_text()
        source.write_text(initial.replace('0x121424','0x203040').replace('Kora Studio','Merhaba, Kora!').replace('0xFFB3DA','0xC2FF6A'))
        wait(lambda:pixel(100,100)==0x203040)
        assert pixel(643,263)!=0x242741 and win==window()
        if capture:
            time.sleep(.7)
            for down in (1,0):t.XTestFakeButtonEvent(d,1,down,0)
            x.XFlush(d)
            time.sleep(.75)
            source.write_text(initial)
            wait(lambda:pixel(100,100)==0x121424)
            assert recorder.wait(timeout=12)==0
        print('PASS: same window, new color, selection retained')
    finally:
        if proc.poll() is None:os.killpg(proc.pid,signal.SIGTERM)
        proc.wait()
