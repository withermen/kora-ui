"""Run the guest, read QEMU's own display, compare to the RGB channels of the host frame."""
import os, pathlib, subprocess, time
root=pathlib.Path('build')
log=root/'compare.log'
image=root/'qemu.ppm'
log.unlink(missing_ok=True)
image.unlink(missing_ok=True)
qemu=os.getenv('QEMU','qemu-system-x86_64')
args=[qemu,'-m','128','-vga','vmware','-nic','none','-display','none','-no-reboot',
      '-kernel','build/kora.elf','-debugcon','file:build/compare.log','-monitor','stdio']
with subprocess.Popen(args,stdin=subprocess.PIPE,stdout=subprocess.DEVNULL) as process:
    try:
        stop=time.monotonic()+45
        while not log.exists() or 'FORMA_OK PASS' not in log.read_text():
            if process.poll() is not None or time.monotonic()>stop: raise RuntimeError('Boot failed')
            time.sleep(.1)
        time.sleep(.25)
        process.communicate(b'screendump build/qemu.ppm\nquit\n',timeout=6)
    finally:
        if process.poll() is None: process.kill()
with image.open('rb') as stream:
    assert stream.readline().strip()==b'P6'
    assert stream.readline().split()==[b'1280',b'800']
    assert stream.readline().strip()==b'255'
    data=stream.read()
host=(root/'forma.bgra').read_bytes()
assert len(host)==4096000 and len(data)==3072000
for channel in range(3):
    assert data[channel::3]==host[2-channel::4], 'Guest image differs from the host frame'
print(log.read_text())
print('QEMU vs host: all 1024000 RGB pixels match.')
