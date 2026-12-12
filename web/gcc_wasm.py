"""Narrow GCC 14 fallback for the six acyclic drivetrain functions.
Use em++ for general C++. Fail on unfamiliar IR rather than guessing."""
import re
import struct
import subprocess
import tempfile
from pathlib import Path

def u(n):
    return bytes([n]) if n < 128 else bytes([128 | (n & 127)]) + u(n >> 7)

def sized(b):
    return u(len(b)) + b

def vec(items):
    return u(len(items)) + b''.join(items)

def section(tag, items):
    return bytes([tag]) + sized(vec(items))

kind = {'float':125,'double':124,'int':127,'bool':127}
fields = {'wheelRadius':4,'rollSpeedFactor':76,'airDrag':80,'finalDrive':108,'gearRatio':112}
math = {'sqrt':1,'fabs':1,'pow':2,'sin':1,'exp':1}
names = ['Car_'+n for n in ('RollingFactor','EngineBrake','EngineTorque','ThrottleTorque','WheelForce','Resistance')]

def lower(name, src):
    args, text = re.search(r'double '+name+r' \((.*?)\)\n\{(.*?)\n\}',src,re.S).groups()
    types = {}
    for arg in args.split(', '):
        ty,var=arg.split()
        types[var]=ty
    params=list(types.values())
    blocks={}
    for number,body in re.findall(r'<bb (\d+)> \[local count: \d+\]:\n(.*?)(?=\n\n|\Z)',text,re.S):
        blocks[int(number)]=[s.strip().rstrip(';') for s in body.strip().splitlines()]
    decl=dict((v,t) for t,v in re.findall(r'  (double|float|bool) (\w+);',text))
    decl.update(types)
    for lines in blocks.values():
        for line in lines:
            if ' = ' in line:
                var=line.split(' = ')[0].lstrip('# ')
                types[var]=decl.get(var,decl.get(var.rsplit('_',1)[0]))
                assert types[var], var
    def local(v): return u(list(types).index(v))
    def clean(v): return re.sub(r'_\d+\(D\)$','',v)
    def get(v,ty='double'):
        v=clean(v)
        if v in types: return b'\x20'+local(v)
        return b'\x43'+struct.pack('<f',float(v)) if ty=='float' else b'\x44'+struct.pack('<d',float(v))
    def expr(rhs,ty):
        if rhs.startswith('MEM '):
            # Configured record at memory address zero. Only type 0 is exported to the UI.
            field,gear=re.fullmatch(r'MEM .*&g_carTypes\]\[type_\d+\(D\)\]\.(\w+)(?:\[(.*?)\])?',rhs).groups()
            addr=get('type')+b'\x41'+u(2416)+b'\x6c'
            if gear: addr+=get(gear)+b'\x41\x04\x6c\x6a'
            return addr+b'\x2a\x02'+u(fields[field])
        if rhs.startswith('(double) '): return get(rhs[9:])+b'\xbb'
        if rhs.startswith('(float) '): return get(rhs[8:])+b'\xb6'
        if rhs.startswith('-'): return get(rhs[1:])+b'\x9a'
        if ' ? ' in rhs:
            cond,_,a,_,b=rhs.split()
            return get(a)+get(b)+get(cond)+b'\x1b'
        call=re.fullmatch(r'(\w+) \((.*)\)',rhs)
        if call:
            fn,inputs=call.groups()
            ix=(['x87_'+m for m in math]+names).index(fn)
            return b''.join(get(x,'float' if fn in names else 'double') for x in inputs.split(', '))+b'\x10'+u(ix)
        a,op,b=rhs.split()
        dtype=types.get(clean(a),'double')
        code={'+':160,'-':161,'*':162,'/':163,'>=':102,'>':100,'<=':101}[op]
        if dtype=='float': code-=6 if code<110 else 14
        return get(a,dtype)+get(b,dtype)+bytes([code])
    def block(i,prev=0):
        out=b''
        for j,line in enumerate(blocks[i]):
            if line.startswith('return '): return out+get(line[7:])+b'\x0f'
            if line.startswith('if '):
                targets=[int(re.search(r'bb (\d+)',blocks[i][j+k])[1]) for k in (1,3)]
                return out+expr(line[4:-1],'bool')+b'\x04\x40'+block(targets[0],i)+b'\x05'+block(targets[1],i)+b'\x0b\x00'
            var,rhs=line.lstrip('# ').split(' = ')
            if rhs.startswith('PHI'):
                val=next(v.split('(')[0] if '(D)' not in v else v.split(')(')[0]+')' for v in rhs[5:-1].split(', ') if v.endswith('('+str(prev)+')'))
                out+=get(val,types[var])
            else: out+=expr(rhs,types[var])
            out+=b'\x21'+local(var)
        return out+block(i+1,i)
    locals_=vec([bytes([1,kind[t]]) for t in list(types.values())[len(params):]])
    return params,sized(locals_+block(2)+b'\x0b')

def build():
    with tempfile.TemporaryDirectory() as d:
        dump=Path(d)/'drivetrain.opt'
        subprocess.run(['g++-14','-O2','-fno-inline','-ffp-contract=off','-DHT2_PORTABLE','-Isrc/common',
                        '-fdump-tree-optimized='+str(dump),'-c','src/truck/drivetrain.cpp','-o',d+'/d.o'],check=True)
        text=dump.read_text()
    functions=[lower(n,text) for n in names]
    sigs=[['double']*arity for arity in math.values()]+[f[0] for f in functions]
    return (b'\0asm\1\0\0\0'
        +section(1,[b'\x60'+sized(bytes(kind[t] for t in sig))+b'\1\x7c' for sig in sigs])
        +section(2,[sized(b'math')+sized(n.encode())+b'\0'+u(i) for i,n in enumerate(math)])
        +section(3,[u(i+len(math)) for i in range(len(names))])
        +section(5,[b'\0\1'])
        +section(7,[sized(b'memory')+b'\2\0']+[sized(n.encode())+b'\0'+u(i+len(math)) for i,n in enumerate(names)])
        +section(10,[f[1] for f in functions]))
