from pathlib import Path
import argparse,secrets,re
p=argparse.ArgumentParser();p.add_argument('--host',default='127.0.0.1');a=p.parse_args()
root=Path(__file__).resolve().parents[1];out=root/'.env'
if out.exists():raise SystemExit('.env already exists; not overwritten.')
template=(root/'.env.example').read_text()
db=secrets.token_urlsafe(24)
values=dict(MYSQL_ROOT_PASSWORD=secrets.token_urlsafe(32),MYSQL_PASSWORD=db,DB_PASS=db,SESSION_SECRET=secrets.token_urlsafe(48),ADMIN_PASS=secrets.token_urlsafe(24),PUBLIC_IP=a.host,SEED_TEST_DATA='0')
for key,value in values.items():template=re.sub(r'(?m)^'+key+r'=.*$',lambda m:key+'='+value,template)
out.write_text(template);out.chmod(0o600)
print('Local .env created with random secrets. Read it locally; do not commit it.')
