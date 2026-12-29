# MU98M 0.98M - pacotes prontos

Inclui Dark Raven com Forca + Energia, Fenrir, itens, mapas, loja e /play. Linux AMD64, Windows x64 e web JSPI/Asyncify. ARM64 nao incluido. Base: [EmanuelCatania/Mu-Linux](https://github.com/EmanuelCatania/Mu-Linux), licenca MIT.

## Downloads

- `mu98m-server-linux-amd64.tar.gz`: executaveis, Data e SQL de estrutura, sem contas nem banco real.
- `mu98m-client-windows-x64.zip`: cliente, launcher e modelos, compilado para `127.0.0.1`. Outro dominio exige recompilar `client/src/app/config/ServerConfig.h`; Config.ini nao muda host/identidade compilados.
- `mu98m-web.tar.gz`: site/painel, API do editor, cliente web compilado e modelos. Instale dependencias npm; nao precisa de compilador C++.
- `SHA256SUMS.txt`: hashes dos downloads.

Identidade padrao MuLinux, protocolo 0.97.40 e marca 0.98M. O launcher publico inicia o main, mas vem sem URL de atualizacao: configure seus endpoints e sua chave para distribuir atualizacoes assinadas. Nenhuma chave privada acompanha os pacotes. Audio nao e redistribuido; som/musica Windows vem desligado. Importe sua copia autorizada se desejar.

## Servidor nativo - Ubuntu 22.04 AMD64

Instale MySQL 8, Python 3, `libmysqlclient21`, `libstdc++6`, `libssl3`, `libzstd1` e `libarchive-tools` pelo apt. Confira os hashes com `sha256sum -c SHA256SUMS.txt`. Extraia o servidor:

```sh
tar -xzf mu98m-server-linux-amd64.tar.gz
cd mu98m-server
sudo mysql < sql/CreateDatabase.sql
sudo mysql < sql/Procedures.sql
```

Em uma base NOVA, crie seu usuario MySQL e conceda acesso ao banco MuOnline97. Use `mu_admin` e host `127.0.0.1` neste exemplo; escolha sua senha. Depois:

```sh
python3 configure-native.py --host 127.0.0.1 --db-user mu_admin
./mu-data validate Data
./run-server.sh
```

O helper pede a mesma senha e nao sobrescreve configuracao existente. Quatro servicos iniciam em suas pastas e gravam runtime.log. Ctrl+C encerra a sessao. Portas 44405/55901; JoinServer55990 e DataServer55980 sao internos. O script configura MU_DATA_PATH e o segredo do gateway em `.runtime.env`. O exemplo inicia uma sala.

Para iniciar com Linux, use `systemd/mu98m@.service`: ajuste `/opt/mu98m`, crie o usuario Linux mu98m, instale o modelo e habilite os quatro servicos. Para a web, configure tambem MU_WEB_GATEWAY_KEY da `.runtime.env` nos servicos. `run-server.sh` ja carrega essa variavel.

## Site e jogo web

Instale Node.js24 (ou compativel com `--env-file`) e npm. Extraia ao lado de mu98m-server:

```sh
tar -xzf mu98m-web.tar.gz
cd mu98m-web
(cd web && npm ci --omit=dev --omit=optional)
(cd editor && npm ci --omit=dev)
python3 configure-web.py --server-dir ../mu98m-server
./run-web.sh
```

Abra `http://localhost:8080`, `/admin` e `/play`. Leia ADMIN_PASS na `.env` gerada localmente; nao ha senha de admin fixa no download. Cadastre contas pelo site; nao ha jogadores pre-criados. Fora do localhost, use HTTPS, WebSocket e COOP/COEP; o app emite os cabecalhos. Consulte BUILD.pt-BR.md no Git para dominios/proxy. A web precisa do servidor e MySQL ligados e nao deve ser aberta como HTML local.

## Verificacao e atualizacao

Builds, arquivos e hashes verificados. Os pacotes publicos nao incluem DB real, chaves, historico de jogadores, comprovantes ou progresso dos pets do operador. Ao atualizar uma instalacao, preserve configuracoes, Keys, Custom/RavenPets e SQL. Nao importe a estrutura sobre uma base existente. Guias completos BUILD.pt-BR.md e DARK-RAVEN.md estao no Git.

MySQL: esta compilacao aceita senha de banco de ate31 bytes UTF-8. / This build accepts database passwords up to31 UTF-8 bytes; generated DB passwords use28 ASCII characters.
