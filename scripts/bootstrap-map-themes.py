from pathlib import Path
import argparse,json,shutil
p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);a=p.parse_args()
repo=Path(__file__).resolve().parents[1];root=a.root.resolve()
catalog=json.loads((repo/'operations/map-themes-tools/catalog.example.json').read_text())
target=root/'web/config/map-themes/catalog.json'
if target.exists():raise SystemExit('Map catalog already exists; not overwritten.')
for region in catalog['regions']:
 terrain=repo/'client/bin/Client'/region['path']/'terrain';server=repo/'server/MuServer/Data/Terrain'/('Terrain'+str(region['world'])+'.att')
 if not terrain.exists() or not server.exists():raise SystemExit('Missing region assets: '+region['id'])
 theme=root/'map-themes'/region['id']/'base';(theme/'client').mkdir(parents=True,exist_ok=True);(theme/'server').mkdir(exist_ok=True)
 shutil.copytree(terrain,theme/'client/terrain',dirs_exist_ok=True);shutil.copy2(server,theme/'server'/server.name)
target.parent.mkdir(parents=True,exist_ok=True);target.write_text(json.dumps(catalog,indent=2))
print('Base theme packages/catalog created. Configure worker paths and signing manifest before switching maps.')
