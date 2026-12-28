# MU98i 0.98i — compilar e configurar

[Português](BUILD.pt-BR.md) | [English](BUILD.en.md)

0.98i é a identificação deste fork comunitário, não uma versão oficial Webzen. O marcador de build é 0.98.0; ClientVersion do protocolo permanece 0.97.40 e o seletor interno MU_VERSION_097 é preservado.

## 1. Preparação

Use Git, CMake 3.25+, Python 3.12+, Node.js 20+ e MySQL 8. O site é Express: não precisa de Apache nem MSSQL. O script cria senhas aleatórias em .env e não sobrescreve um arquivo existente.

~~~
git clone https://github.com/ramonigo/mu98i.git
cd mu98i
python scripts/make-env.py --host 127.0.0.1
~~~

## 2. Servidor Linux sem Docker

No Ubuntu 22.04/24.04, instale as dependências e compile. A saída Linux fica em build/server/bin. Para instalar, copie server/MuServer para sua pasta de execução e cada binário para a pasta homônima. Configure JoinServer.ini e DataServer.ini para o mesmo MySQL; importe somente o SQL de estrutura e procedimentos. Inicie ConnectServer, JoinServer, DataServer e GameServer, cada um com a própria pasta como diretório de trabalho. MU_DATA_PATH aponta para Data/ com barra final. Veja scripts/native/mu98i@.service para systemd. Uma segunda sala precisa de portas/configuração próprias; server/docker/entrypoint.sh mostra o empacotamento de duas salas. ARM64 exige build ARM64; os snapshots privados de imagens x64 não viram ARM64 automaticamente.

~~~
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build git pkg-config libmysqlclient-dev libmysqlcppconn-dev libssl-dev zlib1g-dev
cmake -S server -B build/server -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/server -j2
build/server/bin/mu-data validate server/MuServer/Data
~~~

## 3. Main Windows x64

Instale Visual Studio Build Tools com C++ Desktop, Windows SDK e CMake. O preset padrão usa VS 2022/v143 e VCPKG_ROOT para WebGPU. O alvo interno mu97k é mantido; o produto é 0.98i. Saída: client/bin/Client/main.exe. Edite domínio/IP e chave pública em client/src/app/config/ServerConfig.h; CustomerName, ServerSerial e ClientVersion devem coincidir com o GameServer. Não mude o protocolo para uma string 0.98i.

~~~
cd client
cmake --preset windows-sdl3-x64-release
cmake --build --preset windows-sdl3-x64-release --target mu97k --config Release
~~~

## 4. Alternativa VS 2026/v145

Use um diretório separado para outro compilador. O main e o servidor continuam x64. Este comando usa OpenGL para dispensar o vcpkg/WebGPU; o preset anterior habilita WebGPU.

~~~
cmake -S client -B build/windows-x64 -G "Visual Studio 18 2026" -A x64 -T v145 -DMU_RENDER_WEBGPU=OFF -DMU_GUARD=ON
cmake --build build/windows-x64 --config Release --target mu97k
~~~

## 5. Launcher C#

O launcher é separado do main. No Windows com compilador .NET Framework, copie o INI de exemplo, crie sua chave e compile. Configure site, loja e manifesto no INI. A chave privada fica em operator-keys, fora do Git; somente a pública entra no fonte. O launcher clássico é .NET x86, sem mudar a arquitetura x64 do jogo. Para publicar, configure MU_DEPLOY_HOST, MU_DEPLOY_USER, MU_DEPLOY_KEY, MU_REMOTE_ROOT e MU_SIGNING_KEY; consulte launcher/publish-updates.py --help. Mantenha a verificação de assinatura.

~~~
Copy-Item launcher/Launcher.ini.example launcher/Launcher.ini
python -m pip install cryptography paramiko
python scripts/configure-launcher-key.py --out operator-keys --source launcher/Launcher.cs
powershell -ExecutionPolicy Bypass -File launcher/build.ps1
~~~

## 6. Cliente web

Ative o Emscripten SDK e defina EMSDK. Execute os comandos em client/. A saída é client/bin/Web; prepare-web.py reúne o build e os arquivos game/files.txt em web-client/. JSPI atende navegadores compatíveis e Asyncify é a alternativa. Use HTTPS e COOP/COEP para SharedArrayBuffer. /play exige login no site antes das opções: após Jogar e escolher o servidor, o passe de uso único leva à seleção de personagem. /jugar é apenas redirecionamento.

~~~
cmake --preset web-release
cmake --build --preset web-release -j2
cmake --preset web-release-asyncify
cmake --build --preset web-release-asyncify -j2
cd ..
python scripts/prepare-web.py
~~~

## 7. Site e editor

Para execução nativa, ajuste DB_HOST/DB_PORT e EDITOR_API_URL para os serviços locais. O editor também é Node.js: entre em editor/ e execute npm ci. O painel é /admin, a loja é /shop e os itens usam coins com aprovação manual de pagamento. Configure seu próprio PIX; o repositório público não contém dados de pagamentos reais.

~~~
cd web
npm ci
node --env-file=../.env server.js
~~~

## 8. Stack Docker

Use Compose v2/BuildKit, pois o servidor usa o contexto adicional client. Não misture fontes customizados com imagens oficiais sem suas alterações. Os volumes persistem; reconstruir imagem não substitui arquivos já existentes no volume. Faça backup e mescle somente os arquivos necessários; não apague volumes para atualizar.

~~~
docker network inspect proxy_net >/dev/null 2>&1 || docker network create proxy_net
docker compose -f docker-compose.yml -f docker-compose.editor.yml build
docker compose -f docker-compose.yml -f docker-compose.editor.yml up -d
~~~

## 9. Testes e manutenção

Teste em cópia isolada antes de produção. Preserve Fenrir, Dark Raven, itens, loja, mapas, spots, reset e /play. Preserve Data/Keys, chaves do launcher e Data/Custom/RavenPets: nível/XP do Dark Raven é por serial do item nessa pasta, não só no SQL. O Dark Raven usa mão secundária, não combina com arma de duas mãos, escala dano com Energia/nível e recarga com Agilidade. A aparência evolui nos níveis 20/40. Receita: 1 Espírito, 2 Bless, 2 Soul, 1 Chaos, 1 Creation, 1.000.000 Zen; 60%. O Espírito ainda não tinha drop no snapshot: configure suas regras antes de liberar o craft.

~~~
python scripts/check-public-export.py
cmake -S tests -B build/raven-tests
cmake --build build/raven-tests
ctest --test-dir build/raven-tests --output-on-failure
cd web && npm test
~~~

