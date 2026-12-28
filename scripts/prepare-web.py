from pathlib import Path
import hashlib,shutil
r=Path(__file__).resolve().parents[1];out=r/'web-client';out.mkdir(exist_ok=True)
for name in ['main.html','main.js','main.wasm','main-asyncify.js','main-asyncify.wasm']:
 source=r/'client/bin/Web'/name
 if not source.exists():raise SystemExit('Build the web client first: '+str(source))
 shutil.copy2(source,out/name)
source=r/'client/bin/Client';game=out/'game';game.mkdir(exist_ok=True)
for folder in ['Content','Data','System']:shutil.copytree(source/folder,game/folder,dirs_exist_ok=True)
lines=[]
for f in sorted(game.rglob('*')):
 if f.is_file() and f.name!='files.txt':
  digest=hashlib.sha1(f.read_bytes()).hexdigest()[:10]
  lines.append(f'{f.relative_to(game).as_posix()}\t{f.stat().st_size}\t\t{digest}')
(game/'files.txt').write_text('\n'.join(lines)+'\n')
print('Web build and indexed assets packaged under web-client/.')
