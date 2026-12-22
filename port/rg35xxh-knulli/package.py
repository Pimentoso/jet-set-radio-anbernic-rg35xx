"""Build the KNULLI release ZIP using an explicit list of redistributable files."""
from pathlib import Path
import hashlib
import subprocess
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / 'build/rg35xxh-knulli'
ARCHIVE = OUT / 'jet-set-radio-knulli.zip'


def entry(archive, name, data, mode=0o644):
    info = zipfile.ZipInfo(name)
    info.create_system = 3
    info.external_attr = (0o100000 | mode) << 16
    archive.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)


def main():
    subprocess.run(['bash', '-n', HERE / 'Jet Set Radio.sh'], check=True)
    subprocess.run(['bash', HERE / 'link.sh', '--device', '--release'], cwd=ROOT, check=True)
    binary = (OUT / 'jsr-knulli').read_bytes()
    for marker in (b'PORT_DEBUG_', b'PORT_DUMP_', b'PORT_PROFILE', b'PORT_BOOT_LOG',
                   b'JSR_SAMPLE', b'JSR_SYNC_GL', b'JSR_MAC_DISPLAY', b'SH4_TRACE',
                   b'SH4_SKIP', b'CT_FNWATCH', b'--trace-calls', b'--screenshot',
                   b'--keys', b'--fast', b'--press', b'--headless', b'--seconds',
                   b'watchdog:', b'polys.txt', b'texdump/', b'no C yet', b' fps '):
        if marker in binary:
            raise SystemExit(f'Diagnostic marker in release executable: {marker!r}')
    numeric = HERE.parent / 'third_party/sa_numeric'
    license_text = (numeric / 'sh4_fpu_approx.h').read_text().split('*/', 1)[0][2:].strip()
    notice = (numeric / 'NOTICE.md').read_text().split('The files are unchanged.')[0]
    temp = ARCHIVE.with_suffix('.tmp')
    with zipfile.ZipFile(temp, 'w') as archive:
        entry(archive, 'Jet Set Radio.sh', (HERE / 'Jet Set Radio.sh').read_bytes(), 0o755)
        entry(archive, 'jetsetradio/jsr-knulli', binary, 0o755)
        entry(archive, 'jetsetradio/README.md', (HERE / 'README.md').read_bytes())
        entry(archive, 'jetsetradio/NOTICES.txt', (notice + license_text + '\n').encode())
    temp.replace(ARCHIVE)
    print(ARCHIVE)
    print('SHA-256', hashlib.sha256(ARCHIVE.read_bytes()).hexdigest())


if __name__ == '__main__':
    main()
