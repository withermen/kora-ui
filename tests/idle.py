import subprocess as sp, time,json
from pathlib import Path
app=sp.Popen(['build/direct/app'])
try:
    time.sleep(1)
    log=sp.check_output(['python3','tools/monitor.py',str(app.pid),'--samples','5'],text=True)
    report=dict(file_bytes=Path('build/direct/app').stat().st_size,samples=[json.loads(line) for line in log.splitlines()])
    Path('build/idle.json').write_text(json.dumps(report,indent=2))
    print(report)
finally:
    app.terminate();app.wait()
