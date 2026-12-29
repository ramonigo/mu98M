from pathlib import Path
import argparse,secrets,os,json
p=argparse.ArgumentParser();p.add_argument('--server-dir',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parent;s=a.server_dir.resolve();out=r/'.env'
if out.exists():raise SystemExit('.env already exists; not overwritten.')
values=dict(line.split('=',1) for line in (s/'.runtime.env').read_text().splitlines() if '=' in line)
values.update(WEB_PORT='8080',SESSION_SECRET=secrets.token_urlsafe(48),ADMIN_USER='admin',ADMIN_PASS=secrets.token_urlsafe(24),TRUST_PROXY='0',TIMEZONE='America/Sao_Paulo',EDITOR_ENABLED='1',EDITOR_API_URL='http://127.0.0.1:8090',EDITOR_MU_ROOT=str(s),MU_WEB_CLIENT_DIR=str(r/'web-client'),MU_WEB_SERVER_HOST='127.0.0.1',MU_WEB_PORTS='44405,55901',MU_WEB_ORIGINS='http://localhost:8080,http://127.0.0.1:8080')
out.write_text(''.join(k+'='+json.dumps(v)+'\n' for k,v in values.items()));out.chmod(0o600)
print('Web configured. Read the generated .env locally for the admin password.')
