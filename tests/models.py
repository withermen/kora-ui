import subprocess as sp,struct,json,base64
from pathlib import Path
out=Path('build/consumer')
raw=struct.pack('<9f3H',-1,0,0,1,0,0,0,1,0,0,1,2)
doc={'asset':{'version':'2.0'},'buffers':[{'uri':'data:application/octet-stream;base64,'+base64.b64encode(raw).decode(),'byteLength':len(raw)}],
     'bufferViews':[{'buffer':0,'byteLength':36},{'buffer':0,'byteOffset':36,'byteLength':6}],
     'accessors':[{'bufferView':0,'componentType':5126,'type':'VEC3','count':3},{'bufferView':1,'componentType':5123,'type':'SCALAR','count':3}],
     'meshes':[{'primitives':[{'attributes':{'POSITION':0},'indices':1}]}]}
(out/'test.gltf').write_text(json.dumps(doc))
for source,name in [('assets/triangle.obj','model.rca'),(out/'test.gltf','converted.rca')]:
    sp.run(['python3','tools/model.py',source,out/name],check=True)
assert (out/'model.rca').read_bytes()==(out/'converted.rca').read_bytes()
sp.run(['roca','build','model.rca','-c','-o','model.o'],cwd=out,check=True)
