from pathlib import Path
import argparse,subprocess,tarfile,zipfile,hashlib,io,json,os
p=argparse.ArgumentParser();p.add_argument('--server-binaries',type=Path,required=True);p.add_argument('--windows-binaries',type=Path,required=True);p.add_argument('--web-binaries',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--server-only',action='store_true');a=p.parse_args()
r=Path(__file__).resolve().parents[1];a.output.mkdir(parents=True,exist_ok=True)
files=[Path(x) for x in subprocess.check_output(['git','-C',str(r),'ls-files'],text=True).splitlines()]
audio={'.mp3','.wav','.ogg','.mid','.midi','.flac','.opus','.mp4'}
def safe(rel):
 return not any(x.lower() in {'user','cache','screenshots','keys','ravenpets','node_modules','.git'} for x in rel.parts) and rel.suffix.lower() not in audio|{'.key','.pem','.pfx','.p12','.dmp','.log','.mubk','.progress'} and rel.name not in {'.env','Config.ini','files.txt'}
def tracked(prefix):
 return {x.relative_to(prefix).as_posix():r/x for x in files if x.is_relative_to(prefix) and safe(x.relative_to(prefix))}
assets={}
for folder in ['Content','Data','System']:
 for name,path in tracked(Path('client/bin/Client')/folder).items():assets[folder+'/'+name]=path
assert assets and any('spirit' in name.lower() for name in assets),'Game assets missing'
def value(v):return v if isinstance(v,bytes) else v.read_bytes()
def docs(mapping):
 mapping['LICENSE']=(r/'LICENSE');mapping['NOTICE.md']=r/'NOTICE.md';mapping['README.pt-BR.md']=r/'docs/READY.pt-BR.md';mapping['README.en.md']=r/'docs/READY.en.md'
def archive(name,folder,mapping):
 target=a.output/name
 if name.endswith('.zip'):
  with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
   for n,v in sorted(mapping.items()):z.writestr(folder+'/'+n,value(v))
 else:
  with tarfile.open(target,'w:gz',compresslevel=6) as t:
   for n,v in sorted(mapping.items()):
    data=value(v);data=data.replace(b'\r\n',b'\n') if n.endswith('.sh') else data;info=tarfile.TarInfo(folder+'/'+n);info.size=len(data);info.mode=0o755 if n.endswith('.sh') or ('/' not in n and n.startswith('mu-')) or n.split('/')[-1] in {'GameServer','DataServer','JoinServer','ConnectServer'} else 0o644;t.addfile(info,io.BytesIO(data))
 print(name+' packaged.',flush=True)
server=tracked(Path('server/MuServer/Data'));server={'Data/'+k:v for k,v in server.items()}
for svc,prefix in [('ConnectServer','server/MuServer/ConnectServer'),('JoinServer','server/MuServer/MySQL/JoinServer'),('DataServer','server/MuServer/MySQL/DataServer'),('GameServer','server/MuServer/GameServer/DATA')]:
 for n,v in tracked(Path(prefix)).items():
  if n.endswith(('.exe','.pdb','.dll')):continue
  server[svc+('/Data/' if svc=='GameServer' else '/')+n]=v
 server[svc+'/'+svc]=a.server_binaries/svc
for name in ['mu-data','mu-trace','mu-guard','mu-patch']:
 if (a.server_binaries/name).exists():server[name]=a.server_binaries/name
for n,v in tracked(Path('server/MuServer/MySQL/DB')).items():
 if n!='PoblateDatabase.sql':server['sql/'+n]=v
server['configure-native.py']=r/'scripts/runtime/configure-native.py';server['run-server.sh']=r/'scripts/runtime/run-server.sh';server['systemd/mu98m@.service']=r/'scripts/native/mu98m@.service'
server['ConnectServer/ServerList.dat']=b'0 "MU98M" "127.0.0.1" 55901 "SHOW"\nend\n'
docs(server);archive('mu98m-server-linux-amd64.tar.gz','mu98m-server',server)
if a.server_only:raise SystemExit(0)
windows=dict(assets);windows['main.exe']=a.windows_binaries/'main.exe';windows['MuZeus Launcher.exe']=r/'launcher/bin/MuZeus Launcher.exe';windows['Launcher.ini']=b'[Links]\nSiteUrl=http://127.0.0.1:8080/\nStoreUrl=http://127.0.0.1:8080/shop\n[Update]\nManifestUrl=\n'
windows['Config.ini']=b'[Window]\nWindowMode=1\nFpsLimit=60\nRenderBackend=opengl\n[Sound]\nEnableSound=0\nEnableMusic=0\n[User]\nUsername=\n[Language]\nLangSelection=Por\n';docs(windows);archive('mu98m-client-windows-x64.zip','mu98m-client',windows)
web={}
for prefix in ['web','editor']:
 for n,v in tracked(Path(prefix)).items():web[prefix+'/'+n]=v
for n,v in assets.items():web['web-client/game/'+n]=v
lines=[]
for n,v in sorted(assets.items()):data=value(v);lines.append(n+'\t'+str(len(data))+'\t\t'+hashlib.sha1(data).hexdigest()[:10])
web['web-client/game/files.txt']=('\n'.join(lines)+'\n').encode()
for name in ['main.html','main.js','main.wasm','main-asyncify.js','main-asyncify.wasm']:web['web-client/'+name]=a.web_binaries/name
web['configure-web.py']=r/'scripts/runtime/configure-web.py';web['run-web.sh']=r/'scripts/runtime/run-web.sh';web['.env.example']=r/'.env.example';docs(web);archive('mu98m-web.tar.gz','mu98m-web',web)
