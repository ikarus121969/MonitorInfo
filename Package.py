"""Package compiled DLLs and skin; reject missing or wrong-architecture DLLs."""
from pathlib import Path
import struct, zipfile
root=Path(__file__).resolve().parent
dist=root/'dist'
for arch,machine in [('32bit',0x14c),('64bit',0x8664)]:
    p=dist/'Plugins'/arch/'MonitorInfo.dll'
    data=p.read_bytes()
    if data[:2]!=b'MZ': raise ValueError(f'Not a PE file: {p}')
    offset=struct.unpack_from('<I',data,0x3c)[0]
    if data[offset:offset+4]!=b'PE\0\0' or struct.unpack_from('<H',data,offset+4)[0]!=machine:
        raise ValueError(f'Wrong architecture: {p}')
    n_sections=struct.unpack_from('<H',data,offset+6)[0]
    optional_size=struct.unpack_from('<H',data,offset+20)[0]
    optional=offset+24
    magic=struct.unpack_from('<H',data,optional)[0]
    if magic not in (0x10b,0x20b): raise ValueError(f'Invalid optional header: {p}')
    directory=optional+(96 if magic==0x10b else 112)
    export_rva,export_size=struct.unpack_from('<II',data,directory)
    section_base=optional+optional_size
    def to_offset(rva):
        for section in range(n_sections):
            vsize,vaddr,rawsize,raw=struct.unpack_from('<IIII',data,section_base+40*section+8)
            if vaddr<=rva<vaddr+max(vsize,rawsize) and rva-vaddr<rawsize:
                return raw+rva-vaddr
        raise ValueError(f'Invalid export RVA in {p}: {rva}')
    if not export_rva or not export_size: raise ValueError(f'No exports: {p}')
    export=to_offset(export_rva)
    count=struct.unpack_from('<I',data,export+24)[0]
    names_rva=struct.unpack_from('<I',data,export+32)[0]
    names=set()
    for i in range(count):
        rva=struct.unpack_from('<I',data,to_offset(names_rva)+4*i)[0]
        start=to_offset(rva)
        names.add(data[start:data.index(b'\0',start)].decode('ascii'))
    missing={'Initialize','Reload','Update','GetString','Finalize'}-names
    if missing: raise ValueError(f'Missing Rainmeter exports in {p}: {sorted(missing)}')
version = (root / 'VERSION').read_text(encoding='ascii').strip()
metadata=f'[rmskin]\r\nName=MonitorInfo\r\nAuthor=ikarus1969\r\nVersion={version}\r\nMinimumRainmeter=4.5.0\r\nMinimumWindows=10.0\r\nLoadType=Skin\r\nLoad=MonitorInfo\\Test.ini\r\n'
out=dist/'MonitorInfo.rmskin'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as z:
    z.writestr('RMSKIN.ini',metadata.encode('utf-16'))
    for arch in ('32bit', '64bit'):
        plugin = dist / 'Plugins' / arch / 'MonitorInfo.dll'
        z.write(plugin, plugin.relative_to(dist).as_posix())
    skin = dist / 'Skins' / 'MonitorInfo'
    for p in sorted(skin.rglob('*')):
        if p.is_file():
            z.write(p, p.relative_to(dist).as_posix())
size=out.stat().st_size
with out.open('ab') as f: f.write(struct.pack('<Q',size)+b'\0RMSKIN\0')
print(out)
