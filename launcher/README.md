# MuZeus Launcher

Versao 1.2.

Launcher simples para o cliente Mu Online 0.98M do MuZeus.

## Funcoes

- abre o site e a loja usando os enderecos de `Launcher.ini`;
- edita resolucao, modo janela, janela sem bordas, som, musica e usuario em `Config.ini`;
- executa `main.exe` usando a pasta do cliente como diretorio de trabalho;
- fecha o launcher depois que o jogo inicia;
- verifica e instala atualizacoes assinadas antes de liberar o botao JOGAR;
- baixa somente arquivos diferentes e preserva `Config.ini`, screenshots e arquivos pessoais;
- em caso de falha de rede, permite jogar com os arquivos locais existentes.

## Compilar

Execute `build.ps1`. A saida fica em `bin/MuZeus Launcher.exe`.

## Instalar no cliente

Copie estes dois arquivos para a mesma pasta de `main.exe` e `Config.ini`:

- `MuZeus Launcher.exe`
- `Launcher.ini`

O endereco do servidor nao e alterado pelo launcher. Ele permanece compilado no
`main.exe` em `src/Config/ServerConfig.h`.

## Launcher1.3 - verificacao rapida / fast verification

Cache protegido por usuario em LocalAppData/MuZeus/Launcher, vinculado ao arquivo real (volume, identificador, USN NTFS, tamanho e datas). A primeira verificacao ainda le todos os arquivos; depois somente arquivos alterados/novos precisam de SHA256. EXE/DLL/scripts sempre passam pelo hash completo. Em disco sem USN a verificacao completa permanece. A assinatura RSA do manifesto e o SHA256 de cada download continuam obrigatorios.

A conexao usa15s de timeout e acesso direto por padrao. Se precisar do proxy do Windows, use `[Update] UseSystemProxy=1` no Launcher.ini. Para reparacao completa, use `[Update] FullVerification=1` (volte a0 depois). Logs de tempos ficam em LocalAppData/MuZeus/Launcher/*/update-check.log. `--diagnose-updates` verifica sem instalar/excluir arquivos do jogo; `--check-updates-only` verifica e aplica sem abrir a janela.

PT/EN: Protected per-user cache uses unchanged NTFS file IDs/USNs, never just timestamps. Changed/replaced files (even with restored timestamps) require hashing. Critical executables always hash. Signed manifests/download hashes remain mandatory; unsupported storage falls back to full checks. First scan builds the cache. Direct connection defaults avoid automatic proxy discovery; opt-in with UseSystemProxy=1. FullVerification=1 forces a full repair check.
