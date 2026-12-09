#!/usr/bin/env python3
"""Inspect and slice normal-button recordings without expanding frames."""
import argparse
from pathlib import Path

def read(path):
    runs=[]
    for number,line in enumerate(path.read_text().splitlines(),1):
        fields=line.split('#',1)[0].split()
        if not fields:continue
        repeat=int(fields[0]);assert 1<=repeat<=1000,(path,number,'repeat')
        assert 1<=len(fields)-1<=20,(path,number,'sequence size')
        pairs=[]
        for field in fields[1:]:
            n,k=field.split('/');n=int(n);k=int(k,16)
            assert 0<n<=65535 and 0<=k<=255,(path,number,'pair')
            assert k&0x30!=0x30 and k&0xc0!=0xc0,(path,number,'opposed directions')
            pairs.append((n,k))
        for _ in range(repeat):runs.extend(pairs)
    return runs

def slice_runs(runs,start,end):
    out=[];at=0
    for n,k in runs:
        left=max(start,at);right=min(end,at+n)
        if left<right:
            nout=right-left
            if out and out[-1][1]==k and out[-1][0]+nout<=65535:out[-1]=(out[-1][0]+nout,k)
            else:out.append((nout,k))
        at+=n
    assert 0<=start<=end<=at,(start,end,at)
    return out

def main():
    p=argparse.ArgumentParser();sub=p.add_subparsers(dest='command',required=True)
    q=sub.add_parser('summary');q.add_argument('input',type=Path)
    q=sub.add_parser('slice');q.add_argument('input',type=Path);q.add_argument('output',type=Path);q.add_argument('start',type=int);q.add_argument('end',type=int)
    a=p.parse_args();runs=read(a.input);total=sum(n for n,k in runs)
    if a.command=='summary':
        print(f'{a.input}: {total} frames, {len(runs)} runs, {total/60:.1f} seconds at 60 fps')
        print('Longest runs:',sorted(runs,reverse=True)[:8])
    else:
        assert a.input.resolve()!=a.output.resolve(),'Write a new file, preserving active replay inputs.'
        out=slice_runs(runs,a.start,a.end)
        a.output.write_text(f'# Input frames [{a.start}, {a.end}) from {a.input.name}.\n'+''.join(f'1 {n}/{k:02x}\n' for n,k in out))
        assert sum(n for n,k in out)==a.end-a.start
        print(f'Wrote {a.end-a.start} frames to {a.output}')
if __name__=='__main__':main()
