# MU98i 0.98i — build and setup

[Português](BUILD.pt-BR.md) | [English](BUILD.en.md)

0.98i is this community fork’s product identity, not an official Webzen release. The numeric build marker is 0.98.0; wire ClientVersion remains 0.97.40 and the internal MU_VERSION_097 selector is retained.

## 1. Requirements

Use Git, CMake 3.25+, Python 3.12+, Node.js 20+ and MySQL 8. Express does not need Apache or MSSQL. The helper creates random passwords in .env and refuses to overwrite an existing file.

~~~
git clone https://github.com/ramonigo/mu98i.git
cd mu98i
python scripts/make-env.py --host 127.0.0.1
~~~

## 2. Native Linux server

On Ubuntu 22.04/24.04, install dependencies and build. Linux outputs are under build/server/bin. Copy server/MuServer to your runtime directory and each binary to its matching service folder. Configure JoinServer.ini and DataServer.ini for the same MySQL; import schema/procedure SQL into an empty database. Start ConnectServer, JoinServer, DataServer and GameServer from their own working directories. MU_DATA_PATH points to Data/ with a trailing slash. See scripts/native/mu98i@.service for systemd. A second room needs separate ports/configuration; server/docker/entrypoint.sh shows two-room packaging. ARM64 requires an ARM64 build; private x64 image snapshots are not ARM64 images.

~~~
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build git pkg-config libmysqlclient-dev libmysqlcppconn-dev libssl-dev zlib1g-dev
cmake -S server -B build/server -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/server -j2
build/server/bin/mu-data validate server/MuServer/Data
~~~

## 3. Windows x64 main

Install Visual Studio Build Tools with Desktop C++, Windows SDK and CMake. The default preset uses VS 2022/v143 and VCPKG_ROOT for WebGPU. The internal target remains mu97k; product identity is 0.98i. Output: client/bin/Client/main.exe. Configure your host and public identity in client/src/app/config/ServerConfig.h; CustomerName, ServerSerial and ClientVersion must match GameServer. Do not replace the wire version with the string 0.98i.

~~~
cd client
cmake --preset windows-sdl3-x64-release
cmake --build --preset windows-sdl3-x64-release --target mu97k --config Release
~~~

## 4. VS 2026/v145 alternative

Use a separate directory for another compiler. Main and server remain x64. This command uses OpenGL without vcpkg/WebGPU; the previous preset enables WebGPU.

~~~
cmake -S client -B build/windows-x64 -G "Visual Studio 18 2026" -A x64 -T v145 -DMU_RENDER_WEBGPU=OFF -DMU_GUARD=ON
cmake --build build/windows-x64 --config Release --target mu97k
~~~

## 5. C# launcher

The launcher is separate from main. On Windows with the .NET Framework compiler, copy the example INI, generate your key and build. Configure website/shop/manifest URLs in the INI. The private key stays in operator-keys outside Git; only its public part enters source. The classic launcher is .NET x86; the game remains x64. For publication configure MU_DEPLOY_HOST, MU_DEPLOY_USER, MU_DEPLOY_KEY, MU_REMOTE_ROOT and MU_SIGNING_KEY; see launcher/publish-updates.py --help. Keep signature verification enabled.

~~~
Copy-Item launcher/Launcher.ini.example launcher/Launcher.ini
python -m pip install cryptography paramiko
python scripts/configure-launcher-key.py --out operator-keys --source launcher/Launcher.cs
powershell -ExecutionPolicy Bypass -File launcher/build.ps1
~~~

## 6. Web client

Activate Emscripten and set EMSDK. Run these commands from client/. Outputs are under client/bin/Web; prepare-web.py packages the build and game/files.txt under web-client/. JSPI supports compatible browsers; Asyncify is the fallback. Use HTTPS and COOP/COEP for SharedArrayBuffer. /play requires website login before options; after Play and room selection, a single-use ticket leads to character selection. /jugar is only a redirect.

~~~
cmake --preset web-release
cmake --build --preset web-release -j2
cmake --preset web-release-asyncify
cmake --build --preset web-release-asyncify -j2
cd ..
python scripts/prepare-web.py
~~~

## 7. Website and editor

For a native setup, point DB_HOST/DB_PORT and EDITOR_API_URL to your local services. The editor is also Node.js: enter editor/ and run npm ci. Admin is /admin, public shop is /shop. Items cost coins with manual payment approval. Configure your own PIX; the public repository contains no real payment data.

~~~
cd web
npm ci
node --env-file=../.env server.js
~~~

## 8. Docker stack

Use Compose v2/BuildKit because the server uses a named client context. Do not mix customized sources with official images that lack your changes. Volumes persist; rebuilding an image does not replace existing volume files. Back up and merge necessary files; do not delete volumes to upgrade.

~~~
docker network inspect proxy_net >/dev/null 2>&1 || docker network create proxy_net
docker compose -f docker-compose.yml -f docker-compose.editor.yml build
docker compose -f docker-compose.yml -f docker-compose.editor.yml up -d
~~~

## 9. Tests and maintenance

Test on isolated copies before production. Preserve Fenrir, Dark Raven, items, shop, maps, spawns, reset and /play. Back up Data/Keys, launcher keys and Data/Custom/RavenPets: Raven level/XP belongs to each item serial there, not only in SQL. Dark Raven occupies the secondary hand, cannot be combined with two-handed weapons, scales damage with Energy/level and cadence with Agility. Armor appearance changes at levels 20/40. Recipe: 1 Spirit, 2 Bless, 2 Soul, 1 Chaos, 1 Creation, 1,000,000 Zen; 60%. Spirit monster drops were not configured in the snapshot: define your rules before enabling the recipe.

~~~
python scripts/check-public-export.py
cmake -S tests -B build/raven-tests
cmake --build build/raven-tests
ctest --test-dir build/raven-tests --output-on-failure
cd web && npm test
~~~

