# Personagens: o que está pronto e o que falta

A base aceita novos personagens humanos, tamanhos, velocidades e animações, inclusive mudando no meio do jogo. Use estes caminhos em vez de criar outro sistema.

| Para... | Faça | Programar? |
|---|---|---|
| Novo personagem | `.glb` em `assets/` e uma linha em `assets/characters.txt` (`modelos/LEIA.md`) | não |
| Pôr um personagem na página de criação | `person male Nome` ou `person female Nome` abaixo dele em `characters.txt`. A página, as setas e a gravação se ajustam sozinhas | não |
| Mudar ou criar uma das pessoas (rosto, corpo, cabelo, roupa) | a tabela `G` em `modelos/pessoas.py` (`modelos/LEIA.md`) | não |
| Voz de um personagem ou zumbi | `voice nome 1.05` abaixo dele em `characters.txt`. Vozes e velocidades em `docs/sons.md` | não |
| Trocar o modelo do personagem principal | `character default nome.glb` em `characters.txt`. Animações e controles continuam | não |
| Altura, velocidades ou cores de um personagem | linhas abaixo dele em `characters.txt` | não |
| Trait, skill ou ferimento | um `Effect` e `player.stats = resolve(base, {efeitos})` | sim, pouco |
| Impedir de correr ou de dar sprint | `fastest` no `Effect` (perna quebrada: `Walking`) | sim, pouco |
| Arma nova de uma ou de duas mãos | receita em `docs/receitas.md` (item, ícone e modelo) | sim, pouco |
| Fuzil | a pose existe em `src/hold.h`. Faltam o modelo e a ação | sim |
| Trocar o agachar por uma animação | clipes `crouch_idle` e `crouch_walk` em `assets/animacoes.glb` | não |
| Nova ação (golpe, cair, beber) | o clipe, uma linha em `Action` e em `actionTable` (`src/stance.h`) e quem a dispara | sim, pouco |
| Rastejar | clipes `crawl_idle` e `crawl_walk` e uma tecla em `Room::frame`. Velocidade e raio já existem | só a tecla |

### Os golpes de duas mãos
Dois para as 26 armas (`swingKeys`, em `src/hold.h`): da direita para a esquerda e da esquerda para a direita, escolhidos ao acaso, nunca três seguidos do mesmo lado (`Player::swing`). A referência é o golpe do Project Zomboid que não acerta ninguém, medido no arquivo de animação do jogo instalado (`Bob_AttackBat_Miss`). Só as medidas foram usadas, nada do arquivo foi copiado. O golpe vindo da esquerda não tem referência: é o outro espelhado, com a mão direita ainda por cima.

| Com o taco | Zomboid | Da direita | Da esquerda |
|---|---|---|---|
| Mãos à frente dos ombros, em comprimentos de braço | 1,06 | 1,0 | 0,9 |
| Cotovelos quando a arma passa na frente | 153° e 150° | 155° e 132° | 170° e 106° |
| Avanço dos ombros | 0,19 m | 0,26 m | 0,26 m |
| Ponta mais longe do centro do corpo | não medida | 1,57 m | 1,51 m |
| Duração | 1,25 s | 0,94 s, por escolha dos donos | 0,94 s |

Depois do golpe a arma volta pela frente do corpo e gira aos poucos, como na referência. Entre dois momentos da tabela a arma é girada por inteiro (`Path`, em `src/pose.cpp`): misturar em separado a direção do cabo e a do corte fazia o machado virar de repente nas mãos. A curva não tem degraus de velocidade nem de aceleração.

A cabeça da arma passa na frente entre os ombros e o alto da cabeça, em pé, com qualquer uma das 26 e dos dois lados (das mais compridas conta o trecho a 1,25 m das mãos, onde estaria o zumbi). `checkWeapons` (`tests/body.cpp`) reprova um golpe mais curto, mais baixo, com tranco, com giro brusco da arma ou que a passe pela cabeça. Agachado, tudo desce junto com o corpo.

### Os golpes de uma mão
Sete (`sideKeys`, em `src/hold.h`), com a mesma curva e o mesmo momento de passar na frente. A mão esquerda usa os mesmos em espelho. As referências são animações do Project Zomboid, só pelas medidas:

| Golpe | Referência | Caminho da mão |
|---|---|---|
| `ClubDown`: facão, martelo, porrete | `Bob_Attack1Hand01_Miss` | de trás do ombro, pela frente, até o quadril oposto. A arma vem atrasada e só passa a mão depois de cruzar a frente |
| `ClubBack`: o mesmo, da esquerda | `Bob_Attack1Hand03_Hit` | do quadril esquerdo, subindo, até o alto à direita |
| `KnifeThrust` | `Bob_AttackKnife01_Hit` | recolhe ao lado do peito com o tronco virado, estica à altura do ombro e volta logo |
| `KnifeSlash` | `Bob_AttackKnife_Miss` | corte curto da direita para a esquerda, à altura do pescoço |
| `KnifeBack` | nenhuma: o corte anterior ao contrário | da esquerda para a direita |
| `SpikeDown`: chave de fenda, picador de gelo | nenhuma | sobe pela frente do ombro até acima da cabeça, com o cotovelo na altura do ombro, e mergulha no pescoço e no peito. O cotovelo só abre (`open`, até 1,6) depois que a mão passou do ombro, ou ele salta de lado |
| `SpikeUp`: os mesmos | nenhuma | desce ao quadril, recua e crava de baixo para cima, na barriga |

Os perfurantes usam esses dois e a estocada (`KnifeThrust`), e nunca cortam: a ponta vai sempre na frente da mão. A arma segue na mesma pegada, sem virar na mão. `SpikeUp` passa abaixo dos ombros e `SpikeDown` desce até o peito de propósito: `checkWeapons` confere os dois à parte.

Uso de duas armas não tem referência nele. Nos nossos a lâmina passa mais longe da cabeça e das costas do que nos dele.

| Em guarda | Zomboid | Aqui |
|---|---|---|
| Mão à frente dos ombros, em comprimentos de braço | 0,16 | 0,20 (era 0,30, e 0,44 em repouso) |
| Arma acima da horizontal | 57° | 62° |
| Tronco virado de lado | 26° | 19° |

A mão livre faz a guarda (`guard`, com `spare`, `lowered` e `tucked`) e desce para as costelas enquanto a lâmina passa. Com duas armas, cada mão tem o seu relógio (`Player::stroke`): o tronco segue o golpe mais novo e larga o anterior aos poucos. `checkWeapons` mede também a distância da lâmina ao outro braço e entre as duas armas, e quanto o cotovelo anda e cada osso do braço gira por passo. Um cotovelo salta de lado quando a mão passa rente ao ombro ou quando a linha do ombro à mão coincide com a direção para onde ele aponta (`open`): ao criar um golpe, recolha a mão junto às costelas ou à frente do ombro, e só abra o cotovelo depois. O punho segue o lado do fio da arma (`carry`), porque com a arma em linha com o antebraço não há outra referência.

### Socos, chutes e quedas
Os cinco golpes de mãos vazias estão em `src/bare.h`, como momentos (`BareKey`) com o lugar do punho em comprimentos de braço e o do pé em comprimentos de perna: valem para qualquer altura. As pernas continuam apoiadas no chão pelo mesmo cálculo de sempre, e só o pé que chuta sai dele.

Quem apanha tem seis molas em `Player::Daze` (tronco para trás e para o lado, giro, pescoço nos dois eixos e joelho). O golpe só dá um impulso (`Zombie::hit`) e a mola faz o resto, então dois golpes seguidos se somam sozinhos.

A queda (`Ragdoll`) troca o corpo por 16 pontos presos por hastes, que caem, batem no piso e nas paredes e se puxam. Joelho e cotovelo só dobram para um lado, as pernas perdem a força aos poucos, uma antes da outra, o quadril só dobra até certo ponto e o tronco nunca para sentado, a não ser encostado numa parede. Sai da última pose e do último golpe, anda em passos fixos de 1/120 s (igual em qualquer taxa de quadros) e para de custar quando o corpo descansa. `checkFalls` (`tests/body.cpp`) testa 120 quedas em três corpos, ao lado de uma parede.

### Golpes de finalização e sangue

`Simulation` decide tudo o que importa: quem pode ser finalizado (`Dummy::broken`), o começo (`seize`), a morte na hora certa e quem o giro atinge (`finishing`). A pose é só para os olhos e sai de `src/grapple.cpp`. Quem bate segue chaves (`acts`), como num golpe comum. O zumbi é o `Ragdoll` da queda, que começa quando é agarrado, com algumas juntas puxadas por um caminho (`leadOf`). Por isso braços e pernas balançam, e o corpo sai com a velocidade que tinha quando é solto. No fim, `takeHold` leva as mãos até onde o zumbi está de verdade, então serve para qualquer altura.

No suplex, o jogador vira o zumbi, agacha e o ergue pela cintura. No arco para trás, a altura da cintura acompanha quem levanta. Perto do chão volta a valer o comprimento do tronco do zumbi. A cabeça bate atrás do jogador e as pernas continuam passando por cima.

Enquanto dois corpos se seguram, os dois são desenhados no mesmo passo da simulação, sem a interpolação entre passos, ou as mãos escorregariam.

O sangue (`src/gore.cpp`) também é só para os olhos. Cada gota sabe ao sair onde vai cair, com uma consulta ao mapa, e lá vira uma mancha no chão ou na parede. Tudo tem teto (2200 gotas, 3200 manchas, 300 nas paredes, 5 cabeças, 8 tripas) e a mancha mais velha dá lugar à nova. A sujeira no corpo é um número por vértice (`Avatar::stained`).

### Modificações que ainda serão necessárias
Faça cada uma só quando a parte do jogo que a usa for pedida. Nenhuma exige refazer o que existe.

- **Regras:** a vida e os ferimentos existem (`Health`), mas os ferimentos não mudam o jeito de andar: só tiram vida. Não há lista de traits na criação do personagem: só aparência e nome. O personagem sabe mancar, mas nada o faz mancar. Quem criar isso guarda a base e os efeitos ativos de cada personagem e chama `resolve` quando a lista mudar.
- **Outro jeito de andar em pé:** andar e correr são calculados em `gait.h` e `pose.cpp`, iguais para todos. O zumbi usa o mesmo andar, lento e mancando, e só a postura muda (`Player::Daze`, em `src/pose.cpp`). `Avatar::update` só procura clipes a partir de `Crouching`. A extensão é permitir clipes de andar em pé por personagem, presos a `phase`, como já ocorre no agachar.
- **Ações simultâneas:** cada personagem toca uma por vez (`Player::action`), e ela não pode ser interrompida. Um golpe recebido durante outra ação vai precisar de prioridade.
- **Armas:** as das duas mãos aparecem e seguem cada mão (`Avatar::held`). Faltam a arma guardada nas costas, os itens que não são arma na mão (lanterna, garrafa) e a arma no retrato do inventário.
- **Roupas e mochilas separadas:** cada personagem é um modelo inteiro, com uma malha e uma textura. Hoje só a cor das partes muda (`Avatar::paint`). Peças rígidas podem seguir a transformação de um osso, que `Avatar::update` calcula e ainda não guarda. Roupas precisam de outra malha com os mesmos ossos.
- **Vários personagens na tela:** `Cast` e `Avatar` já aceitam muitos, com o corpo compartilhado, e `bench_avatar` mede 40. Mas `Room` e `Simulation` têm um `Player` só, e só os bonecos de treino e os zumbis (`Simulation::dummies`) têm colisão com o jogador (`keepApart`). Entre dois zumbis quem cuida é `Simulation::spread`: eles se afastam e o de trás dá a volta.
- **Agachar e visão.** A máscara de iluminação do piso ainda é 2D. Entre personagens, a linha de visão considera a altura dos olhos, dos obstáculos e das aberturas.

### Limites atuais
Altura de 1,50 a 2,10 m (`statFields`), corpo humano de duas pernas e pernas entre 75% e 130% da proporção do modelo base. Criança pequena, animal ou quatro patas pedem outro movimento. Falta medir tudo em um PC antigo real.
