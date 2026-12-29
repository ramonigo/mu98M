from pathlib import Path
import argparse,configparser,getpass,os,secrets
p=argparse.ArgumentParser();p.add_argument('--host',default='127.0.0.1');p.add_argument('--db-host',default='127.0.0.1');p.add_argument('--db-user',default='mu_admin');a=p.parse_args()
r=Path(__file__).resolve().parent;out=r/'.runtime.env'
if out.exists():raise SystemExit('Already configured; existing settings were not overwritten.')
pw=os.environ.get('MU_DB_PASSWORD') or getpass.getpass('MySQL password / Senha MySQL: ')
if not pw or any(c in pw for c in '\r\n'):raise SystemExit('A non-empty single-line database password is required.')
if len(pw.encode())>31:raise SystemExit('This server build accepts database passwords up to31 UTF-8 bytes. Choose another DB password before configuring.')
for folder in ['JoinServer','DataServer']:
 f=r/folder/(folder+'.ini');c=configparser.ConfigParser(interpolation=None);c.optionxform=str;c.read(f)
 for k,v in {'DataBaseHost':'tcp://'+a.db_host,'DataBasePort':'3306','DataBaseUser':a.db_user,'DataBasePass':pw,'DataBaseName':'MuOnline97'}.items():c['DataBaseInfo'][k]=v
 with f.open('w') as stream:c.write(stream,space_around_delimiters=False)
 f.chmod(0o600)
(r/'ConnectServer/ServerList.dat').write_text('0 "MU98M" "'+a.host+'" 55901 "SHOW"\nend\n')
for f in (r/'GameServer/Data').glob('*.dat'):
 t=f.read_text();t=t.replace('192.168.0.86','127.0.0.1');f.write_text(t)
key=secrets.token_urlsafe(32)
out.write_text('DB_HOST='+a.db_host+'\nDB_PORT=3306\nDB_USER='+a.db_user+'\nDB_PASS='+pw+'\nDB_NAME=MuOnline97\nMU_WEB_GATEWAY_KEY='+key+'\nMU_DATA_PATH=../Data/\nMU_GUARD_ENABLED=0\n')
out.chmod(0o600)
print('Configured locally. Database password was not printed. / Configurado sem exibir a senha.')
