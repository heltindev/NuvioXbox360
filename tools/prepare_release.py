"""Build clean release archives and a source publication manifest; never include local credentials."""
import base64
import hashlib
import json
import os
from pathlib import Path
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
VERSION = 'v1.1.0-preview.1'
EXCLUDED = {'.git', '.vs', 'bin', 'obj', 'build', 'Debug', 'Release', '__pycache__', 'dist', 'NuvioCache', 'Downloads', 'ffmpeg360-h264-xenon-main', 'NUVIO_PC_CODIGO_FONTE', 'REFERENCIANUVIO'}
SOURCE_ROOTS = {'VisualStudio2010', 'tools', 'assets', 'docs'}
SOURCE_FILES = {'.gitignore', 'README.md', 'ROADMAP.md', 'LICENSE', 'NOTICE.md', 'INSTALL-ON-XBOX.txt', 'nuvio.example.cfg'}
BINARY_BUILD = {'.obj', '.lib', '.exe', '.dll', '.pdb', '.idb', '.ilk', '.xdb', '.tlog', '.pyc', '.log', '.xex'}
PRIVATE_FILES = {'nuvio.cfg', 'nuvio_session.dat', 'nuvio_session.dat.tmp',
                 'nuvio_home.cache', 'nuvio_search.cache', 'nuvio_last_torrent.meta', 'nuvio_ui.cfg', 'nuvio_ui.cfg.tmp', 'nuvio_p2p.cfg', 'nuvio_performance.cfg', 'log.txt', 'nuvio_diagnostic.tmp', 'nuvio_diagnostic_cfg.tmp'}

def source_files():
    for file in ROOT.rglob('*'):
        relative = file.relative_to(ROOT)
        if relative.parts[0] not in SOURCE_ROOTS and relative.as_posix() not in SOURCE_FILES:
            continue
        if not file.is_file() or any(part in EXCLUDED or part.startswith("_backup_") for part in relative.parts):
            continue
        if '.bak_' in file.name or file.name.startswith('_patch_'):
            continue
        if file.name.lower().startswith(('nuvio_watch_', 'errores')) or file.name.lower().endswith(('_log.txt', '-log.txt')):
            continue
        if file.suffix.lower() in BINARY_BUILD or file.name.lower() in PRIVATE_FILES or file.suffix.lower() in ('.cache', '.dat', '.meta'):
            continue
        if file.suffix.lower() in ('.local','.user','.suo','.sdf','.opensdf','.rar','.zip','.7z'):
            continue
        yield file

def publish(file):
    relative = file.relative_to(ROOT).as_posix()
    if '/ThirdParty/x360-homebrew-libs/' not in relative:
        return True
    vendor = relative.split('/ThirdParty/x360-homebrew-libs/')[1]
    if vendor.startswith('example/'):
        return False
    xenon_patches = {
        'external/ffmpeg360/libavcodec/h264dsp.c',
        'external/ffmpeg360/libavcodec/dsputil.c',
        'external/ffmpeg360/libavcodec/xbox360/h264_chroma_xb.c',
        'external/ffmpeg360/libavcodec/xbox360/h264_qpel_xb.c',
        'external/ffmpeg360/libavcodec/xbox360/h264_weight_xb.c',
        'external/ffmpeg360/libavcodec/xbox360/xenon_vmx_safe.h',
        'external/ffmpeg360/NOTICE-XENON.md',
        'external/ffmpeg360/COPYING.LGPLv2.1',
        'external/ffmpeg360/COPYING.LGPLv3',
    }
    return (vendor.split('/')[0] in ('https','video','guard','log') or
            '/' not in vendor or file.suffix in ('.vcxproj','.props') or
            vendor in xenon_patches or vendor in ('external/mbedtls/LICENSE','external/ffmpeg360/COPYING.GPLv2',
                       'external/ffmpeg360/COPYING.GPLv3','external/ffmpeg360/LICENSE'))

def main():
    if len(sys.argv)>1 and sys.argv[1]=='--manifest-chunk':
        text=(Path(os.environ['TEMP'])/'nuvio-publish-manifest.json').read_text()
        start=int(sys.argv[2]);print(json.dumps(text[start:start+24576],ensure_ascii=True));return
    dist=ROOT/'dist'
    dist.mkdir(exist_ok=True)
    files=list(source_files())
    xex=ROOT/'VisualStudio2010/Release/NUVIO.xex'
    assert xex.read_bytes()[:4]==b'XEX2'
    report=json.loads((ROOT/'docs/UI89-VALIDATION.json').read_text())
    assert hashlib.sha256(xex.read_bytes()).hexdigest()==report['artifact']['sha256'], 'XEX differs from validated build'
    with zipfile.ZipFile(dist/f'NUVIO-{VERSION}-source.zip','w',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
        for file in files:
            archive.write(file, 'Nuvio-source/'+file.relative_to(ROOT).as_posix())
    with zipfile.ZipFile(dist/f'NUVIO-{VERSION}-Xbox360.zip','w',zipfile.ZIP_DEFLATED) as archive:
        archive.write(xex,'Nuvio/NUVIO.xex')
        for name in ['README.md','INSTALL-ON-XBOX.txt','docs/RELEASE_NOTES.md',
                     'docs/UI86-CHANGES.md','docs/PERFORMANCE-STREAMING.md','docs/UI87-VALIDATION.json',
                     'docs/DIAGNOSTICS-LOG.md','docs/UI88-VALIDATION.json','docs/DIAGNOSTIC-CLIPS.json',
                     'docs/TORRENTIO-BENCHMARK.md','docs/UI89-VALIDATION.json',
                     'docs/UI85-HARDWARE-ACCEPTANCE.md','docs/UI86-VALIDATION.json',
                     'NOTICE.md','LICENSE']:
            archive.write(ROOT/name,'Nuvio/'+name)
        archive.write(ROOT/'VisualStudio2010/ThirdParty/simple360player/COPYING','Nuvio/COPYING-GPL-3.0.txt')
    with zipfile.ZipFile(dist/f'NUVIO-{VERSION}-Xbox360.zip') as archive:
        names=archive.namelist()
        assert all(name.startswith('Nuvio/') and '..' not in Path(name).parts for name in names)
        assert [name for name in names if name.lower().endswith('.xex')]==['Nuvio/NUVIO.xex']
        assert archive.read('Nuvio/NUVIO.xex')==xex.read_bytes()
    entries=[]
    for file in files:
        if not publish(file):
            continue
        raw=file.read_bytes()
        try:
            content=raw.decode('utf-8')
            entries.append({'path':file.relative_to(ROOT).as_posix(),'mode':'100644','type':'blob','content':content})
        except UnicodeDecodeError:
            # Keep original binary/legacy-encoded source bytes via the Git blob API.
            entries.append({'path':file.relative_to(ROOT).as_posix(),'encoding':'base64',
                            'content':base64.b64encode(raw).decode()})
    manifest=Path(os.environ['TEMP'])/'nuvio-publish-manifest.json'
    data=json.dumps(entries,ensure_ascii=True)
    manifest.write_text(data)
    checksums=[]
    for file in [xex]+list(dist.glob('NUVIO-'+VERSION+'-*.zip')):
        checksum_name='Nuvio/NUVIO.xex' if file==xex else file.name
        checksums.append(hashlib.sha256(file.read_bytes()).hexdigest()+'  '+checksum_name)
    (dist/'SHA256SUMS.txt').write_text('\n'.join(checksums)+'\n')
    print(json.dumps({'source_files':len(files),'publish_files':len(entries),'manifest_chars':len(data),
                      'checksums':checksums,'packages':[f.name for f in dist.iterdir()]}))

if __name__=='__main__':
    main()