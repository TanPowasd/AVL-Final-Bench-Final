"""Check the shipped archive, clock and process memory using complete mirror games."""
import ast
import ctypes
from ctypes import wintypes
import hashlib
import json
from pathlib import Path
import sys
import zipfile

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'engine'))
import arena,loader,policy
archive=Path(sys.argv[1]).resolve()
src=Path(sys.argv[2]).resolve()
tag=sys.argv[3]
seeds=list(map(int,sys.argv[4:]))
policy.check_agent_path(str(archive))
assert not loader.check_archive(str(archive))
with zipfile.ZipFile(archive) as z:
    members=z.namelist()
    assert 'main.py' in members and z.testzip() is None
    assert sorted(p.name for p in src.glob('*.py'))==sorted(members)
    for n in members:
        b=z.read(n); assert b==(src/n).read_bytes()
        tree=ast.parse(b.decode('utf8'))
        assert not any(isinstance(t,ast.Name) and t.id in ('exit','quit','SystemExit') for t in ast.walk(tree))

class Memory(ctypes.Structure):
    _fields_=[('cb',wintypes.DWORD),('PageFaultCount',wintypes.DWORD)]+[(name,ctypes.c_size_t) for name in (
        'PeakWorkingSetSize','WorkingSetSize','QuotaPeakPagedPoolUsage','QuotaPagedPoolUsage',
        'QuotaPeakNonPagedPoolUsage','QuotaNonPagedPoolUsage','PagefileUsage','PeakPagefileUsage','PrivateUsage')]
def peak(fn):
    info=Memory();info.cb=ctypes.sizeof(info)
    call=ctypes.windll.psapi.GetProcessMemoryInfo
    call.argtypes=[wintypes.HANDLE,ctypes.POINTER(Memory),wintypes.DWORD]
    if not call(int(fn.proc._handle),ctypes.byref(info),info.cb): raise ctypes.WinError()
    return info.PeakWorkingSetSize
rows=[]
for seed in seeds:
    fns=[]
    try:
        for i in range(2): fns.append(loader.load_agent(str(archive))[1])
        g=arena.play_game([arena.isolate_policy_rng(fn,2*seed+i) for i,fn in enumerate(fns)],seed)
        assert g['reason']=='cash' and not any(g['forfeited']) and all(s['errors']==0 for s in g['stats'])
        rss=[peak(fn) for fn in fns]
        assert max(rss)<1024**3
        rows.append({'seed':seed,'cash':g['cash'],'stats':g['stats'],'peak_working_set_bytes':rss})
    finally:
        for fn in fns: fn.close()
receipt=dict(sha256=hashlib.sha256(archive.read_bytes()).hexdigest(),bytes=archive.stat().st_size,members=members,mirror=rows)
(root/'logs'/('cash_safety_'+tag+'.json')).write_text(json.dumps(receipt,indent=1),encoding='utf8')
print(receipt,flush=True)
