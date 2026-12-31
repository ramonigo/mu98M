# Validation / Validacao

Snapshot 0.98M: 177 website tests passed, 2 Raven motion/rules tests passed, C# launcher compiled. Python helper syntax, environment overwrite guard and map baseline preparation tested. The public tree passed generic and known-production-credential checks.

Validado: 177 testes do site, 2 testes de movimento/regras do corvo, compilacao do launcher C#, sintaxe dos helpers, protecao contra sobrescrever .env e preparacao dos mapas base. Exportacao publica verificada contra segredos conhecidos da producao.

The private snapshot was authenticated/decrypted and its full SHA256 verified. Full startup after restoration on another machine, ARM64 builds, fresh Windows main/web builds and a new in-game end-to-end run were not performed for this export. Production became unavailable after capture due to the operator-reported power outage. No production deployment was changed by publishing these repositories.

O backup privado foi descriptografado e teve SHA256 completo conferido. Inicializacao apos restauracao em outra maquina, builds ARM64, novos builds completos de main/web e novo teste ponta a ponta dentro do jogo nao foram executados nesta exportacao. O servidor ficou indisponivel apos a captura por queda de energia informada pelo operador. Publicar estes repositorios nao alterou a producao.


2026-12-31: current production source/content synchronized. Website 177/177; Dark Raven native tests 3/3. Source is updated; existing downloadable releases retain their own version/date.
