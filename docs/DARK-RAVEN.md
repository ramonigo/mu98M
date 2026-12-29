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

XP do pet: nivel do monstro(limitado1..200)x200, dez vezes o valor original. Progresso anterior preservado, limite50. / Monster level(clamped1..200)x200,10x original XP, saved progress retained, cap50.

Criacao / Creation: NPC Lorencia122110,1 Spirit+2 Bless+2 Soul+1 Chaos+1 Creation+1,000,000 Zen;60%. Cuidador / Repair NPC:122114.

## Aparencia / Appearance

Perched anchor has outward/upward clearance for armor. A Fenrir-mounted character preview keeps the riding arms and displays the raven hovering in front and above the riding hand. Character selection gets the equipped item's armor tier from its real serial and saved XP, through existing appearance fields. No packet layout/version or stored item-level change. / Apoio afastado da armadura; preview montado preserva os bracos de montaria e mostra o corvo a frente e acima da mao. Evolucao20/40 vem do XP real do item, sem modificar item salvo nem protocolo.

Mounted selection preview: raised40 units, bounded18-unit orbit with an8-second period and3-unit vertical bob. In-world flight and normal arm perch unchanged. / Selecao montada:40 unidades mais alto, orbita curta de raio18 a cada8 segundos; braco e voo no jogo preservados.

## Light rays and automatic attack update

Light releases six server-assigned rays across up to six nearby valid monsters, repeating recipients if fewer exist. Each ray independently hits for35/37/39/41/43/45 percent of normal Raven damage, total240 percent on one surviving valid target before normal combat modifiers. Server rechecks equipment, walls, range, safe zones and spawn identity before each hit. Existing skill60 messages carry recipients without changing packet layout/version. Automatic attack now uses random draws and may repeat skills. Palm clearance reduced; mounted selection center moved30 units higher/farther while retaining the small orbit.

## Balanceamento / Balance 2026-12-29

Dano base / base damage: `(6 + floor(characterLevel/40) + floor((Strength+Energy)/3)) * (100 + 2*(petLevel-1))/100`, character level capped400, pet1..50. Then the equipped valid right-hand scepter adds its pet percentage, followed by half monster defense and ordinary combat modifiers. Strength and Energy contribute equally to pet damage and accuracy; Agility controls cadence and also contributes to accuracy. Existing six light-ray weights remain unchanged. Saved XP/items are preserved.

|Scepter|Pet +0|Magic +0|
|---|---:|---:|
|Battle Scepter|15%|5%|
|Master Scepter|20%|7%|
|Great Scepter|25%|10%|
|Lord Scepter|30%|12%|
|Great Lord Scepter|35%|15%|
|Archangel Scepter|40%|18%|

Pet bonus adds2 percentage points/item level; magic adds1. Broken/invalid weapons give no bonus; wear reduces it. Magic uses the best hand, not additive stacking. Native physical weapon damage is retained. Names follow the other English equipment names; interface remains Portuguese.

Hybrid MG correction: physical and magic builds with equal total Strength+Energy produce the same Raven damage and accuracy. No pet XP, weapon bonus, ray weight or protocol changes. / MG fisico e magico com a mesma soma Forca+Energia tem o mesmo dano e precisao do corvo.
