from pathlib import Path
import argparse,base64,re
from cryptography.hazmat.primitives.asymmetric import rsa
from cryptography.hazmat.primitives import serialization
p=argparse.ArgumentParser();p.add_argument('--out',type=Path,required=True);p.add_argument('--source',type=Path,required=True);a=p.parse_args()
a.out.mkdir(parents=True,exist_ok=True);private=a.out/'private.pem'
if private.exists():raise SystemExit('Key already exists; refusing to replace it.')
key=rsa.generate_private_key(public_exponent=65537,key_size=3072)
private.write_bytes(key.private_bytes(serialization.Encoding.PEM,serialization.PrivateFormat.PKCS8,serialization.NoEncryption()));private.chmod(0o600)
public=key.public_key();(a.out/'public.pem').write_bytes(public.public_bytes(serialization.Encoding.PEM,serialization.PublicFormat.SubjectPublicKeyInfo))
numbers=public.public_numbers()
def b64(n):return base64.b64encode(n.to_bytes((n.bit_length()+7)//8,'big')).decode()
xml='<RSAKeyValue><Modulus>'+b64(numbers.n)+'</Modulus><Exponent>'+b64(numbers.e)+'</Exponent></RSAKeyValue>'
(a.out/'public.xml').write_text(xml)
s=a.source.read_text(encoding='utf-8')
s,n=re.subn(r'(private const string UpdatePublicKeyXml\s*=\s*)"[^"]*"',lambda m:m[1]+'"'+xml+'"',s);assert n==1,'Launcher public-key field not found'
a.source.write_text(s,encoding='utf-8')
print('Operator signing key created; only its public key was installed into launcher source.')
