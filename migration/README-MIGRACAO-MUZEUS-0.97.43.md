# Migração MuZeus para 0.97.43

## Resultado preparado

Esta pasta é uma integração separada. O servidor atual, o banco em produção e o cliente em `bin\MuZeus` não foram substituídos.

- Base oficial: tag `0.97.43` do repositório `EmanuelCatania/Mu-Linux`.
- Compatibilidade do protocolo: `ClientVersion=0.97.40` no cliente e no GameServer, como definido pela versão oficial.
- Cliente MuZeus: compilado em Windows x64 com as personalizações de Fenrir, Plasma Storm, emblemas GM/ADM, logo, IP `orbisroleplay.ddns.net` e recursos visuais.
- Servidor MuZeus: compilado em Linux amd64 dentro da imagem `muzeus-server:0.97.43`.
- Painel: 74 testes automatizados aprovados.
- Dados: todos os TXT/JSON/TOML validados como UTF-8; 15 lojas preservadas, incluindo `014 - Loja GM MuZeus.txt`.

## O que foi preservado

- Fenrir vermelho, preto e azul e seus arquivos personalizados.
- Plasma Storm, efeitos, recarga e uso independente da classe do personagem.
- Emblemas distintos de GM e ADM.
- Loja GM 014, NPC, lojas editadas pelo painel e `ShopManager.txt`.
- Balanceamento de monstros, experiência, avisos e spawns personalizados.
- Nome MuZeus, logo, página inicial, downloads e ícones do editor.
- DNS `orbisroleplay.ddns.net` e portas existentes.

## Correções novas incorporadas

- Texto e nomes UTF-8, inclusive caracteres do teclado brasileiro e `_`.
- Correções de segurança das versões 0.97.40 a 0.97.43.
- Habilidades em área atingem todos os alvos válidos no raio, sem o limite antigo.
- Senhas bcrypt e coluna de senha ampliada.
- A Plasma Storm personalizada também segue a regra nova, sem limite artificial de alvos.

## Antes de instalar no servidor real

1. Agende uma parada de manutenção.
2. Faça dump completo do banco `MuOnline97`.
3. Arquive o volume/pasta `/opt/mu/Data`, o `.env`, `docker-compose*.yml`, `web/config` e `launcher-updates`.
4. Confirme que o dump pode ser lido antes de continuar.
5. Nunca use `docker compose down -v`, pois `-v` remove o volume do MySQL.

Exemplo de backup do banco no host Linux:

```bash
mkdir -p backup-antes-09743
docker compose exec -T mysql sh -c 'exec mysqldump -uroot -p"$MYSQL_ROOT_PASSWORD" --single-transaction --routines --triggers MuOnline97' > backup-antes-09743/MuOnline97.sql
tar -czf backup-antes-09743/mu-data.tgz server/MuServer/Data web/config launcher-updates .env docker-compose.yml docker-compose.images.yml
```

## Migração do banco

Com o servidor do jogo e o painel parados, mantendo apenas o MySQL ativo, execute nesta ordem:

```bash
docker compose stop mu-server mu-web
docker compose exec -T mysql sh -c 'exec mysql -uroot -p"$MYSQL_ROOT_PASSWORD" MuOnline97' < server/MuServer/MySQL/DB/Migrate-utf8mb4.sql
docker compose exec -T mysql sh -c 'exec mysql -uroot -p"$MYSQL_ROOT_PASSWORD" MuOnline97' < server/MuServer/MySQL/DB/Migrate-0.97.40.sql
docker compose exec -T mysql sh -c 'exec mysql -uroot -p"$MYSQL_ROOT_PASSWORD" MuOnline97' < server/MuServer/MySQL/DB/Migrate-password-hash.sql
docker compose exec -T mysql sh -c 'exec mysql -uroot -p"$MYSQL_ROOT_PASSWORD" MuOnline97' < server/MuServer/MySQL/DB/Procedures.sql
```

O primeiro script interrompe a migração se encontrar nomes que colidiriam depois da conversão. Não ignore esse erro.

## Implantação

Depois de copiar esta pasta para o host de produção:

```bash
docker compose build --pull mu-server mu-web
docker compose up -d mysql
docker compose up -d mu-server mu-web
docker compose ps
docker compose logs --tail=200 mu-server
docker compose logs --tail=100 mu-web
```

Também é possível carregar a imagem pronta amd64:

```bash
docker load -i artifacts/muzeus-server-0.97.43-linux-amd64.tar
```

## Teste obrigatório antes de liberar

1. Criar uma conta e entrar com uma conta antiga.
2. Criar personagem com acento e `_`.
3. Abrir as lojas editadas e a loja GM 014.
4. Testar uma habilidade de área com vários monstros.
5. Testar cada cor do Fenrir parado, andando, correndo e em combate.
6. Testar Plasma Storm com personagem comum, GM e ADM.
7. Conferir emblemas GM/ADM, logo e ícones no painel.
8. Baixar o cliente pelo site e validar o launcher em uma pasta limpa.

Compilar com sucesso não substitui esses testes dentro do jogo.

## Rollback

1. Pare `mu-server` e `mu-web`.
2. Volte para a pasta/imagem anterior.
3. Restaure o dump completo do banco anterior à migração.
4. Restaure o arquivo de dados e as configurações arquivadas.
5. Suba o MySQL, depois o servidor e por último o painel.

Não misture o banco já migrado com binários antigos durante o rollback.
