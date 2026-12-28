# Instalação em produção — MuZeus 0.97.43

Instalação concluída em 2026-11-11 no host Mu-Server, diretório `/opt/mu-linux`.

## Resultado

- GameServer: imagem `muzeus-server:0.97.43`.
- Painel: imagem `muzeus-web:0.97.43`.
- MySQL existente preservado e saudável.
- Editor existente preservado, compartilhando os mesmos volumes do GameServer.
- Banco convertido para `utf8mb4_0900_as_ci`.
- `Character.Name` ampliado para 40 caracteres.
- `MEMB_INFO.memb__pwd` ampliado para 60 bytes.
- Migrações e `Procedures.sql` aplicados sem erro.
- Lojas, balanceamento e configurações dos volumes de produção preservados.
- Launcher publicado com manifesto assinado `2026.11.11.022648` e 3.592 arquivos.
- Cliente completo publicado com SHA-256 `80ED16250A2E45862ADD8E649EA094AA192474388E2E0563D9F1A06FDF0776E7`.

## Validações realizadas

- Containers `mysql`, `mu-server`, `mu-web` e `mu-editor` ativos.
- Processos `ConnectServer`, `JoinServer`, `DataServer` e `GameServer` ativos.
- Site, manifesto e cliente completo respondendo HTTP 200.
- Porta pública 44405 acessível.
- Assinatura do manifesto validada com a chave pública do launcher.
- Loja GM 014 presente no editor e no volume do servidor.
- Nenhum erro fatal encontrado nos logs após a implantação.

## Correção pós-instalação

O volume persistente ainda continha `ServerVersion=0.97.11` no arquivo
`GameServerInfo - StartUp.dat`, embora o cliente 0.97.43 utilize o protocolo
`0.97.40`. Isso causava a mensagem "As versões não correspondem" no login.
O valor foi corrigido para `ServerVersion=0.97.40`, o arquivo anterior foi
arquivado no backup da implantação e somente o `mu-server` foi reiniciado.
Cliente e servidor agora usam a mesma versão compactada `09740` e o mesmo
serial `TbYehR2hFUPBKgZj`.

## Backup e rollback

Backup anterior e posterior à migração:

`/opt/mu-linux/backups/pre-09743-20261111-021913`

O diretório contém dumps do banco, volumes, código/configuração anterior, launcher, IDs das imagens e hashes SHA-256.

## Teste ainda necessário

Abrir o launcher em um computador de jogador, concluir a atualização e testar login, seleção de personagem, lojas, magias em área, Fenrir e Plasma Storm dentro do jogo.
