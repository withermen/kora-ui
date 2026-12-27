"""Sample a host process and its current children. CPU % uses one core as 100%."""
import argparse,time,json,psutil
ap=argparse.ArgumentParser()
ap.add_argument('pid',type=int)
ap.add_argument('--samples',type=int,default=10)
ap.add_argument('--seconds',type=float,default=1)
args=ap.parse_args()
proc=psutil.Process(args.pid)
def read():
    cpu=pss=0
    for p in [proc]+proc.children(recursive=True):
        try:
            t=p.cpu_times()
            cpu+=t.user+t.system
            pss+=p.memory_full_info().pss
        except psutil.NoSuchProcess:pass
    return time.monotonic(),cpu,pss
at,previous,_=read()
for _ in range(args.samples):
    time.sleep(args.seconds)
    now,cpu,pss=read()
    print(json.dumps(dict(cpu_pct=round(max(0,cpu-previous)*100/(now-at),2),
                          pss_mib=round(pss/1048576,3))),flush=True)
    previous,at=cpu,now
