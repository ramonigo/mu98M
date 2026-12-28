from __future__ import annotations

import argparse
import os
import base64
import hashlib
import io
import json
import pathlib
import shlex
import sys
import tarfile
import tempfile
import time
import zipfile


WORKSPACE = pathlib.Path(__file__).resolve().parents[1]
LAUNCHER_ROOT = pathlib.Path(__file__).resolve().parent
DEFAULT_CLIENT = WORKSPACE / "client" / "bin" / "Client"
REMOTE_ROOT = os.environ.get("MU_REMOTE_ROOT", "/opt/mu98i").rstrip("/") + "/launcher-updates"
SIGNING_KEY = os.environ.get("MU_SIGNING_KEY", "/opt/mu98i/launcher-signing/private.pem")

sys.path.insert(0, str(WORKSPACE / "tools"))
import remote_mu_server as remote  # noqa: E402


EXCLUDED_NAMES = {
    "config.ini",
    "debug.log",
    "fonts.log",
    "launcher.ini",
    "main.map",
    "main.pdb",
    "muzeus launcher.exe",
    "muzeus.rar",
}
EXCLUDED_PARTS = {"screenshots", ".muzeus-update", ".muzeus-backup"}


def sha256_file(path: pathlib.Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def include_file(root: pathlib.Path, path: pathlib.Path) -> bool:
    relative = path.relative_to(root)
    lowered_parts = {part.lower() for part in relative.parts}
    return (path.name.lower() not in EXCLUDED_NAMES and path.suffix.lower() != ".dmp" and
            not (lowered_parts & EXCLUDED_PARTS))


def existing_hashes(client) -> set[str]:
    try:
        sftp = client.open_sftp()
        try:
            with sftp.open(f"{REMOTE_ROOT}/manifest.json", "rb") as stream:
                envelope = json.loads(stream.read().decode("utf-8"))
        finally:
            sftp.close()
        payload = json.loads(base64.b64decode(envelope["payload"]).decode("utf-8"))
        return {str(item["sha256"]).lower() for item in payload.get("files", [])}
    except Exception:
        return set()


def upload_with_progress(sftp, local: pathlib.Path, remote_path: str) -> None:
    total = local.stat().st_size
    last_percent = -10

    def progress(sent: int, size: int) -> None:
        nonlocal last_percent
        percent = 100 if size == 0 else int((sent * 100) / size)
        if percent >= last_percent + 10 or percent == 100:
            last_percent = percent
            print(f"Upload {local.name}: {percent}%", flush=True)

    sftp.put(str(local), remote_path, callback=progress)
    if total == 0:
        print(f"Upload {local.name}: 100%", flush=True)


def build_launcher_package(output: pathlib.Path) -> None:
    executable = LAUNCHER_ROOT / "bin" / "MuZeus Launcher.exe"
    ini = LAUNCHER_ROOT / "Launcher.ini"
    readme = LAUNCHER_ROOT / "README.md"
    if not executable.is_file():
        raise RuntimeError("Compile o launcher antes de publicar.")
    with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        archive.write(executable, executable.name)
        archive.write(ini, ini.name)
        archive.write(readme, readme.name)


def main() -> int:
    parser = argparse.ArgumentParser(description="Publica atualizacoes assinadas do cliente MuZeus.")
    parser.add_argument("--client", type=pathlib.Path, default=DEFAULT_CLIENT)
    args = parser.parse_args()
    client_root = args.client.resolve()
    if not (client_root / "main.exe").is_file():
        raise RuntimeError(f"Cliente invalido: {client_root}")

    ssh = remote.connect()
    try:
        known_hashes = existing_hashes(ssh)
        files = [path for path in client_root.rglob("*") if path.is_file() and include_file(client_root, path)]
        files.sort(key=lambda item: item.relative_to(client_root).as_posix().lower())
        print(f"Calculando hashes de {len(files)} arquivos...", flush=True)

        payload_files: list[dict[str, object]] = []
        by_hash: dict[str, pathlib.Path] = {}
        for index, path in enumerate(files, 1):
            digest = sha256_file(path)
            relative = path.relative_to(client_root).as_posix()
            payload_files.append(
                {
                    "path": relative,
                    "sha256": digest,
                    "size": path.stat().st_size,
                    "url": f"objects/{digest}",
                }
            )
            by_hash.setdefault(digest, path)
            if index % 500 == 0:
                print(f"Hashes: {index}/{len(files)}", flush=True)

        version = time.strftime("%Y.%m.%d.%H%M%S", time.gmtime())
        payload = {
            "format": 1,
            "version": version,
            "files": payload_files,
            "delete": [],
        }
        payload_bytes = json.dumps(payload, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
        missing = {digest: path for digest, path in by_hash.items() if digest not in known_hashes}
        print(f"Objetos novos: {len(missing)} de {len(by_hash)}", flush=True)

        with tempfile.TemporaryDirectory(prefix="muzeus-publish-") as temporary:
            temp = pathlib.Path(temporary)
            payload_path = temp / "payload.json"
            objects_path = temp / "objects.tar.gz"
            package_path = temp / "MuZeus-Launcher-AutoUpdate.zip"
            payload_path.write_bytes(payload_bytes)
            build_launcher_package(package_path)

            with tarfile.open(objects_path, "w:gz", compresslevel=6) as archive:
                for digest, path in sorted(missing.items()):
                    info = archive.gettarinfo(str(path), arcname=f"objects/{digest}")
                    info.mode = 0o644
                    info.uid = 0
                    info.gid = 0
                    info.uname = "root"
                    info.gname = "root"
                    with path.open("rb") as source:
                        archive.addfile(info, source)

            stage = f"/tmp/muzeus-launcher-publish-{version.replace('.', '')}"
            remote.run(ssh, f"mkdir -p {shlex.quote(stage)}")
            sftp = ssh.open_sftp()
            try:
                upload_with_progress(sftp, payload_path, f"{stage}/payload.json")
                upload_with_progress(sftp, objects_path, f"{stage}/objects.tar.gz")
                upload_with_progress(sftp, package_path, f"{stage}/MuZeus-Launcher-AutoUpdate.zip")
            finally:
                sftp.close()

            publish_script = f"""
set -eu
test -s {shlex.quote(SIGNING_KEY)}
install -d -m 755 {shlex.quote(REMOTE_ROOT)} {shlex.quote(REMOTE_ROOT + '/objects')}
tar -xzf {shlex.quote(stage + '/objects.tar.gz')} -C {shlex.quote(REMOTE_ROOT)}
openssl dgst -sha256 -sign {shlex.quote(SIGNING_KEY)} -out {shlex.quote(stage + '/signature.bin')} {shlex.quote(stage + '/payload.json')}
python3 - {shlex.quote(stage + '/payload.json')} {shlex.quote(stage + '/signature.bin')} {shlex.quote(REMOTE_ROOT + '/manifest.json.new')} <<'PY'
import base64, json, pathlib, sys
payload = pathlib.Path(sys.argv[1]).read_bytes()
signature = pathlib.Path(sys.argv[2]).read_bytes()
envelope = {{'payload': base64.b64encode(payload).decode('ascii'), 'signature': base64.b64encode(signature).decode('ascii')}}
pathlib.Path(sys.argv[3]).write_text(json.dumps(envelope, separators=(',', ':')), encoding='utf-8')
PY
chmod 644 {shlex.quote(REMOTE_ROOT + '/manifest.json.new')}
mv {shlex.quote(REMOTE_ROOT + '/manifest.json.new')} {shlex.quote(REMOTE_ROOT + '/manifest.json')}
cp {shlex.quote(stage + '/MuZeus-Launcher-AutoUpdate.zip')} {shlex.quote(REMOTE_ROOT + '/MuZeus-Launcher-AutoUpdate.zip.new')}
chmod 644 {shlex.quote(REMOTE_ROOT + '/MuZeus-Launcher-AutoUpdate.zip.new')}
mv {shlex.quote(REMOTE_ROOT + '/MuZeus-Launcher-AutoUpdate.zip.new')} {shlex.quote(REMOTE_ROOT + '/MuZeus-Launcher-AutoUpdate.zip')}
rm -rf {shlex.quote(stage)}
"""
            remote.run(ssh, publish_script)
            result = remote.run(
                ssh,
                f"test -s {shlex.quote(REMOTE_ROOT + '/manifest.json')} && "
                f"test -s {shlex.quote(REMOTE_ROOT + '/MuZeus-Launcher-AutoUpdate.zip')} && "
                f"printf 'objects=' && find {shlex.quote(REMOTE_ROOT + '/objects')} -type f | wc -l && "
                f"du -sh {shlex.quote(REMOTE_ROOT)}",
            )
            print(result, end="")
            print(f"Versao publicada: {version}")
    finally:
        ssh.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
