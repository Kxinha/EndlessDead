# EndlessDead: guia para IAs

Este é o ponto de partida para qualquer IA (ou pessoa) que vá continuar o projeto. Leia este arquivo inteiro, depois o `README.md` (detalhes técnicos e fontes) e só então o módulo que vai mudar. CLAUDE.md e GEMINI.md apenas apontam para cá. Ao mudar algo que este guia descreve, atualize-o no mesmo commit.

Escreva para os donos do projeto em **português do Brasil**, de forma simples. Código, nomes e comentários ficam em **inglês**. O jogo, as cenas e os comandos de teste também ficam em inglês.

## 1. O que é o jogo

Sobrevivência com zumbis, cooperativa (PvE), no espírito de Project Zomboid. A movimentação busca a fluidez de Hatred e Zomboid. Dois amigos desenvolvem juntos, quase tudo por meio de IAs.

- **Visual:** câmera ortográfica na diagonal, do canto +X +Z, 30° acima do chão, como no Project Zomboid. Paredes, móveis e personagem (e, no futuro, zumbis e veículos) em 3D low-poly; piso e névoa da visão no chão.
- **Interface:** estilo AMOLED, fundo preto puro, bordas finas cinza e uma cor de destaque escolhida pelo jogador (laranja por padrão).
- **Alvo:** PC antigo. Intel HD 4000, 2 núcleos, 4 GB de RAM, 60 FPS. Desempenho é prioridade em toda decisão.
- **Tecnologia:** C++17 simples, Raylib 5.5 (em `vendor/`), OpenGL 2.1 / GLSL 120, CMake. Sem outras dependências.

### O que já existe
Menu, configurações em seis abas, painel de desempenho com CPU, GPU, VRAM e RAM (F3), seleção de mapas em Play (Empty Tiles com a coluna, armário e itens originais, House com quintal e porão, Random House com casas de um ou dois andares, às vezes com porão, geradas por semente e Showroom com o catálogo completo), inventário rápido em dois painéis no topo e janela completa, com peso, volume, recipientes e barra rápida, tela de saúde (barras de status e efeitos, ainda sem regras, esqueleto, órgãos, lista de ferimentos, itens de tratamento) com miniatura sempre visível e duas janelinhas na tela (barras e efeitos, escolhidas por olhinhos), habilidades (34, com níveis, XP e multiplicadores, ainda sem efeito), personagens animados com modelos em GLB (um padrão e uma mulher de exemplo), agachar, mancar, gestos, colisão, campo de visão com sombra e memória, recorte de objetos, bolha do personagem, grade em chunks, catálogo de móveis e indicadores de desempenho.

### O que ainda NÃO existe
Zumbis, combate, uso dos itens (comer, curar, atirar, fabricar), dano, sangramento, morte e tratamento dos ferimentos (a tela de saúde já os mostra, mas só o teste os cria), regras das barras de status (a tela existe, nada as muda), efeito do peso no movimento, itens visíveis no corpo, rede, sons, salvamento de partida, mundo aberto procedural, animação de rastejar, escolha de personagem no menu, efeito dos níveis de habilidade, leitura de livros, escolha de talentos, troca das outras teclas (só as dos inventários, da saúde e das habilidades mudam) e níveis de qualidade gráfica.

### Visão futura (não é autorização para fazer agora)
Coop para até 32 jogadores com servidor autoritativo, mundo infinito em chunks, LOD, veículos, roupas e armas no personagem, modos de jogo e persistência. Faça só o que for pedido. Não amplie uma tarefa por causa desta lista.

## 2. Compilar, testar e jogar

```sh
bash scripts/testar.sh     # compila em build/ e roda os testes. Use após cada mudança.
scripts/pronto.sh quick   # o mesmo no container, com o teste de imagem. Não muda bin/.
scripts/pronto.sh          # antes de publicar: 3 sistemas, todos os testes e bin/ atualizada.
./build/EndlessDead        # joga a versão recém-compilada
./Jogar.sh                 # joga os executáveis prontos de bin/
```

Os scripts `pronto.sh`, `foto.sh` e `fotos.sh` só precisam de Podman ou Docker: o resto vem no container (`scripts/Containerfile`), criado na primeira vez.

Dependências para compilar direto no Linux:

```sh
# Debian/Ubuntu
sudo apt install cmake g++ libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev libgl1-mesa-dev
# Fedora
sudo dnf install cmake gcc-c++ libX11-devel libXrandr-devel libXi-devel libXcursor-devel libXinerama-devel mesa-libGL-devel
```

Windows: instale CMake e o Visual Studio com C++ e rode `cmake -S . -B build-win` e `cmake --build build-win --config Release`. A plataforma de desenvolvimento é Linux. No Windows, só a compilação cruzada com MinGW de 64 bits foi conferida. O resultado abriu e funcionou no Wine, mas ainda não foi testado em um Windows real.

Executáveis em `bin/`: `EndlessDead64` e `EndlessDead32` (Linux, feitos num container Debian 12, exigem glibc 2.36 ou mais nova) e `EndlessDead64.exe` (Windows). **Eles não se recompilam sozinhos.** Depois de uma mudança pronta, rode `scripts/pronto.sh`, que os recompila e copia junto com `assets/`: é de lá que o botão Atualizar dos jogadores baixa. Binário compilado em distribuição muito nova pode não abrir em outra mais velha.

O jogo procura `assets/` e `settings.ini` ao lado do executável. O `settings.ini` é pessoal e não vai para o Git.

### Testes
| Teste | Cobre |
|---|---|
| `check_motion` (`tests/motion.cpp`) | velocidades, giros, frenagem, apoio dos pés, colisão, continuidade |
| `check_body` | malha fechada, guarda de boxe, cabeça no mouse, leitura dos GLB, `characters.txt` e ossos ligados em qualquer movimento, em todo modelo listado e em corpos de outras proporções |
| `check_world`, `check_build`, `check_angles` | grade, posicionamento, objetos girados |
| `check_simulation` | cenas, portas, janelas, escadas nos três andares, acesso aos recipientes da casa e das casas geradas, regras das plantas (janelas por cômodo, vãos, largura dos corredores), erros de cena, trajetos, 50 passeios ao acaso sem atravessar nada, atributos mudando no meio deles, posturas, ações e mancar |
| `check_items` | peso, volume, comprimento, pilhas, atalhos, tempos e 60 sequências de ordens ao acaso sem sumir nem duplicar item |
| `check_health` | nomes únicos, lado certo de cada osso, ferimentos, vida e níveis dos efeitos |
| `check_skills` | tabela, XP por nível, multiplicadores e o que dá XP ao se mover |
| `check_updater` | hash Git dos arquivos usado pela atualização |
| `check_hwstats` | leituras de CPU, GPU e RAM dentro dos limites |
| `check_vision` (opcional, precisa de tela) | pixels da visão, memória, recorte, bolha e recarga de shaders |
| `bench_grid` (opcional) | desempenho da grade |
| `bench_avatar` (opcional, precisa de tela) | custo de 40 personagens de cada modelo |

### Ver o jogo sem atrapalhar quem usa o PC
Menu, animação e visão precisam ser **olhados**, não só testados. O jogo abre direto na situação pedida, tira a foto e fecha, sem janela na tela do usuário:

```sh
scripts/foto.sh build-64/a.png --pos 1.4,-1.3 --aim 220 --zoom 150          # uma situação
scripts/foto.sh build-64/b.png --route "start 2 0 270; 1s a 270" --photos 9 # 9 momentos na mesma imagem
scripts/foto.sh build-64/c.png --screen video                                   # uma aba das configurações
scripts/fotos.sh                                                              # todas as de tests/fotos.txt
./build-64/EndlessDead --help                                                # todas as opções
```

As fotos saem idênticas a cada execução. `fotos.sh` diz quais mudaram: rode antes e depois da sua mudança e olhe só essas (a versão anterior fica em `build-64/fotos-antes`). Se nada visual deveria mudar, nenhuma pode mudar. Ao criar algo visual, inclua uma linha em `tests/fotos.txt`.

Trajeto é uma lista de trechos `TIME KEYS AIM[@METERS] [run] [guard] [crouch] [wave]`, separados por `;` ou linha: `1.5s sd 200 run`. `200@1.5` olha para um ponto a 1,5 m, e sem `@` o ponto é distante. `-` é nenhuma tecla, e tempo sem `s` conta passos de 1/120 s. Para reproduzir um defeito, a pessoa joga com `--record rota.txt`, e a IA repete com `--route rota.txt`.

Nos inventários (`--screen panels`, `inventory`, `health` ou `skills`), `--mouse` move e clica um mouse de mentira, em pixels da foto, e o fim da execução lista onde cada item ficou:
```sh
scripts/foto.sh build-64/i.png --screen inventory --pos -3.4,-1.4 --aim 180 --option hud_size=2 --mouse "0.1s 850,366; 0.1s 850,366 left; 0.3s 310,324 left; 0.1s 310,324; 2s 500,540"
```

Para ver ferimentos: `--wound "Left femur=0.8"`, repetível, com os nomes de `src/health.cpp`. Para ver efeitos: `--effect Hunger=30`, repetível, com os nomes de `src/condition.h`. Para a temperatura de uma região: `--temperature "Right hand=30"`, com os nomes de `src/regions.h`. Para o nível de uma habilidade: `--skill "Carpentry=3.5"`, com os nomes de `src/skills.h`. A cena `tests/cenas/protegido.txt` tem o corpo quase todo coberto.

### Simular sem janela
```sh
./build-64/EndlessDead --simulate --scene debug --seed 7 --time 600
```
Escreve posição, velocidade e apoio dos pés a cada meio segundo e para com erro se o personagem sair da sala, entrar num objeto ou passar da velocidade máxima. A mesma semente repete tudo.

### Ajustar com o jogo aberto
`./build-64/EndlessDead --dev . --screen game` relê `src/look.def`, `src/shaders/`, a cena, `characters.txt` e os modelos sempre que são salvos. Se houver erro, avisa no terminal e mantém o anterior. Compile no fim: a versão dos jogadores leva números e shaders embutidos.

## 3. Mapa do código

| Quero mexer em... | Arquivo |
|---|---|
| Laço principal, troca de telas, brilho | `src/main.cpp` |
| Tela inicial, abas, botões, sliders | `src/menu.cpp` |
| Opções, valores padrão, `settings.ini`, janela | `src/options.h`, `src/options.cpp` |
| Painel de desempenho (F3) na tela | `src/diagnostics.cpp`, `src/memory.cpp` |
| Atualização pelo GitHub (menu) | `src/updater.cpp` |
| Leitura de CPU, GPU, VRAM e RAM | `src/hwstats.cpp` (NVML, /proc, sysfs, Windows) |
| Teclado, câmera diagonal, zoom, chão, mira, ordem do quadro | `src/room.cpp` |
| Altura e velocidades de cada personagem, efeitos de traits e ferimentos | `src/stats.h` |
| Velocidade, aceleração, giro do personagem | `src/motion.h` (`Player::step`) |
| Passos, apoio dos pés, ritmo das pernas | `src/gait.h` (`animate`, `pivot`, `swingKey`) |
| Posturas e ações: nomes, velocidade, raio, duração | `src/stance.h` |
| Pose dos ossos, agachar, mancar, mistura de animações | `src/pose.cpp` |
| Malha e cores de cada personagem na tela | `src/avatar.cpp` |
| Corpo padrão, medidas do esqueleto (`Rig`) | `src/body.cpp`, `src/body.h` |
| Leitura dos modelos e animações GLB | `src/model.cpp`, regras em `modelos/LEIA.md` |
| Lista de personagens | `assets/characters.txt`, lido por `src/cast.cpp` |
| Cone de visão, sombras, memória | `src/vision.cpp` |
| Shaders | `src/shaders/*.glsl` |
| Números da bolha e da visão | `src/look.def` |
| Mapas, pisos, móveis e ponto inicial | `assets/debug.txt`, `assets/house.txt` e `assets/showroom.txt`, lidos por `src/scene.cpp` |
| Forma 3D de paredes, portas, janelas, escada e móveis | `src/props.cpp` |
| Pisos por andar, lado de fora das paredes, luzes e aviso de interação | `src/furniture.cpp` e `src/decor.cpp` |
| Portas e escada | `Simulation::interaction`, `interact` e `climb` em `src/simulation.h` |
| Plantas das casas geradas (desenhos em texto) | `src/plans.h` |
| Paredes, portas, janelas, móveis e itens das casas geradas | `src/housegen.cpp` |
| Texturas e acabamento | `scripts/texturas.py`, `src/decor.cpp`, `src/paints.h` e `src/furniture.cpp` |
| Mundo e personagem sem janela, regras conferidas | `src/simulation.h` |
| Opções de teste e trajetos | `src/launch.cpp`, `src/route.cpp` |
| Recarga com o jogo aberto | `src/live.cpp` |
| Itens: lista, peso, volume, regras do que cabe onde | `src/items.h`, `src/items.cpp` |
| Fila de movimentos, tempos, alcance, barra rápida | `src/carrier.h`, `src/carrier.cpp` |
| Painéis do topo (inventário rápido): conteúdo, seleção, ordens | `src/panels.h`, `src/panels.cpp` |
| Painéis do topo: desenho e cliques | `src/panels_draw.cpp` |
| Janela completa do inventário (Tab) | `src/inventory.h`, `src/inventory.cpp` |
| Abas de recipientes em cima das duas listas da janela | `src/filters.cpp` |
| O que está selecionado na janela: pilhas inteiras ou unidades | `src/selection.h` |
| Vida e ferimentos: partes, ossos, órgãos e seus nomes | `src/health.h`, `src/health.cpp` |
| Desenho do corpo, esqueleto e órgãos: pontos e cores | `src/shapes.cpp` |
| Como esse desenho aparece, pisca e responde ao mouse | `src/anatomy.h`, `src/anatomy.cpp` |
| Aba Saúde (H): corpo, vida, lista de ferimentos, largura das colunas | `src/healthpage.h`, `src/healthpage.cpp` |
| Aba Saúde: barras de status e quadrados dos efeitos (cores) | `src/conditionpage.cpp` |
| Status do personagem: lista, nomes, a partir de quando há efeito | `src/condition.h` |
| Aba Saúde: itens de tratamento com você e ao redor | `src/healing.cpp` |
| O que o personagem precisa tratar agora, e quanto | `src/treatment.h` |
| Aba Saúde: abas do corpo e mapas por região (temperatura, isolamento, proteção) | `src/bodymaps.cpp` |
| Regiões do corpo e seus nomes, e do que a roupa protege | `src/regions.h` |
| Soma da proteção das roupas em cada região | `src/protection.h` |
| Habilidades: lista, XP por nível, multiplicadores | `src/skills.h` |
| O que dá XP ao se mover | `Simulation::practise`, em `src/simulation.h` |
| Aba Habilidades (K) | `src/skillpage.h`, `src/skillpage.cpp` |
| Miniatura do corpo na tela | `src/minihealth.h`, `src/minihealth.cpp` |
| Janelinhas de barras e de efeitos na tela | `src/statushud.h`, `src/statushud.cpp` |
| Retrato do personagem na janela (Tab) | `src/portrait.h`, `src/portrait.cpp` |
| Lugares do corpo e suas camadas | `Slot` e `wearGroups` em `src/items.h` e `src/items.cpp` |
| Menu do item, textos e medidas comuns aos dois | `src/itemui.h`, `src/itemui.cpp` |
| Desenho de cada item | `src/icons.cpp` |
| Cores, textos e botões comuns às telas | `src/canvas.h` |
| Mouse real ou roteirizado | `src/pointer.h`, `src/pointer.cpp` |
| Se um objeto está à vista | `src/cutaway.h` |
| Abertura em volta do personagem | `src/bubble.h` |
| Chunks, colisão, tiros (`trace`), consultas | `src/world.h` |
| Grade de 10 cm, tiles, chunks e medidas da casa | `src/grid.h` |
| Móveis, paredes, portas e janelas: catálogo e posicionamento | `src/build.h` |

### Como um quadro funciona
1. `main.cpp` chama `Menu::draw` ou `Room::frame`.
2. `Room::frame` lê a entrada e avança a simulação em passos fixos de 1/120 s (`dt`), guardando `previous` e `player`.
3. A pose desenhada é interpolada entre os dois (`sample`). Campo novo de `Player` que apareça no desenho precisa entrar em `sample`, senão treme.
4. O piso escreve profundidade exceto no vão da escada. Itens e máscara de visão ficam no plano do piso. Paredes, móveis e corpo usam profundidade, seguidos pelo vidro e pelos contornos. Com `Rich lighting` o pós-processamento ocorre antes da HUD.

### Convenções que causam erros se ignoradas
- Mundo em **metros**, no plano XZ. A câmera fica no canto +X +Z: +X vai para a direita e para baixo na tela, +Z para a esquerda e para baixo. Ângulo 0 aponta para +Z. WASD é girado para a tela (`Room::frame`); trajetos e a simulação usam os eixos do mundo.
- `src/build.h` e as cenas usam **centímetros inteiros, múltiplos de 10** (`grid::cm`). Móveis a partir do canto mínimo, `placeAngled` pelo centro, paredes pela linha do eixo.
- `Gait` (incluindo `feet`) usa **unidades do corpo**: metros divididos por `scale` do próprio personagem (`bodyScale` é só o padrão, de 1,75 m). Converta ao misturar com o mundo.
- Nos pares, o índice 0 (`feet[0]`, `Thigh`, `LeftHand`) é o lado **direito** do personagem, em x negativo. O 1 é o esquerdo.
- `Body` é compartilhado e não muda. O que é de cada personagem fica em `Avatar`.
- Os objetos são caixas com a altura real em metros (`rise`). A altura nas escadas segue o lance. `visual` em `src/props.cpp` identifica a paleta, o tipo de parede das aberturas ou o lance do corrimão.
- ID de objeto zero significa "nenhum". IDs removidos são reutilizados.

## 4. Receitas

**Novo móvel:** inclua o nome em `Kind` (antes de `KindCount`) e uma linha em `catalog`, na mesma ordem, em `src/build.h`, com medidas reais em centímetros (largura e profundidade múltiplas de 10). Colisão, visão, tiro e recorte vêm das flags `Solid`, `Opaque`, `StopsShot` e `Cutaway`. Para móveis com paleta, insira o tipo antes de `Rail`, defina os materiais em `model` e as cores em `palettes` em `src/props.cpp`. Na cena: `furniture table 160 90 [GIRO]`.

**Paredes, portas e janelas (sistema universal):** `wall X0 Z0 X1 Z1 [ESP]` (interna, 15 cm) e `facade ...` (externa, 20 cm, tijolo do lado de fora) ficam centradas na linha e se estendem meia espessura nas pontas, então cantos e cruzamentos fecham sozinhos. `door X Z` corta 100 cm da parede que passa pelo ponto: dois batentes de 10 cm e a folha de 80 × 210 cm. `window X Z [LARGURA]` corta a largura pedida (padrão 120), com peitoril a 90 cm e verga a 210 cm. No código: `addWall`, `addDoor`, `addWindow` (`src/build.h`). `place` recusa porta, janela e batente. Medidas da casa (pé-direito 2,70 m, espessuras) estão em `src/grid.h`.

**Novo item:** uma linha em `itemTypes` (`src/items.cpp`): nome, categoria, kg, litros e comprimento de uma unidade. Com `wear`, vai num lugar do corpo. Com capacidade e abertura, vira recipiente. Teste com `item nome X Z` na cena. O desenho dele é uma linha em `src/icons.cpp`. Sem ela, aparece um quadrado na cor da categoria.

**Nova camada de roupa (um lugar do corpo a mais):** cada `Slot` guarda um item só. Vestir várias coisas na mesma parte (capacete e visão noturna, calça e calça por baixo, cinto e sobrecinto) é ter vários `Slot` no mesmo `wearGroups`. Já existem 45, quase todos ainda sem item: confira antes de criar. Para outro: o nome no fim de `Slot` (os números não mudam), uma linha em `slotNames`, a entrada no grupo (o principal vem primeiro, até 5) e o desenho cinza em `slotDrawings` (`src/icons.cpp`). A janela mostra o principal e abre as camadas com o mouse, sem mais código. Lugar que só existe preso a outro (porta-carregadores no colete, lanterna no cinto) entra em `slotNeeds`: sem o outro ele é recusado, e o outro não sai enquanto houver algo preso. Item que se veste de dois jeitos (shemagh no pescoço ou no rosto) usa `alsoOn(..., Face)`. Item sem desenho próprio usa o desenho cinza do lugar onde se veste.

**Roupa que protege:** a linha do item dentro de `covering({...}, regiões, frio, vento, água, balas, cortes)`, em `src/items.cpp`, em porcentagem barrada. A tela de permeabilidade mostra o contrário do valor de água (100 menos ele). Os mapas da aba Saúde se atualizam sozinhos. Quem criar dano ou clima consulta `Protection(items, quem).of[guard::Cuts][region::Elbow + 1]`. Hoje nada usa esses valores além da tela.

**Temperatura do corpo:** `simulation.condition.celsius[região]`, de 28 a 42 °C. Nada a muda ainda, e ela não está ligada à barra Temperatura. Quem criar o clima liga as duas e tira o clique de teste de `HealthPage::drawMap`.

**Móvel que guarda itens:** título, litros e abertura no fim da linha dele em `catalog`. Na cena, `inside nome` logo abaixo do móvel. Antes de `world.remove`, esvazie-o: o ID pode ser reutilizado.

**Mover item pelo código:** nunca mude `Item::place` direto. Envie uma `Order` a `carrier.order`, que respeita tempo, alcance e espaço. Os painéis e a janela fazem só isso, e a rede fará o mesmo. `Place::Body` e `Place::Nearby` significam "onde couber". `ItemId` guardado pode deixar de existir (pilhas se juntam): confira com `items.get`.

**Mudar a sala:** edite `assets/debug.txt`, que explica o próprio formato. Não precisa recompilar. Para testar outra ideia, copie o arquivo e abra com `--scene arquivo.txt`.

**Catálogo de móveis.** A ala junto à porta do Showroom reúne `wardrobe4`, `wardrobe6`, `shelves`, `sofa2`, `sofa4`, `oval_coffee`, `square_side`, `fridge2`, `stove6` e `dishwasher`. Os conjuntos `sink_upper`, `counter_upper` e `basin_upper` incluem a base e o aéreo em uma peça alta. Coloque-os junto a paredes sem janelas. A geração de casas usa todas essas peças. A cor das cortinas vem de `curtainColor(world.style)` para todas as janelas. Em `src/decor.cpp`, `parquet` usa a foto de `walnut` em outra escala e tom, e `slate` clareia só os tons claros no carregamento.

**Carpete.** `fitted_carpet` usa o ruído do piso numérico 132 com uma das 15 cores de `carpetColor` por casa. O Showroom usa sempre a primeira. Mantenha o piso fotográfico `carpet` separado. A sala e o corredor compartilham o sorteio do piso, e cada quarto tem seu próprio sorteio.

**Eletrodomésticos e lixeiras.** Mantenha o grupo de `applianceFinish` em `src/build.h` compartilhado entre a escolha de estilo em `scene.cpp` e a renderização em `props.cpp`. Os cinco tons vêm de `applianceColors` em `paints.h`. Os dois formatos de lixeira têm a mesma área e capacidade. O acabamento `Enamel` suaviza o metal desse grupo no shader sem mudar o metal dos demais móveis. A lavadora `washer` guarda 55 litros e usa a tabela de itens da lavanderia.

**Banheiro e saque.** O Showroom inclui `double_basin` e `bath_counter` com armazenamento, `pedestal_sink` sem armário e a lavadora `washer`. As lixeiras `bin` e `square_bin` e os fornos `stove` e `stove6` usam as capacidades de `catalog` e as tabelas de `fill` em `housegen.cpp`. Confira as transferências em `tests/items.cpp`.

**Showroom** (`--scene showroom`). Mantenha `assets/showroom.txt` em dia ao incluir móveis, pisos ou madeiras. `showroom X Z` coloca a escala de cinza de 8 × 8 m, mostra o cenário inteiro e habilita a legenda. Só nessa cena, `wood N` após um móvel escolhe a amostra de madeira de 1 a 8 no byte alto de `visual`. As casas usam uma paleta por cena. Confira `showroom()` em `tests/simulation.cpp` e as fotos `showroom-*`.

**House** (`--scene house`). O térreo começa com `room`. As linhas `basement X Z X Z` e `upper X Z X Z` iniciam o porão e o andar de cima, outras regiões retangulares da mesma grade, cada uma pelo menos 2 m à direita da anterior. `World::levels` guarda as três na ordem `Street`, `Cellar`, `Upstairs`. Cada lance é um par de móveis: `downstairs` no andar de cima dele e `upstairs` no de baixo. Cada andar aceita no máximo um de cada, então o térreo pode ter os dois. `World::down` e `World::up` guardam os lances por andar. Deixe livre a saída a 67 cm do centro da borda de entrada do lance, na direção local +Z da escada. A rotação da escada também gira a saída. As escadas precisam ter as mesmas dimensões nos dois andares e orientações opostas. Caminhar entre os corrimãos atualiza `Player::lift`. No meio do lance, `Simulation::climb` muda de região mantendo a posição relativa, a passada e a velocidade. `Vision::changeFloor` guarda a memória de cada andar. O lance que sobe do térreo é desenhado inteiro e abaixa quando fica entre a câmera e o personagem. E (`pickup`) usa a porta mais próxima a até 1,25 m ou faz o gesto de pegar. IDs, inventário e estado das portas continuam. Vidro deixa ver e bloqueia movimento e alcance. Trocar de mapa no menu reinicia a partida. Escolher o mesmo mapa fixo retoma a partida na sessão.

**Random House** gera um lote por partida. `--scene random:42` repete a semente 42. `Resume House` retoma a casa atual e mostra a semente. `generateHouse` monta a cena em centímetros e testa com `readScene`. A verificação de acesso em `House::reachable` considera portas abertas, raio do corpo com folga, passagens, patamares e alcance de cada recipiente.

**Plantas.** Cada planta de `src/plans.h` é um desenho em letras por andar, com as medidas mínima e máxima de cada faixa e a lista de ligações. O topo do arquivo explica as letras. `A-B` é porta, `A=B` é vão com moldura e `A*B` deixa a semente escolher. O gerador espelha, gira e varia as medidas. Para criar uma casa, acrescente uma planta e rode `./build/check_simulation plans`, que testa todas elas com várias sementes. Regras que o teste cobra: corredor com 120 a 180 cm livres, já contando os móveis, vão com moldura de 300 a 500 cm na altura das portas, no máximo uma janela em cômodo de menos de 8 m² e nenhuma em closet ou porão, quarto principal com janela e pelo menos 9 m². `./build/check_simulation houses 1 1000` testa um intervalo de sementes. Os desenhos são nossos. Não copie mapas, arte ou código de outros jogos.
**Passagens.** A colisão circular tem 50 cm de diâmetro em pé e agachado e 80 cm ao rastejar. Use `stanceTable` como referência para a simulação e confira os vãos de 40, 50 e 60 cm em `tests/motion.cpp`.

**Mobiliário das plantas.** Mantenha 80 cm entre janelas da mesma fachada, 30 cm livres de cada lado da privada e pelo menos 90 cm à frente das bancadas de cozinha. Preencha o canto em L com `counter_corner` ou `corner_upper`, sem inventário. Reserve 60 cm de cada lado dos sofás e 70 cm à frente do box (`shower`). A partir de 5 m² tente uma bancada de banheiro e, a partir de 8 m², priorize o box antes de tentar até duas bancadas. Todo banheiro precisa de pia, com espelho só em parede livre. Todo quarto precisa de guarda-roupa, inclusive o de duas portas quando faltar espaço. Confira com `checkFurnishing` em `tests/simulation.cpp`. O teste de acesso deve alcançar as duas laterais do sofá e a frente da banheira, do box e da privada. Na cozinha irregular, estenda a bancada junto à pia. No banheiro, alinhe módulos vizinhos e reserve 80 cm entre conjuntos separados. Nas peças de canto, a luz vem do piso livre na diagonal do L, além das duas frentes. `drawWallBehind` usa o lado livre para iluminar o revestimento atrás e acima dos móveis, sem cobrir janelas. Teste pia e bancada juntas antes de separá-las. Mantenha acessível cada tile de passagem e reserve os 120 cm em frente aos móveis do corredor.


**Vão com moldura.** `doorway X Z [LARGURA]` abre a parede sem folha, de 60 a 600 cm. A peça `archway` (`Arch`) é a verga, na altura das portas. Ela não bloqueia o corpo e entra no recorte de paredes. `addDoorway` a cria sozinha.

**Luzes de teto.** `Rooms::build` identifica os cômodos por andar, incluindo os vãos sem folha em `World::passages`. A placa precisa de uma faixa de parede livre de pelo menos 18 cm, sem sobrepor o batente. Pode ocupar a parede lateral perto da entrada. A tecla e o indicador laranja de `drawSwitch` ficam junto à placa, separados do recorte em `Room::frame`. `F` (comando `light` nas rotas) alterna a luz pelo lado interno, até 1,4 m, sem disputar E com portas e cortinas. `Room::updateLights` atualiza uma textura por andar apenas quando necessário, com buffers reaproveitados. Confira o alcance em `checkAccess` e os dois modos de iluminação em `tests/fotos.txt`.

**Janelas.** `sash X Z [LARGURA]` cria a guilhotina (90 cm por padrão), com o bit `sashWindow` de `Fixture::visual` preservado ao marcar a fachada. `window` mantém o modelo original. Ambas usam `sillStone(world.style)` e a mesma regra de cortinas.

**Cortinas.** Toda janela começa com cortinas abertas. A tecla E no lado de dentro alterna `Opaque` na própria `Pane`, preservando `Glass`, a colisão e o alcance. `World::replace` atualiza a máscara de visão. Confira tanto `clearSight` como `seesActor` nos dois sentidos e as fotos `cortina-*`. O mapa estático de luz rica não muda durante a interação.

**Acabamentos.** Em `src/paints.h`, `houseTimber(world.style)` escolhe um par de tons naturais por casa. Use `Grain` para a madeira dos móveis e a guarnição escura para batentes e rodapés. Use `Porcelain` para louça lisa, `Mirror` para espelhos azuis e `Glaze` para os azulejos das paredes. O gerador verifica o acesso às cortinas e procura espaço livre para tapetes nos quartos e banheiros. Confira as fotos `interior-*` e os testes de acesso em `tests/simulation.cpp`.

**Arte da casa.** `src/props.cpp` monta prismas com materiais e paletas por tipo. `style N` depois de um móvel escolhe a variante e `paint X Z W D NAME` define o acabamento das paredes na área. `src/decor.cpp` prepara o piso por andar. As imagens ficam em `assets/`. `Rich lighting` na aba Video ativa mapas de luz estáticos e o pós-processamento de `src/shaders/post.glsl`. O campo de visão continua dinâmico nos dois modos. Confira as fotos `stairs-flight`, `random-living` e `house-light` de `tests/fotos.txt`.

**Ajustar bolha ou visão:** mude o número em `src/look.def`. Número novo: uma linha `LOOK(...)` lá e o uso no código.

**Nova opção:** campo `int` em `Options`, uma linha em `fields` (`src/options.cpp`) e o controle na aba, em `src/menu.cpp`. Salvar, carregar, limitar e restaurar saem da tabela. Aplique o efeito onde for usado. Não mostre opção que não faz nada.

**Nova HUD (qualquer coisa desenhada sobre o jogo):** precisa seguir o tamanho escolhido pelo jogador (Small, Normal, Large). Desenhe dentro de `BeginMode2D` com zoom `canvasScale(options)`, em unidades, e divida o mouse pela mesma escala (modelo: `Panels::draw`). A área tem no mínimo 1280 x 720 unidades e cresce nos tamanhos menores: encoste nas bordas com `GetScreenWidth() / escala`, nunca com 1280 fixo. Linhas finas usam `Canvas::line`, senão somem no Small. Janela que o jogador move entra em `Options::resizeHud`. Inclua fotos com `--option hud_size=0`, `1` e `2`.

**Cor de destaque:** nunca escreva laranja fixo. Use `c.accent` do `Canvas`, ou `accentOf(options)` fora dele, e `c.onAccent()` para texto por cima dela. `orange` é só para desenhos que não seguem o tema (ícones, gravidade de ferimento).

**Ferir o personagem:** `simulation.health.hurt(BoneLayer, bone::Femur + 1, .8f)` (o `+ 1` é o lado esquerdo, e a força vai de 0 a 1). Só isso: o osso ou órgão pisca com contorno vermelho, a lista e a miniatura se atualizam. `heal` tira da lista. Falta criar: tipos de ferimento, sangramento, tratamento, efeito nos `stats` e morte. A conta da vida em `Health::recount` é provisória. Quando existir dano de verdade, tire o menu de teste (`HealthPage::drawMenu` e o botão direito em `drawWounds`) ou deixe-o só em Empty Tiles.

**Novo osso ou órgão:** osso e órgão são um nome em `src/health.h`, o texto em `src/health.cpp` (mesma ordem) e o desenho em `src/shapes.cpp` (metade esquerda do personagem, o espelho sai sozinho).

**Novo item de tratamento (comida, água, remédio):** um item comum, com a linha dentro de `treating({...}, need::bit(need::Painless))` em `src/items.cpp`. Pode tratar vários, somados com `|`, e `need::Wounds` são os ferimentos. Ele aparece sozinho na aba Saúde quando o personagem precisa dele. A lista só mostra e move: usar o item ainda não existe. `Load` é o único status sem item, de propósito.

**Status e efeitos (moodles):** `simulation.condition.level[need::Water]`, de 0 a 100, e 100 é sempre bom. A barra e o quadrado se atualizam sozinhos. Ainda não há regra que mude os valores: quem criar tira o clique de teste de `HealthPage::drawCondition`. Barra nova: o nome em `need`, uma linha em `needNames` (`src/condition.h`), a cor padrão em `tints` (`src/conditionpage.cpp`, sempre lida por `needTint(i, options)`, que aplica a cor escolhida pelo jogador) e o desenho em `needDrawings` (`src/icons.cpp`), na mesma ordem.

**Dar XP:** `simulation.skills.earn(skill::Carpentry, 3)`, com o valor antes dos multiplicadores: eles e a subida de nível são aplicados ali. Livro lido: `skills.books[i] = {5, 3, 4}` (x5 para aprender os níveis 3 e 4). `magazines` é igual, `talent[i]` vai de 0 a 3 e `world` vale para tudo. Os níveis ainda não mudam nada: quem criar o efeito lê `skills.level[i]` e, para o corpo, usa `resolve`. Quando existir leitura, tire os cliques de teste de `SkillPage::draw`. Habilidade nova: o nome no `enum` e a linha em `skillTable`, na mesma ordem.

**Efeito da Eficiência (ainda não feito):** no mod de origem, o tempo de toda ação é multiplicado conforme o nível, de 0 a 10: 2 / 1,8 / 1,4 / 1 / 0,9 / 0,8 / 0,7 / 0,6 / 0,5 / 0,4 / 0,3. O nível 3, o inicial, é o tempo normal. Ações muito curtas ficam de fora. Cada ação terminada dá 1 XP, e da 11ª igual seguida em diante cada uma dá 10% menos que a anterior. Aqui o lugar natural é onde `Carrier::seconds` é usado, e depois fabricar, curar e ler.

**Nova aba na janela do Tab:** um nome em `Inventory::Page`, o texto e a tecla em `drawTabs` e o conteúdo em `Inventory::draw`.

**Novo modelo ou animação:** siga `modelos/LEIA.md`. O arquivo vai em `assets/`, sem subpasta, porque a atualização dos jogadores só lê arquivos soltos. A animação usa as medidas do esqueleto: nunca escreva tamanho de perna ou braço fixo em `pose.cpp`, use `rig`.

**Nova postura ou ação:** uma linha na tabela de `src/stance.h`. O nome dela é o nome da animação e a palavra do trajeto. A tecla fica em `Room::frame`. Se a postura pede um raio maior, `Player::step` espera até haver espaço segundo `World::fits`.

**Mudar um personagem (skill, trait, ferimento):** cada `Player` tem `stats` (altura, andar, lado, correr, mancar), que pode mudar a qualquer passo. Guarde a base e a lista de efeitos e recalcule sempre do zero: `player.stats = resolve(base, {alto, pernaFerida})`. Não desfaça efeito na conta. A altura muda aos poucos (`Player::growth`), a velocidade pela aceleração normal, e a animação se ajusta sozinha. Nunca escreva altura ou velocidade fixa no código novo. Para experimentar: `--stat height=2.0 --stat run=3`. Atributo novo: campo em `Stats`, linha em `statFields` e o uso. `limp` vai de -1 (perna direita) a 1 (esquerda) e só muda o jeito de andar: a velocidade menor vem de `walk` e `run`. Ainda não existem a lista de efeitos nem a escolha no início.

**Mudar velocidade ou animação:** altere `Player::step` ou `gait.h`, rode `check_motion` e olhe o personagem de lado, de frente e nas diagonais, em zoom perto e longe, parado, partindo, correndo, freando e invertendo. Ajuste o teste somente se o comportamento desejado mudou.

**Nova tela:** inclua em `Screen` (`src/menu.h`) e trate em `main.cpp`.

**Shader:** GLSL 120, OpenGL 2.1. Nada de `in`/`out`, `texture()` ou laços dinâmicos caros. Mantenha a primeira e a última linha dos arquivos em `src/shaders/`: elas os embutem no executável.

## 5. Personagens: o que está pronto e o que falta

A base aceita novos personagens humanos, tamanhos, velocidades e animações, inclusive mudando no meio do jogo. Use estes caminhos em vez de criar outro sistema.

| Para... | Faça | Programar? |
|---|---|---|
| Novo personagem | `.glb` em `assets/` e uma linha em `assets/characters.txt` (`modelos/LEIA.md`) | não |
| Trocar o modelo do personagem principal | `character default nome.glb` em `characters.txt`. Animações e controles continuam | não |
| Altura, velocidades ou cores de um personagem | linhas abaixo dele em `characters.txt` | não |
| Trait, skill ou ferimento | um `Effect` e `player.stats = resolve(base, {efeitos})` | sim, pouco |
| Trocar o agachar por uma animação | clipes `crouch_idle` e `crouch_walk` em `assets/animacoes.glb` | não |
| Nova ação (golpe, cair, beber) | o clipe, uma linha em `Action` e em `actionTable` (`src/stance.h`) e quem a dispara | sim, pouco |
| Rastejar | clipes `crawl_idle` e `crawl_walk` e uma tecla em `Room::frame`. Velocidade e raio já existem | só a tecla |

### Modificações que ainda serão necessárias
Faça cada uma só quando a parte do jogo que a usa for pedida. Nenhuma exige refazer o que existe.

- **Regras:** a vida e os ferimentos existem (`Health`), mas nada no jogo os causa e eles não mudam o personagem. Não há dano, lista de traits nem escolha de personagem no menu. O personagem sabe mancar, mas nada o faz mancar. Quem criar isso guarda a base e os efeitos ativos de cada personagem e chama `resolve` quando a lista mudar.
- **Outro jeito de andar em pé (zumbi):** andar e correr são calculados em `gait.h` e `pose.cpp`, iguais para todos. `Avatar::update` só procura clipes a partir de `Crouching`. A extensão é permitir clipes de andar em pé por personagem, presos a `phase`, como já ocorre no agachar.
- **Ações simultâneas:** cada personagem toca uma por vez (`Player::action`), e ela não pode ser interrompida. Um golpe recebido durante outra ação vai precisar de prioridade.
- **Roupas, mochilas e armas separadas:** cada personagem é um modelo inteiro, com uma malha e uma textura. Hoje só a cor das partes muda (`Avatar::paint`). Peças rígidas podem seguir a transformação de um osso, que `Avatar::update` calcula e ainda não guarda. Roupas precisam de outra malha com os mesmos ossos.
- **Vários personagens na tela:** `Cast` e `Avatar` já aceitam muitos, com o corpo compartilhado, e `bench_avatar` mede 40. Mas `Room` e `Simulation` têm um `Player` só, e não há colisão entre personagens nem ordem de desenho entre eles e os móveis.
- **Agachar e visão.** A máscara de iluminação do piso ainda é 2D. Entre personagens, a linha de visão considera a altura dos olhos, dos obstáculos e das aberturas.

### Limites atuais
Altura de 1,50 a 2,10 m (`statFields`), corpo humano de duas pernas e pernas entre 75% e 130% da proporção do modelo base. Criança pequena, animal ou quatro patas pedem outro movimento. Falta medir tudo em um PC antigo real.

## 6. Decisões já tomadas (não desfazer sem pedido)

- **Velocidades:** o personagem padrão anda a 1,85 m/s, de costas 1,85, de lado 1,50, e corre a 4,60. Altura de 1,75 m. Os demais vão de 1,50 a 2,10 m, com o mesmo raio de colisão, para todos passarem nas mesmas portas. Fontes no README.
- **Corrida:** com Shift, corpo e campo de visão seguem o WASD, não o mouse. É intencional. Só a cabeça continua no mouse.
- **Cabeça segue o mouse** em todos os movimentos, para os lados e para baixo, sem mexer no resto do corpo (`Player::look` na simulação, `look` em `src/pose.cpp`, aplicado depois dos clipes). Limites: 69° do corpo, 75° do peito e 40° para baixo. Correndo com o mouse atrás, ela volta para a frente. O campo de visão não segue a cabeça.
- **Curvas na corrida:** mudar até 45° (apertar ou soltar uma tecla) mantém a velocidade máxima e faz uma curva curta. De 90° em diante, o personagem freia.
- **Pés apoiados não deslizam**, o quadril não vai para a frente do tronco ao arrancar e a pose de corrida não parece "sentada". Esses defeitos já existiram e foram corrigidos.
- **Agachar** com C, a 55% da velocidade de andar. Correr levanta o personagem. De mãos vazias, os braços ficam em guarda de boxe, um pouco baixa e aberta (`guard`, em `src/pose.cpp`). Quando existirem itens e armas, cada um terá sua pose de braços, e a guarda continua sendo a das mãos vazias.
- **Postura de combate:** segurar o botão direito, como no Project Zomboid. Ergue a mesma guarda em pé, o corpo encara o mouse, anda 20% mais devagar e não corre, mesmo com Shift. Soltar com Shift apertado volta a correr. Agachado, mantém a velocidade de agachar. Na simulação é `Intent::ready` e `Player::ready`: ataque, empurrão e mira futuros devem partir dela.
- **Os movimentos atuais são a base de todos os personagens.** Trocar o modelo 3D não pode exigir refazer animação nem controle. Movimento novo entra na base (`pose.cpp` com medidas de `rig`, ou um clipe em `animacoes.glb`), nunca preso a um modelo. Confira nos modelos existentes e em `modelos/conferir.txt`.
- **Giro de 180° parado** em cerca de 0,5 s, com reposicionamento dos pés.
- **Visão:** 190°, bordas suaves. Preto puro só no que nunca foi visto. Áreas lembradas ficam levemente escuras.
- **Paredes.** General → Wall cutaway usa `wall_mode` (0 Lower, 1 Dots, 2 Transparent). O padrão é Lower animado até 30 cm. Desmarcar Animate lowering walls (`wall_slide`) elimina a animação.
- **Câmera diagonal** (pedido dos donos, como no Project Zomboid): ortográfica, do canto +X +Z, 30° de inclinação. Não volte para a vista alinhada aos eixos.
- **Recorte por cômodo.** `Rooms` marca os tiles de cada andar ao abrir a cena. Portas e janelas separam cômodos mesmo quando a porta está aberta. O exterior recebe zero. A direção do olhar e a luz do piso nunca decidem o recorte. `WallCuts` abre apenas trechos próximos de 50 cm na face do cômodo voltada para a câmera e `Bubble::covers` protege o personagem mesmo fora dele. Espere 0,3 s para fechar. A parede física continua inteira.
- **Visão de personagens.** Use `seesActor` em `src/actor_sight.h` separadamente para cada observador, com os olhos e a direção dele. Um inimigo pode ver o jogador pelas costas. Um futuro servidor deve decidir essa visibilidade antes de enviar os alvos. A câmera só realça alvos visíveis. Confira `camera-*` em `tests/fotos.txt`.
- **Grade de 10 cm** (`src/grid.h`): toda posição e medida de planta é múltipla de 10 cm. Tiles de piso de 50 cm, chunks de 32 tiles (16 m) e setores de 8 tiles (4 m) para as consultas. Paredes de 5 a 40 cm, em passos de 5, centradas na linha. Pé-direito 2,70 m, portas de 80 × 210 cm em vão de 100 cm. Parede longa é um objeto só.
- **Ângulo livre** só para móveis, veículos e entulho. Paredes ficam retas.
- **Tela cheia** em toda abertura, por padrão. Fundo do menu totalmente preto.
- **Inventário híbrido:** lista, e não grade de encaixe. Peso (kg) é do corpo todo, até 45 kg, e a mochila não o reduz. Volume (L) e comprimento máximo são de cada recipiente. Mover leva tempo, maior para o que é pesado e grande. O jogo não pausa e o personagem anda com a janela aberta. Arrastar move, Ctrl+clique seleciona vários, um clique no título minimiza o recipiente, Shift+clique passa para o outro lado.
- **Pilhas abertas** (janela do Tab): item com mais de 1 tem uma setinha que mostra as unidades logo abaixo dele, como no Project Zomboid. Clique escolhe uma, Ctrl soma, Shift escolhe o intervalo, e o que for feito depois (arrastar, soltar em aba, menu) vale só para as escolhidas. Na simulação a pilha continua sendo um `Item` com `count`: as unidades existem só na tela, e a `Order` leva a quantidade.
- **Dois inventários**, com os mesmos itens e regras. Os painéis do topo copiam o funcionamento dos do Project Zomboid (dois painéis que abrem com o mouse, um recipiente por vez, ícones ao lado, clique duplo, botões embaixo). Não use arte nem código dele. A janela completa (Tab) já foi aprovada e não deve virar cópia dos painéis. Com ela aberta, eles somem.
- **Corpo na janela completa:** retrato do personagem no meio, quadrados em volta e barra rápida embaixo. Arrastar o retrato ou usar a roda do mouse sobre ele gira 360°. Ele é uma foto (`Portrait`), refeita só quando muda o que está vestido, a aparência ou o ângulo: nunca a cada quadro. Cada quadrado mostra o item principal e só abre as camadas com o mouse em cima. As roupas ainda não aparecem no retrato porque não têm modelo 3D (seção 5). Quando `Avatar` as desenhar, o retrato as mostra sozinho.
- **Tela de saúde:** abre com H, pela aba Saúde em cima da janela do Tab ou clicando na miniatura. Inventário e Saúde são páginas da mesma janela, com a mesma posição e tamanho. Quatro colunas: status, corpo com a vida embaixo, ferimentos e itens de tratamento. Estes mostram só o que o personagem precisa agora, do mais urgente para o menos, ou todos, conforme os dois botões no topo da lista. Em status, as barras ficam em cima, com 5 secções e porcentagem, e os efeitos embaixo, em quadrados da cor da barra, sempre do mais grave para o mais leve, que só aparecem abaixo de 80% (a primeira secção perdida) e pioram a cada secção. Se não couber, a coluna inteira rola. Os nomes são curtos e iguais na barra e no efeito (Fome, Dor, Pânico), e as cores são levemente desbotadas. Não há barra de tédio nem de peso corporal, por decisão dos donos. Osso quebrado e órgão danificado piscam com contorno vermelho. No topo do corpo há sete abas com ícones, como as dos recipientes: ossos e órgãos, temperatura, isolamento térmico, isolamento contra o vento, permeabilidade, proteção balística e anticorte. As seis últimas usam a silhueta vazia e as mesmas 24 regiões (`src/regions.h`), com o valor escrito em cada uma, em graus na temperatura e em porcentagem nas outras (com a janela muito baixa, só as diferentes do normal). A miniatura segue a ideia do mod Mini Health Panel do Zomboid (cor por gravidade, pisca, arrasta, fixa, clique abre a tela), sem arte nem código dele. A anatomia deve continuar correta: o lado direito do personagem fica à esquerda da tela, como num atlas.
- **Habilidades:** terceira página da mesma janela (K). Seguem as regras e os números do Project Zomboid, em barras horizontais de 10 secções, com o XP obtido e o necessário logo depois da barra e um multiplicador único ao lado do nome (o detalhe aparece com o mouse). Revistas também multiplicam, o que no Zomboid não ocorre: foi pedido assim. A Eficiência, em Passivas, vem de um mod e segue os números dele.
- **Visual dos inventários:** plano e translúcido, sem degradê, com a cor do tema só como destaque. A opacidade segue a opção do jogador nos dois.
- **Tamanho da HUD:** três opções, Small (70%), Normal (85%, padrão) e Large (100%), em Configurações, HUD (`hudSizes` em `src/options.h`). Os nomes em inglês foram pedidos assim. Toda HUD nova segue isso. Menu e configurações não são HUD. Em telas pequenas a redução para em 0,7 pixel por unidade, para o texto continuar legível.
- **Abas da lista "Você carrega"** (janela do Tab): a primeira é sempre tudo, a segunda é sempre só o inventário do personagem (vestido, mãos e bolsos das roupas) e depois vem uma por bolsa equipada (`isBag`: mochila, pochete, cinto ou bolsa nas mãos). Soltar um item numa aba guarda nela. As três colunas começam alinhadas abaixo das abas. A lista "Perto de você" segue a mesma lógica: tudo ao alcance, chão, um por móvel e um por bolsa no chão. A aba "tudo" fica sempre à vista, e as outras rolam (setas, roda do mouse ou arrastando um item até a seta) quando não cabem.
- **Cor do tema:** uma só para HUD, menu e configurações, guardada como matiz, saturação e brilho. O brilho mínimo é 40%, para não sumir no fundo preto.
- **Aba Tudo nos painéis do topo:** é a primeira de cada faixa e a padrão. Em "meus itens" mostra tudo o que o personagem tem (`bodyPlace`), no saque tudo ao alcance (`nearbyPlace`). Os móveis ao alcance ficam contornados na cor do tema (`Room::around`, preenchido por `Panels::around`). Clicar num móvel no jogo abre-o no painel, só fora da postura de combate (`room.aiming`, que lê o mouse real). Cada painel tem busca própria no título (`Side::search`, um `SearchField` de `src/itemui.h`, o mesmo da janela do Tab: até 32 letras, cursor nas setas, Home, End, Delete e no clique, e o texto corre para acompanhar o cursor; filtro em `searchMatch`). A caixa ocupa o que o nome do recipiente deixa livre, nunca menos que duas palavras: nome longo é cortado. `--search texto` a preenche nas fotos. Há colunas kg e L que ordenam com um clique. Enquanto se digita, `Panels::writing` desliga as teclas do jogo.
- **Janelinhas de status e efeitos:** a de barras não escreve nomes, só mostra o da barra sob o mouse, com barras finas e a mesma altura da miniatura. Por padrão ficam à esquerda da miniatura (barras) e embaixo dela (efeitos). Na postura de combate as três janelinhas ignoram o mouse, para passar por cima não a desfazer. Movem e fixam como a miniatura, e clicar abre a Saúde. Na tela de saúde, o olhinho de cada barra (`barsHidden`) e de cada quadrado de efeito (`moodsHidden`) escolhe o que aparece. "Na tela, só as caídas" (`barsDropped`) mostra só as barras abaixo da primeira secção, e vale junto com os olhinhos. Somem quando não há nada para mostrar. Em Configurações, HUD, cada uma das três pode ser desligada e tem opacidade do fundo e do desenho (`healthShown`, `healthBack`, `healthFront` e iguais para `bars` e `moods`). Mais abaixo na mesma aba, que rola com a roda do mouse (`--scroll N` na foto), cada status tem a sua cor, usada na barra e no efeito (`needHue`, `needSat`, `needValue`, matiz -1 é a padrão). São listas, fora da tabela `fields`, salvas como `need_hue_3`.
- **Equipamento:** 16 grupos em volta do retrato: cabeça em cima; rosto, pescoço, tronco, colete, braços e luvas à esquerda; costas, cintura, armas do cinto, pernas, proteção das pernas e bornais à direita (o colete leva junto bolsa e arma no peito); mão principal, pés e mão secundária embaixo. Proteções rígidas (ombreiras, braçais, cotoveleiras, antebraços, coxais, joelheiras, caneleiras, virilha, protetor de pescoço) seguem as peças de uma armadura anti-tumulto, e cada lugar guarda um par: a improvisada de revista, a especializada e a medieval futura usam os mesmos lugares. Acima do retrato, duas abas: "Corpo" (o retrato) e "Equipados" (lista com rolagem de tudo o que está vestido e nas mãos). Lugares gêmeos (`slotKind`) aceitam os mesmos itens: bornal direito/esquerdo, pochete frontal/traseira, arma no peito e duas nas costas, arma branca e coldre de cada lado do cinto; `Items::spot` escolhe o primeiro livre. Lugares de `slotNeeds` só existem (`Items::opened`) se o que os segura está vestido e tem `mounts`: visão noturna no capacete com trilho, acessórios no colete, armas e lanterna no cinto. Sem isso o quadrado nem aparece.
- **Duas mãos:** `MainHand` e `OffHand` são lugares separados e aceitam qualquer item. Item `bothHands` (espingarda, machado, taco) na mão principal ocupa as duas, e a outra é esvaziada ao equipá-lo. Pôr algo na outra mão (Shift + número da barra rápida, ou "Segurar na mão secundária" no menu) o deixa com uma mão só, assim como "Segurar com uma mão só" (`Order::alone`). `Items::grip` diz como as mãos estão: quem criar combate lê `oneHanded` para aplicar precisão menor, lentidão, menos dano e mais cansaço. Nada disso existe ainda. A lanterna também vai no lugar do cinto (`BeltLight`): a tecla para acendê-la vem com a luz.
- **Barra rápida:** 10 atalhos, teclas 1 a 9 e 0 (`quickKey`, `quickLabel`). Não é um lugar: o item continua onde está (coldre, bandoleira, costas, mochila) e a tecla o põe na mão principal ou o devolve para lá. O tempo de sacar vem de onde ele está (`Carrier::reach`): coldre, lanterna do cinto e porta-carregadores quase na hora, bandoleira rápida, arma nas costas mais lenta, dentro de bolsa o tempo da bolsa mais o peso. Põe-se um atalho arrastando o item até o número, ou pelo menu do botão direito, na linha "Barra rápida" com os 10 números (os ocupados aparecem na cor do tema e o nome do item que sai aparece embaixo). Na janela do Tab ficam em duas linhas de cinco. Na aba HUD das configurações, "Barra rápida na tela" muda só a barra de baixo da tela (`quick_size`, `quick_opacity`, `quick_empty`, `quick_hidden` com um bit por atalho): tamanho Small/Normal/Large próprio, opacidade, esconder vazios (voltam enquanto se arrasta um item) e esconder números; os visíveis ficam juntos no meio (`quickShown`, `quickPlace`). As teclas e a barra da janela do Tab não mudam.
- **Proteções rígidas e mapas da saúde:** cada lugar de armadura protege exatamente as regiões da aba Saúde que lhe cabem (`slotRegions`: ombreiras os dois ombros, joelheiras os dois joelhos...). O teste `check_items` recusa item desses lugares que cubra outra coisa ou não tenha proteção balística ou anticorte, então os mapas "Proteção balística" e "Anticorte" mostram sempre peça por peça.
- **Sliders** andam de 1 em 1.

## 7. Regras de código

- Solução mais simples que resolva. Structs, funções e vetores. Sem herança profunda, templates complicados, ECS ou abstração sem uso.
- Arquivos pequenos, um assunto por arquivo, mudanças localizadas. Siga o estilo do arquivo (4 espaços, cerca de 110 colunas).
- Nada de alocação por quadro, estado global mutável ou consulta ao mundo inteiro. Use `world.visit` com uma área.
- Simulação (`stats.h`, `stance.h`, `motion.h`, `gait.h`, `world.h`, `build.h`, `items`, `carrier`, `health`, `skills.h`) não inclui Raylib nem lê entrada. Isso permite testar sem janela e, depois, rodar num servidor.
- Aleatório ou procedural sempre com semente fixa.
- Dependência nova só com aprovação. Não edite `vendor/`.
- Não use função direto como índice de uma escolha entre listas (`(a ? b : c)[std::min(x, 3)]`): o g++ 12 do container gera código errado. Guarde o índice antes.
- Otimize com medição, não por palpite. Comentários explicam o porquê.

## 8. Trabalhando em dupla com IAs

1. `git pull` antes de começar.
2. Um assunto por ramo e commits pequenos com mensagem clara.
3. Rode `bash scripts/testar.sh` antes de enviar e olhe o jogo se a mudança for visual.
4. Nunca use `git push --force` na `main` nem apague trabalho do outro.
5. Diga com clareza o que foi testado e o que não foi.
6. Não envie `settings.ini`, pastas `build*`, senhas ou dados pessoais.

Antes de um pedido grande ou ambíguo, confirme com a pessoa o que ela quer ver no jogo.

## 9. Limitações e próximos passos possíveis

- Cada cena aceita um térreo, um porão e um andar de cima, cada um com até 100 m por lado. Há uma escada entre cada par de andares, com altura interpolada. Do lado de fora a casa aparece só com o térreo, sem telhado. Janelas são fixas.
- A textura da visão cobre uma região local (`Vision::init`). Num mundo grande ela precisa acompanhar a câmera, e a exploração deve ser salva por chunk.
- `Items` é uma lista única e cada consulta percorre todos. Serve para uma sala. Num mundo grande, separe por chunk, como os objetos.
- `World::unload` existe, mas não há carregamento automático nem gravação de chunks.
- Os quatro volumes são salvos, mas não há áudio.
- O que falta nos personagens está na seção 5.
- MSAA só muda ao reiniciar.
- Falta testar em Intel HD 4000 real e trocar a resolução em tela cheia em monitores variados.
- Ideias oferecidas e ainda sem resposta: pôr móveis na sala de teste e um trote de costas a cerca de 2,1 m/s.

O histórico do Git antes deste projeto contém outro jogo, feito em Godot. Ele não tem relação com este código.
