#!/usr/bin/env python3
"""Aplica os temas solicitados pelo admin usando os arquivos persistentes do host."""
import base64
import fcntl
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import subprocess
import time
import zipfile
import urllib.request

ROOT = Path(os.environ.get('MU_ROOT', '/opt/mu98i'))
STATE = ROOT / 'web/config/map-themes'
THEMES = ROOT / 'map-themes'
WEB = Path(os.environ.get('MU_WEB_GAME_ROOT', str(ROOT / 'web-client/game')))
UPDATES = ROOT / 'launcher-updates'
CONTAINER = os.environ.get('MU_SERVER_CONTAINER', 'mu98i-mu-server-1')
EXTENSIONS = {'.bmd', '.ozj', '.ozt', '.ozb', '.bmp', '.att', '.map', '.obj', '.jpg', '.tga', '.png'}


def run(*args):
    return subprocess.check_output(args, stderr=subprocess.STDOUT, timeout=180).decode(errors='replace')


def read(file):
    return json.loads(file.read_text())


def atomic(file, data):
    temp = file.with_name(file.name + '.new')
    temp.write_bytes(data)
    os.chmod(temp, 0o644)
    os.replace(temp, file)


def save(file, data):
    atomic(file, json.dumps(data, ensure_ascii=False).encode())


def region_info(job):
    catalog = read(STATE / 'catalog.json')
    return next(region for region in catalog['regions'] if region['id'] == job.get('region', '0'))


def theme_root(region):
    return THEMES if region['id'] == '0' else THEMES / 'regions' / region['id']


def validate(folder, region):
    number = region['world']
    terrain = folder / f'server/Terrain{number}.att'
    if not terrain.is_file() or terrain.stat().st_size != 65539:
        raise ValueError(f'Terreno do servidor ausente ou incompatível. Esperado Terrain{number}.att de 65.539 bytes.')
    if terrain.read_bytes()[:3] != bytes((0, 255, 255)):
        raise ValueError('O terreno de servidor deve estar no formato ATT com cabeçalho 00 FF FF.')
    for name in (f'EncTerrain{number}.map', f'EncTerrain{number}.obj', 'TerrainHeight.ozb'):
        if not any(p.name.lower() == name.lower() for p in (folder / 'client/terrain').iterdir()):
            raise ValueError('Falta o arquivo de terreno ' + name)
    if not any(file.suffix.lower() == '.bmd' for file in (folder / 'client/objects').iterdir()):
        raise ValueError(f'O pacote precisa conter os modelos de Object{number}.')


def import_zip(job):
    region = region_info(job)
    root = theme_root(region)
    number = region['world']
    server_name = f'Terrain{number}.att'
    theme = job['theme']
    if theme == 'original' or not re.fullmatch('[a-z][a-z0-9-]{0,39}', theme):
        raise ValueError('Identificador inválido.')
    if (root / theme).exists():
        raise ValueError('Já existe um tema com esse identificador. Use outro identificador.')
    source = STATE / job['archive']
    stage = root / ('.upload-' + job['id'])
    try:
        shutil.copytree(root / 'original', stage)
        server_files = []
        seen = set()
        total = 0
        with zipfile.ZipFile(source) as archive:
            if len(archive.infolist()) > 10000:
                raise ValueError('O ZIP tem arquivos demais.')
            for entry in archive.infolist():
                if entry.is_dir():
                    continue
                parts = PurePosixPath(entry.filename.replace('\\', '/')).parts
                if any(p in ('..', '.') or ':' in p for p in parts) or entry.filename.startswith(('/', '\\')):
                    raise ValueError('Caminho inválido no ZIP.')
                if stat.S_ISLNK(entry.external_attr >> 16):
                    raise ValueError('Links não são aceitos no ZIP.')
                total += entry.file_size
                if total > 2 * 1024**3:
                    raise ValueError('O conteúdo descompactado deve ter até 2 GB.')
                lower = [p.lower() for p in parts]
                target = None
                if Path(parts[-1]).suffix.lower() not in EXTENSIONS:
                    continue
                if len(parts) >= 3 and lower[-3] == 'client' and lower[-2] in ('terrain', 'objects'):
                    target = Path('client') / lower[-2] / parts[-1]
                elif len(parts) >= 2 and lower[-2] in (f'world{number}', f'object{number}'):
                    target = Path('client') / ('terrain' if lower[-2] == f'world{number}' else 'objects') / parts[-1]
                elif lower[-1].endswith('.att') and any(p in ('server', 'muserver', 'muserver data') for p in lower[:-1]):
                    match = re.fullmatch(r'terrain(\d+)\.att', lower[-1])
                    if match and int(match[1]) != number:
                        raise ValueError('O terreno do servidor pertence a outra região.')
                    server_files.append(entry)
                    continue
                elif any(re.fullmatch(r'(world|object)\d+', p) for p in lower[:-1]):
                    raise ValueError('O ZIP contém arquivos de outra região. Confira a cidade selecionada.')
                if target:
                    if target.parent.name == 'terrain':
                        match = re.fullmatch(r'(?:enc)?terrain(\d+)\.(?:att|map|obj)', target.name, re.I)
                        if match and int(match[1]) != number:
                            raise ValueError('O terreno do ZIP pertence a outra região.')
                    key = target.as_posix().lower()
                    if key in seen:
                        raise ValueError('Arquivo duplicado no ZIP: ' + str(target))
                    seen.add(key)
                    destination = stage / target
                    # Mantém o nome usado pelo cliente Linux mesmo se o ZIP mudar maiúsculas.
                    matches = [p for p in destination.parent.iterdir() if p.name.lower() == destination.name.lower()]
                    if matches:
                        destination = matches[0]
                    with archive.open(entry) as src, destination.open('wb') as dst:
                        shutil.copyfileobj(src, dst)
                    for hd in destination.parent.iterdir():
                        if hd.stem.lower() == destination.stem.lower() + '-hd':
                            hd.unlink()
            if len(server_files) != 1:
                raise ValueError(f'Inclua exatamente um terreno de servidor em server/{server_name}.')
            (stage / 'server' / server_name).write_bytes(archive.read(server_files[0]))
        # O cliente atual aceita o ATT simples. Usa a mesma grade de colisão do GameServer.
        shutil.copy2(stage / 'server' / server_name, stage / 'client/terrain' / server_name)
        if not any(k.startswith('client/terrain/') for k in seen):
            raise ValueError(f'O ZIP não contém World{number} ou client/terrain.')
        validate(stage, region)
        os.rename(stage, root / theme)
        catalog = read(STATE / 'catalog.json')
        selected = next(item for item in catalog['regions'] if item['id'] == region['id'])
        selected['themes'].append({'id': theme, 'label': job['label']})
        if region['id'] == '0':
            catalog['themes'] = selected['themes']
        save(STATE / 'catalog.json', catalog)
    finally:
        if stage.exists():
            shutil.rmtree(stage)
        source.unlink(missing_ok=True)


def index_bytes(theme, current, map_path):
    lines = [line for line in current.decode().splitlines() if not line.lower().startswith(map_path.as_posix().lower() + '/')]
    for file in sorted((theme / 'client').rglob('*')):
        if file.is_file():
            relative = (map_path / file.relative_to(theme / 'client')).as_posix()
            digest = hashlib.sha1(file.read_bytes()).hexdigest()[:10]
            lines.append(f'{relative}\t{file.stat().st_size}\t\t{digest}')
    return ('\n'.join(sorted(lines, key=str.lower)) + '\n').encode()


def countdown(job, backup):
    deadline = int(time.time()) + 60
    flag = backup / 'MapMaintenance.flag'
    flag.write_text(str(deadline) + '\n')
    run('docker', 'exec', CONTAINER, 'sh', '-c', 'rm -f /opt/mu/Data/MapMaintenanceReady-55901.flag /opt/mu/Data/MapMaintenanceReady-55902.flag')
    run('docker', 'cp', str(flag), CONTAINER + ':/opt/mu/Data/MapMaintenance.flag')
    while time.time() < deadline:
        seconds = min(60, max(0, deadline - int(time.time())))
        job['message'] = f'Reinício avisado no jogo. Troca de mapa em {seconds} segundos…'
        save(STATE / 'job.json', job)
        time.sleep(1)
    for _ in range(15):
        try:
            values = [run('docker', 'exec', CONTAINER, 'cat', f'/opt/mu/Data/MapMaintenanceReady-{port}.flag').strip() for port in (55901, 55902)]
            if values == [str(deadline), str(deadline)]:
                # Dá tempo ao DataServer para concluir os salvamentos após o logout.
                time.sleep(5)
                return
        except subprocess.CalledProcessError:
            pass
        time.sleep(1)
    raise RuntimeError('O encerramento dos jogadores não foi confirmado pelas duas salas. A troca foi cancelada.')


def activate(job):
    region = region_info(job)
    map_path = Path(region['path'])
    server_name = f"Terrain{region['world']}.att"
    theme = theme_root(region) / job['theme']
    validate(theme, region)
    stamp = time.strftime('%Y%m%d-%H%M%S') + '-' + job['id'][:8]
    backup = ROOT / 'backups' / ('map-theme-' + stamp)
    backup.mkdir(parents=True)
    shutil.copytree(WEB / map_path, backup / 'client')
    save(backup / 'region.json', region)
    for src, name in ((WEB / 'files.txt', 'files.txt'), (UPDATES / 'manifest.json', 'manifest.json'), (STATE / 'catalog.json', 'catalog.json')):
        shutil.copy2(src, backup / name)
    run('docker', 'cp', CONTAINER + ':/opt/mu/Data/Terrain/' + server_name, str(backup / server_name))
    envelope = read(UPDATES / 'manifest.json')
    payload = json.loads(base64.b64decode(envelope['payload']))
    old_paths = {f['path'] for f in payload['files'] if f['path'].lower().startswith(map_path.as_posix().lower() + '/')}
    payload['files'] = [f for f in payload['files'] if f['path'] not in old_paths]
    new_paths = set()
    for file in sorted((theme / 'client').rglob('*')):
        if not file.is_file():
            continue
        rel = (map_path / file.relative_to(theme / 'client')).as_posix()
        data = file.read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        obj = UPDATES / 'objects' / digest
        if not obj.exists():
            atomic(obj, data)
        payload['files'].append({'path': rel, 'size': len(data), 'sha256': digest, 'url': 'objects/' + digest})
        new_paths.add(rel)
    new_lower = {p.lower() for p in new_paths}
    payload['delete'] = sorted(p for p in (set(payload.get('delete', [])) | old_paths) if p.lower() not in new_lower)
    payload['version'] = time.strftime('%Y.%m.%d.%H%M%S')
    raw = json.dumps(payload, separators=(',', ':')).encode()
    (backup / 'payload.json').write_bytes(raw)
    run('openssl', 'dgst', '-sha256', '-sign', str(ROOT / 'launcher-signing/private.pem'), '-out', str(backup / 'signature.bin'), str(backup / 'payload.json'))
    manifest = json.dumps({'payload': base64.b64encode(raw).decode(), 'signature': base64.b64encode((backup / 'signature.bin').read_bytes()).decode()}, separators=(',', ':')).encode()
    index = index_bytes(theme, (backup / 'files.txt').read_bytes(), map_path)
    staged = (WEB / map_path).with_name('.map-' + stamp)
    retired = (WEB / map_path).with_name('.previous-' + stamp)
    shutil.copytree(theme / 'client', staged)
    stopped = False
    swapped = False
    try:
        # O launcher precisa enxergar o mapa novo antes de qualquer jogador sair.
        atomic(UPDATES / 'manifest.json', manifest)
        url = os.environ.get('MU_MANIFEST_URL', 'https://example.com/launcher/manifest.json') + '?map=' + job['id']
        with urllib.request.urlopen(url, timeout=30) as response:
            if response.read() != manifest:
                raise RuntimeError('O site ainda não está servindo a atualização nova. A troca foi cancelada.')
        countdown(job, backup)
        job['message'] = 'Jogadores desconectados. Aplicando mapa e reiniciando…'
        save(STATE / 'job.json', job)
        run('docker', 'stop', '--time', '5', CONTAINER)
        stopped = True
        run('docker', 'cp', str(theme / 'server' / server_name), CONTAINER + ':/opt/mu/Data/Terrain/' + server_name)
        os.rename(WEB / map_path, retired)
        os.rename(staged, WEB / map_path)
        swapped = True
        atomic(WEB / 'files.txt', index)
        run('docker', 'start', CONTAINER)
        for _ in range(30):
            time.sleep(2)
            ports = run('docker', 'exec', CONTAINER, 'cat', '/proc/net/tcp')
            if all(re.search(r':' + port + r'\s+\S+\s+0A\s', ports) for port in ('DA5D', 'DA5E')):
                break
        else:
            raise RuntimeError('Os dois GameServers não abriram as portas após a troca.')
        catalog = read(STATE / 'catalog.json')
        selected = next(item for item in catalog['regions'] if item['id'] == region['id'])
        selected.update(active=job['theme'], backup=str(backup))
        if region['id'] == '0':
            catalog.update(active=job['theme'], backup=str(backup))
        save(STATE / 'catalog.json', catalog)
        shutil.rmtree(retired)
        return str(backup)
    except Exception:
        if stopped:
            run('docker', 'stop', '--time', '30', CONTAINER)
            run('docker', 'cp', str(backup / server_name), CONTAINER + ':/opt/mu/Data/Terrain/' + server_name)
        if swapped:
            shutil.rmtree(WEB / map_path)
            os.rename(retired, WEB / map_path)
        for target, name in ((WEB / 'files.txt', 'files.txt'), (UPDATES / 'manifest.json', 'manifest.json'), (STATE / 'catalog.json', 'catalog.json')):
            atomic(target, (backup / name).read_bytes())
        if stopped:
            run('docker', 'start', CONTAINER)
        raise
    finally:
        run('docker', 'exec', CONTAINER, 'sh', '-c', 'rm -f /opt/mu/Data/MapMaintenance.flag /opt/mu/Data/MapMaintenanceReady-55901.flag /opt/mu/Data/MapMaintenanceReady-55902.flag')
        if staged.exists():
            shutil.rmtree(staged)


def main():
    STATE.mkdir(parents=True, exist_ok=True)
    with (STATE / 'worker.lock').open('w') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        while True:
            job = None
            try:
                if (STATE / 'job.json').exists():
                    job = read(STATE / 'job.json')
                if job and job['state'] == 'queued':
                    job.update(state='running', message='Validando e preparando o mapa…')
                    save(STATE / 'job.json', job)
                    if job['action'] == 'upload':
                        import_zip(job)
                        message = 'Tema enviado e validado. Selecione-o para aplicar.'
                    else:
                        backup = activate(job)
                        message = 'Tema aplicado no launcher, web e servidor. Abra o jogo novamente. Backup em ' + backup
                    job.update(state='done', message=message)
                    save(STATE / 'job.json', job)
            except Exception as err:
                if job:
                    job.update(state='error', message='Falha ao aplicar o mapa: ' + str(err))
                    save(STATE / 'job.json', job)
                print(str(err), flush=True)
            time.sleep(2)


if __name__ == '__main__':
    main()
