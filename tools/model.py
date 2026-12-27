"""Convert a trusted local OBJ or glTF 2.0 mesh into a Roca geometry module."""
import argparse,base64,json,math,struct
from pathlib import Path

def index(s,n):
    i=int(s)
    if not i or i>n or i < -n: raise ValueError("OBJ index out of range")
    return i-1 if i>0 else n+i

def obj(path):
    xyz,uv,v,idx=[],[],[],[]
    ids={}
    for line in path.read_text().splitlines():
        a=line.partition('#')[0].split()
        if not a: continue
        if a[0]=='v': xyz.append(tuple(map(float,a[1:4])))
        if a[0]=='vt': uv.append(tuple(map(float,a[1:3])))
        if a[0]!='f':continue
        f=[]
        for ref in a[1:]:
            bits=ref.split('/')
            vertex=xyz[index(bits[0],len(xyz))]
            tex=uv[index(bits[1],len(uv))] if len(bits)>1 and bits[1] else (0,0)
            key=vertex+tex
            if key not in ids:
                ids[key]=len(v);v.append(key)
            f.append(ids[key])
        for j in range(1,len(f)-1): idx.extend((f[0],f[j],f[j+1]))
    return v,idx

def gltf(path):
    doc=json.loads(path.read_text())
    if doc['asset']['version']!='2.0': raise ValueError("glTF 2.0 required")
    buffers=[]
    for b in doc['buffers']:
        uri=b['uri']
        if uri.startswith('data:'):
            data=base64.b64decode(uri.split(',',1)[1],validate=True)
        else:
            src=(path.parent/uri).resolve()
            if not src.is_relative_to(path.parent.resolve()):raise ValueError('buffer outside model folder')
            data=src.read_bytes()
        if len(data)<b['byteLength']: raise ValueError("truncated buffer")
        buffers.append(data)
    def access(i,kind):
        a=doc['accessors'][i]
        if a['type']!=kind or 'sparse' in a or a.get('normalized'):raise ValueError('unsupported accessor')
        view=doc['bufferViews'][a['bufferView']]
        buf=buffers[view['buffer']]
        fmt={5121:'B',5123:'H',5125:'I',5126:'f'}[a['componentType']]
        if (kind=='SCALAR')==(fmt=='f'):raise ValueError('invalid component type')
        unpack=struct.Struct('<'+fmt*{'SCALAR':1,'VEC2':2,'VEC3':3}[kind])
        stride=view.get('byteStride',unpack.size)
        start=a.get('byteOffset',0)
        if stride<unpack.size or start<0 or start+(a['count']-1)*stride+unpack.size>view['byteLength']:
            raise ValueError("invalid glTF range")
        return [unpack.unpack_from(buf,view.get('byteOffset',0)+start+j*stride) for j in range(a['count'])]
    vertices,idx=[],[]
    for primitive in doc['meshes'][0]['primitives']:
        if primitive.get('mode',4)!=4:raise ValueError("TRIANGLES required")
        attr=primitive['attributes']
        xyz=access(attr['POSITION'],'VEC3')
        uv=access(attr['TEXCOORD_0'],'VEC2') if 'TEXCOORD_0' in attr else [(0,0)]*len(xyz)
        if len(uv)!=len(xyz): raise ValueError('UV count mismatch')
        faces=[p[0] for p in access(primitive['indices'],'SCALAR')] if 'indices' in primitive else range(len(xyz))
        if len(faces)%3 or any(p>=len(xyz) for p in faces):raise ValueError('bad indices')
        idx.extend(len(vertices)+p for p in faces)
        vertices.extend(a+b for a,b in zip(xyz,uv))
    return vertices,idx

def convert(path,out):
    v,idx={'.obj':obj,'.gltf':gltf}[path.suffix.lower()](path)
    if not v or not idx:raise ValueError('empty mesh')
    xyz=list(zip(*v))[:3]
    centers=[(min(a)+max(a))/2 for a in xyz]
    scale=320/max(max(a)-min(a) for a in xyz)
    lines=['import koraui',f'pub const MODEL_VERTICES:i64={len(v)}',f'pub const MODEL_INDICES:i64={len(idx)}',
           'pub fn model_load(v:*KPoint3,ix:*u32) {']
    for i,(x,y,z,u,w) in enumerate(v):
        vals=[round((x-centers[0])*scale),round((centers[1]-y)*scale),760+round((centers[2]-z)*scale),
              round(max(0,min(1,u))*1024),round(max(0,min(1,w))*1024)]
        lines.append('    '+'; '.join(f'v[{i}].{key}= {val}' for key,val in zip('xyzuv',vals)))
    for i,num in enumerate(idx):lines.append(f'    ix[{i}]={num}')
    out.write_text('\n'.join(lines+['}','']))
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('input',type=Path)
    ap.add_argument('output',type=Path)
    args=ap.parse_args()
    convert(args.input,args.output)
