# Map themes / Temas de mapas

The current worker orchestrates Docker services. For native services, adapt its stop/start/health-check operations. / O worker atual usa Docker; em instalação nativa, adapte as operações de parada/início/verificação.

1. Prepare the web client and publish the initial signed launcher manifest. / Prepare o cliente web e o manifesto assinado inicial.
2. Run python scripts/bootstrap-map-themes.py --root /opt/mu98m to create a baseline package for each supported region. It refuses to overwrite an existing catalog. / Cria a base por região sem sobrescrever catálogo existente.
3. Copy operations/map-themes-tools to /opt/mu98m/map-themes-tools and install/adapt its service. Public defaults: MU_ROOT=/opt/mu98m, MU_WEB_GAME_ROOT=/opt/mu98m/web-client/game, MU_SERVER_CONTAINER=mu98m-mu-server-1. / Copie os scripts e adapte os caminhos/contêiner ao seu projeto.
4. Configure the matching signing key under launcher-signing/private.pem, outside Git. / Configure sua chave privada correspondente fora do Git.
5. Upload additional themes and select the region/theme through /admin/mapas. The worker updates Windows manifests, web assets and server collision data with a countdown. / Envie e selecione temas pelo painel; o worker atualiza clientes e colisão com aviso.
6. Test movement, NPCs and gates on each uploaded map. / Teste movimentação, NPCs e portais em cada mapa.

Extra production map packs are in the encrypted private snapshot, not required to compile public source. The public baseline uses the exported current map assets. / Os pacotes extras da produção estão no snapshot privado; a base pública usa os assets atuais exportados.
