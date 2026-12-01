"""Install a reversible, local-only CFW adapter after CFW has exited.

Keeps an exact original ASAR. Only the main entry is appended and repointed;
all other archive bytes, entries and unpacked resources stay intact.
"""
import argparse
import hashlib
import json
import shutil
import struct
from pathlib import Path

MARKER = '/* EndfieldHUD local client adapter v1 */'
SUPPORTED_MAIN_SHA256 = '8bf45f1dc7eea3823f1165f7cf6261fc03480f348661ef57e41700065ce4c37d'

def entry(header):
    return header['files']['dist']['files']['electron']['files']['main.js']

def unpack(data):
    size, header_size, payload_size, length = struct.unpack_from('<4I', data)
    if size != 4 or header_size < length + 8:
        raise ValueError('Unsupported ASAR header')
    return json.loads(data[16:16+length]), data[8+header_size:]

def patched(data, config):
    header, payload = unpack(data)
    meta = entry(header)
    source = payload[int(meta['offset']):int(meta['offset'])+meta['size']]
    if MARKER.encode() in source:
        raise ValueError('Adapter is already installed')
    if hashlib.sha256(source).hexdigest() != SUPPORTED_MAIN_SHA256:
        raise ValueError('Unsupported CFW client version; archive was not changed')
    extra = ('\n;' + MARKER + '\ntry{require(require("path").join(process.resourcesPath,"endfield-client-adapter.cjs")).start('
             + json.dumps(str(config.resolve())) + ');}catch(e){}\n').encode()
    source += extra
    meta['offset'], meta['size'] = str(len(payload)), len(source)
    digest = hashlib.sha256(source).hexdigest()
    meta['integrity'] = {'algorithm':'SHA256','hash':digest,'blockSize':4194304,
                         'blocks':[hashlib.sha256(source[i:i+4194304]).hexdigest() for i in range(0,len(source),4194304)]}
    raw = json.dumps(header, ensure_ascii=False, separators=(',',':')).encode()
    pad = (-len(raw)) % 4
    result = struct.pack('<4I',4,8+len(raw)+pad,4+len(raw)+pad,len(raw))+raw+b'\0'*pad+payload+source
    check, body = unpack(result)
    assert hashlib.sha256(body[int(entry(check)['offset']):]).hexdigest() == digest
    return result

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--resources',type=Path,required=True)
    parser.add_argument('--config',type=Path,required=True)
    parser.add_argument('--restore',action='store_true')
    args=parser.parse_args()
    archive=args.resources/'app.asar'
    backup=args.resources/'app.asar.endfield-original'
    if args.restore:
        if not backup.is_file():raise ValueError('Original backup is missing')
        shutil.copy2(backup,archive)
        print('Restored exact original CFW archive');return
    data=archive.read_bytes()
    header, payload=unpack(data)
    meta=entry(header)
    current_main=payload[int(meta['offset']):int(meta['offset'])+meta['size']]
    if MARKER.encode() in current_main:
        if not backup.is_file():raise ValueError('Original backup is missing; refusing adapter update')
        original_header,original_payload=unpack(backup.read_bytes())
        original_meta=entry(original_header)
        original_main=original_payload[int(original_meta['offset']):int(original_meta['offset'])+original_meta['size']]
        if hashlib.sha256(original_main).hexdigest()!=SUPPORTED_MAIN_SHA256:raise ValueError('Backup version is unsupported')
        # Existing ASAR loader stays byte-for-byte unchanged on adapter updates.
        shutil.copy2(Path(__file__).with_name('cfw-client-adapter.cjs'),args.resources/'endfield-client-adapter.cjs')
        print('Updated installed adapter; ASAR loader and original backup were not changed.')
        return
    output=patched(data,args.config)
    if backup.exists() and backup.read_bytes()!=data:
        raise ValueError('Existing backup differs; refusing to overwrite another client version')
    if not backup.exists():shutil.copy2(archive,backup)
    shutil.copy2(Path(__file__).with_name('cfw-client-adapter.cjs'),args.resources/'endfield-client-adapter.cjs')
    staging=archive.with_suffix('.endfield-staging')
    staging.write_bytes(output)
    staging.replace(archive)
    print('Installed local adapter; original ASAR preserved. No user configuration was edited.')

if __name__=='__main__':main()
