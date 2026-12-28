# Dark Raven - XP e drop / XP and drop

Item13:42: Espirito do Corvo / Raven Spirit. Somente monstros comuns em Tarkan(map8). / Normal Tarkan monsters only.

| Monstro / Monster | Nivel / Level | Taxa base / Base rate |
|---|---:|---:|
| Mutant |72|5%|
| Bloody Wolf |76|6%|
| Iron Wheel |80|7%|
| Tantalos |83|8%|
| Beam Knight |84|8.5%|
| Zaikan |90|9%|
| Death Beam Knight |93|10%|

Configuracao: server/MuServer/Data/Maps/08-Tarkan/Drops.toml. rate usa1.000.000:50000=5%,100000=10%. As regras usam o sistema normal de drops especiais: bonus e a selecao entre candidatos podem afetar a frequencia observada. / Uses the normal special-drop engine: bonuses and selection between eligible candidates can affect observed frequency.

XP do pet: nivel do monstro(limitado1..200)x100, cinco vezes o valor anterior. Progresso anterior preservado, limite50. / Monster level(clamped1..200)x100,5x previous XP, saved progress retained, cap50.

Criacao / Creation: NPC Lorencia122110,1 Spirit+2 Bless+2 Soul+1 Chaos+1 Creation+1,000,000 Zen;60%. Cuidador / Repair NPC:122114.
