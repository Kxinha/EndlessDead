# Personagens: o que está pronto e o que falta

A base aceita novos personagens humanos, tamanhos, velocidades e animações, inclusive mudando no meio do jogo. Use estes caminhos em vez de criar outro sistema.

| Para... | Faça | Programar? |
|---|---|---|
| Novo personagem | `.glb` em `assets/` e uma linha em `assets/characters.txt` (`modelos/LEIA.md`) | não |
| Trocar o modelo do personagem principal | `character default nome.glb` em `characters.txt`. Animações e controles continuam | não |
| Altura, velocidades ou cores de um personagem | linhas abaixo dele em `characters.txt` | não |
| Trait, skill ou ferimento | um `Effect` e `player.stats = resolve(base, {efeitos})` | sim, pouco |
| Impedir de correr ou de dar sprint | `fastest` no `Effect` (perna quebrada: `Walking`) | sim, pouco |
| Arma nova de duas mãos | receita em `docs/receitas.md` (item, ícone e modelo) | sim, pouco |
| Fuzil, facão | a pose existe em `src/hold.h`. Faltam o modelo e a ação | sim |
| Trocar o agachar por uma animação | clipes `crouch_idle` e `crouch_walk` em `assets/animacoes.glb` | não |
| Nova ação (golpe, cair, beber) | o clipe, uma linha em `Action` e em `actionTable` (`src/stance.h`) e quem a dispara | sim, pouco |
| Rastejar | clipes `crawl_idle` e `crawl_walk` e uma tecla em `Room::frame`. Velocidade e raio já existem | só a tecla |

### O golpe de duas mãos
Um só para as 14 armas (`swingKeys`, em `src/hold.h`). A referência é o golpe do Project Zomboid que não acerta ninguém, medido no arquivo de animação do jogo instalado (`Bob_AttackBat_Miss`). Só as medidas foram usadas, nada do arquivo foi copiado.

| | Zomboid | Aqui |
|---|---|---|
| Mãos à frente, em comprimentos de braço | 1,00 a 1,06 | 1,05 |
| Altura das mãos | pouco abaixo dos ombros | na linha dos ombros |
| Cotovelos quando a arma passa na frente | 139° a 156° | cerca de 143° e 113° |
| Tronco | recua e depois se joga para a frente, com o quadril | igual, um pouco menos |
| Duração com o taco | 1,25 s | 1,1 s |

A cabeça da arma passa na frente entre os ombros e o alto da cabeça, em pé, com qualquer uma das 14. O taco chega a cerca de 1,46 m do centro do corpo, a pá de bico a 1,64 m e o pé de cabra a 1,26 m. `checkWeapons` (`tests/body.cpp`) reprova um golpe mais curto ou mais baixo. Agachado, tudo desce junto com o corpo.

### Modificações que ainda serão necessárias
Faça cada uma só quando a parte do jogo que a usa for pedida. Nenhuma exige refazer o que existe.

- **Regras:** a vida e os ferimentos existem (`Health`), mas nada no jogo os causa e eles não mudam o personagem. Não há dano, lista de traits nem escolha de personagem no menu. O personagem sabe mancar, mas nada o faz mancar. Quem criar isso guarda a base e os efeitos ativos de cada personagem e chama `resolve` quando a lista mudar.
- **Outro jeito de andar em pé (zumbi):** andar e correr são calculados em `gait.h` e `pose.cpp`, iguais para todos. `Avatar::update` só procura clipes a partir de `Crouching`. A extensão é permitir clipes de andar em pé por personagem, presos a `phase`, como já ocorre no agachar.
- **Ações simultâneas:** cada personagem toca uma por vez (`Player::action`), e ela não pode ser interrompida. Um golpe recebido durante outra ação vai precisar de prioridade.
- **Armas:** a da mão principal aparece e segue a mão (`Avatar::held`). Faltam a arma guardada nas costas, o item da mão secundária e a arma no retrato do inventário.
- **Roupas e mochilas separadas:** cada personagem é um modelo inteiro, com uma malha e uma textura. Hoje só a cor das partes muda (`Avatar::paint`). Peças rígidas podem seguir a transformação de um osso, que `Avatar::update` calcula e ainda não guarda. Roupas precisam de outra malha com os mesmos ossos.
- **Vários personagens na tela:** `Cast` e `Avatar` já aceitam muitos, com o corpo compartilhado, e `bench_avatar` mede 40. Mas `Room` e `Simulation` têm um `Player` só, e não há colisão entre personagens nem ordem de desenho entre eles e os móveis.
- **Agachar e visão.** A máscara de iluminação do piso ainda é 2D. Entre personagens, a linha de visão considera a altura dos olhos, dos obstáculos e das aberturas.

### Limites atuais
Altura de 1,50 a 2,10 m (`statFields`), corpo humano de duas pernas e pernas entre 75% e 130% da proporção do modelo base. Criança pequena, animal ou quatro patas pedem outro movimento. Falta medir tudo em um PC antigo real.
