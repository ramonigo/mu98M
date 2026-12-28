# MuZeus Launcher

Versao 1.2.

Launcher simples para o cliente Mu Online 0.98i do MuZeus.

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
