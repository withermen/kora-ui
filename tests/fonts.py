import subprocess as sp,sys
from pathlib import Path
out=Path('build')
out.mkdir(exist_ok=True)
for font,chars,name in zip(sys.argv[1:],['KA','ğa'],['primary','secondary']):
    sp.run(['python3','tools/fontpack.py',font,out/(name+'.rca'),'--chars',chars,'--name',name],check=True)
(out/'fonttest.rca').write_text('''import src.lib
import primary
import secondary
fn main() -> i64 {
    mut data:[16000]u32
    mut s:KSurface
    if not k_surface(&s,&data[0],16000,200,80,200) { return 1 }
    k_rect(&s,0,0,200,80,0)
    let a=k_run(&s,primary(),secondary(),0,24,"Kağ",18,0xFFFFFF)
    let b=k_run(&s,primary(),secondary(),0,70,"Kağ",36,0xFFFFFF)
    if b<2*a-2 or b>2*a+2 { return 2 }
    if k_run(&s,null,null,120,70,"😀❤",36,0)!=72 { return 3 }
    mut visible:i64=0
    for i in 0..16000 { if (data[i]&0xFFFFFF)!=0 { visible+=1 } }
    if visible<1000 { return 4 }
    return 0
}''')
sp.run(['roca','run',out/'fonttest.rca'],check=True)
