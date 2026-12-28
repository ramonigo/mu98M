# Validação executada em 10/11/2026

- Cliente Windows x64: compilação Release aprovada; `client/bin/Client/main.exe` gerado.
- Servidor Linux amd64: compilação Docker aprovada; imagem `muzeus-server:0.97.43` criada.
- ID da imagem: `sha256:d8e35e4f13c0dd9a2b307634ac8104e791f8b1147b68deac9e0823087d1fa56a`.
- Painel web: 74/74 testes aprovados com `npm test`.
- Painel web: imagem Docker `muzeus-web:0.97.43` criada (`sha256:2bdd3430a4c869ac8d47b0068e5394c8207cd7989ecc56eae71b6f6cb296f139`).
- Dados de servidor: nenhum TXT/JSON/TOML inválido em UTF-8.
- Lojas: 15 arquivos, de 000 a 014; hashes registrados em `SHOP-HASHES-SHA256.txt`.
- `git diff --check`: sem erros de whitespace.
- Pacote completo do cliente conferido: contém `main.exe`, logo, emblemas e modelos/texturas do Fenrir.

Pendente por depender do ambiente real: migração do banco de produção, conexão externa, login e testes visuais/dentro do jogo. O servidor atual não foi alterado nesta preparação.
