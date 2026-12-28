from pathlib import Path
import re,sys,subprocess
root=Path(__file__).resolve().parents[1]
skip={'.git','node_modules','build','out','operator-keys','__pycache__'}
errors=[]
patterns=[('private-key',re.compile(rb'-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----')),('github-token',re.compile(rb'gh[pousr]_[A-Za-z0-9_]{32,}')),('production-domain',re.compile(rb'muzeusonline[.](?:duckdns[.]org|servegame[.]com)'))]
try:
 p=subprocess.run(['git','ls-files','-z','--cached','--others','--exclude-standard'],cwd=root,capture_output=True,check=True)
 paths=[root/x.decode('utf-8') for x in p.stdout.split(b'\0') if x]
except subprocess.CalledProcessError:
 paths=[p for p in root.rglob('*') if p.is_file() and not any(x in skip or x.startswith('build-') for x in p.relative_to(root).parts)]
for p in paths:
 if not p.is_file():continue
 rel=p.relative_to(root).as_posix()
 if p.name=='.env' or p.suffix.lower() in {'.key','.pem','.pfx','.p12','.dump','.mubk','.progress'}:errors.append((rel,'private-data filename'));continue
 if p.stat().st_size>90*1024*1024:errors.append((rel,'oversize source file'))
 raw=p.read_bytes()
 if b'\0' not in raw[:8192]:
  for name,pattern in patterns:
   if pattern.search(raw):errors.append((rel,name))
if errors:
 for path,kind in errors:print(kind+': '+path)
 raise SystemExit(1)
print('Public source export checks passed.')
