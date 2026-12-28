from pathlib import Path
import argparse,base64,json,hashlib,tarfile
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
p=argparse.ArgumentParser();p.add_argument('--parts',type=Path,required=True);p.add_argument('--key',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--extract',action='store_true');a=p.parse_args()
key=base64.urlsafe_b64decode(a.key.read_bytes().strip());assert len(key)==32,'Expected a 256-bit backup key'
cipher=AESGCM(key);data=(a.parts/'manifest.mubk').read_bytes();manifest=json.loads(cipher.decrypt(data[:12],data[12:],b'MUZEUS-BACKUP-MANIFEST-V1'))
assert manifest['format']=='muzeus-aes256gcm-chunks-v1'
if a.out.exists() and any(a.out.iterdir()):raise SystemExit('Output directory must be empty.')
a.out.mkdir(parents=True,exist_ok=True);archive=a.out/'muzeus-production.tar.gz';h=hashlib.sha256();total=0
with archive.open('xb') as output:
 for part in manifest['parts']:
  assert Path(part['name']).name==part['name'],'Invalid part path'
  encrypted=(a.parts/part['name']).read_bytes();assert hashlib.sha256(encrypted).hexdigest()==part['encrypted_sha256'],'Encrypted part hash mismatch'
  plain=cipher.decrypt(encrypted[:12],encrypted[12:],part['name'].encode());assert len(plain)==part['size'] and hashlib.sha256(plain).hexdigest()==part['sha256']
  output.write(plain);h.update(plain);total+=len(plain)
assert h.hexdigest()==manifest['sha256'] and total==manifest['size'],'Archive verification failed'
for extra in manifest.get('supplements',[]):
 assert Path(extra['name']).name==extra['name']
 encrypted=(a.parts/extra['name']).read_bytes();assert hashlib.sha256(encrypted).hexdigest()==extra['encrypted_sha256']
 plain=cipher.decrypt(encrypted[:12],encrypted[12:],extra['name'].encode());assert hashlib.sha256(plain).hexdigest()==extra['sha256']
 target=a.out/extra['archive'];assert target.parent==a.out;target.write_bytes(plain)
 if a.extract:
  with tarfile.open(target) as t:t.extractall(a.out,filter='data')
if a.extract:
 with tarfile.open(archive) as t:t.extractall(a.out,filter='data')
print('Backup authenticated, decrypted and SHA256 verified. No production services were changed.')
