# Mapa do código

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
| Posturas, ações e modos de andar (`Pace`): nomes, velocidade, raio, duração | `src/stance.h` |
| Como os braços seguram cada tipo de arma | `src/hold.h` (tabela), `carry` em `src/pose.cpp` |
| Armas na mão e no chão: modelos 3D (feitos em código), por onde se segura cada uma, desenho | `src/weapons.h`, `src/weapons.cpp`, shaders `weapon.glsl` e `weaponvertex.glsl` |
| Textura única das armas | `scripts/armas.py` gera `assets/weapons.png` |
| Modelo 3D de todo o resto (roupas, bolsas, comida, remédios, ferramentas), e do martelo, da faca, da chave de fenda e da espingarda | `src/goods.h`, `src/goods.cpp`. Textura: `scripts/objetos.py` gera `assets/goods.png` |
| Ferramentas de forma usadas pelos dois (tubo, caixa, lâmina, normais) | `src/lofts.h` |
| Golpes: caminho da arma e tempos | `swingKeys` (duas mãos) e `sideKeys` (uma) em `src/hold.h`, `Path` em `src/pose.cpp` |
| Pose dos ossos, agachar, mancar, mistura de animações | `src/pose.cpp` |
| Malha e cores de cada personagem na tela | `src/avatar.cpp` |
| Corpo padrão, medidas do esqueleto (`Rig`) | `src/body.cpp`, `src/body.h` |
| Leitura dos modelos e animações GLB | `src/model.cpp`, regras em `modelos/LEIA.md` |
| Lista de personagens | `assets/characters.txt`, lido por `src/cast.cpp` |
| Página de criar o personagem (aparência e nome), e o que fica guardado em `character.ini` | `src/people.h`, `src/people.cpp` |
| Aparência das 12 pessoas (rosto, corpo, cabelo, roupa) | tabela `G` em `modelos/pessoas.py`, regras em `modelos/LEIA.md` |
| Cone de visão, sombras, memória | `src/vision.cpp` |
| Shaders | `src/shaders/*.glsl` |
| Lista de sons, e qual é o de cada piso, item e móvel | `src/sounds.h` |
| Mistura dos sons: volume, lado, abafado, ambientes, limite | `src/mixer.h`, `src/mixer.cpp` |
| O que se ouve: ambiente de cada lugar, máquinas, respiração, vozes, barulhos distantes, música do menu | `src/listener.h`, `src/listener.cpp`, regras em `docs/sons.md` |
| Gravações: de onde vêm e onde são cortadas | `scripts/sons.txt`, lido por `scripts/sons.py` |
| Números da bolha e da visão | `src/look.def` |
| Mapas, pisos, móveis e ponto inicial | `assets/debug.txt`, `assets/house.txt`, `assets/zombie.txt`, `assets/zombie_call.txt`, `assets/showroom.txt` e `assets/showroom_buildings.txt`, lidos por `src/scene.cpp` |
| Lista de mapas do menu e geração em segundo plano, com barra de progresso | `src/maps.h`, `src/maps.cpp`, desenho em `src/menu.cpp` |
| Trabalho dividido entre os núcleos do processador (leia as regras no topo) | `src/jobs.h`, `src/jobs.cpp` |
| Forma 3D de paredes, portas, janelas e escada, e quem chama as formas dos móveis | `src/props.cpp` |
| Forma 3D dos móveis de casa: mesas, sofás, camas, armários, estantes, cerca-viva | `src/props_home.cpp` |
| Forma 3D de cozinha, banheiro e lavanderia: balcões, fogões, geladeiras, pias, lixeiras | `src/props_kitchen.cpp` |
| Forma 3D de escritório, recepção, academia e lazer dos prédios | `src/props_office.cpp` |
| Forma 3D de garagem, máquinas, obra, rua e cobertura dos prédios | `src/props_city.cpp` |
| Forma 3D de janelas, portas, batentes, molduras e rodapés | `src/props_openings.cpp` |
| Forma 3D da estrutura dos prédios: escada de incêndio, elevador, rampa, parede de vidro | `src/props_shell.cpp` |
| Ferramentas comuns aos arquivos de formas (blocos, rampas, materiais) | `src/builder.h` |
| Desenho de tudo o que é sólido: guarda as faces prontas e refaz só o que mudou | `src/solids.h`, `src/solids.cpp` |
| Imagens prontas de cada andar: piso, tinta das paredes e luz do dia | `src/bake.h`, `src/bake.cpp` |
| Pisos por andar, lado de fora das paredes, luzes e aviso de interação | `src/furniture.cpp` e `src/decor.cpp` |
| Portas e escada | `Simulation::interaction`, `interact` e `climb` em `src/simulation.h` |
| Plantas das casas geradas (desenhos em texto) | `src/plans.h` |
| Casas geradas: planta, paredes, escadas, portas, janelas, cores, quintal e texto da cena | `src/housegen.cpp` |
| Casas geradas: estrutura `House` e tipos comuns (leia primeiro, é o índice das funções) | `src/house.h` |
| Casas geradas: encaixar um móvel, desfazer, alcance e o lugar livre mais barato | `src/house_place.cpp` |
| Forma 3D do que fica na parede e na bancada: quadros, relógios, prateleiras, micro-ondas. Cores de cada variante | `src/props_decor.cpp` |
| Forma 3D das peças de chão e de quintal que dão vida aos cômodos: piano, lareira, fliperama, caçamba, balanço | `src/props_room.cpp` |
| Formas finas usadas nas duas: canto chanfrado, tubo, almofada, moldura, porta com almofada, desenho plano | `src/forms.h` |
| Casas e prédios gerados: o que vai nas paredes, nas bancadas e nos cantos, depois dos móveis | `src/house_decor.cpp` |
| Casas geradas: o que cada cômodo recebe (quarto, banheiro, cozinha, sala...) | `src/house_rooms.cpp` |
| Prédios gerados: regras no topo (leia primeiro), planta do andar, núcleo, corredores | `src/tower.h`, `src/tower.cpp` |
| Prédios gerados: rua, garagens com rampas, andar técnico, cobertura | `src/tower_base.cpp` |
| Prédios gerados: prédio em construção | `src/tower_site.cpp` |
| Prédios gerados: tipos e nomes, como o resto do jogo os pede | `src/towergen.h` |
| Plantas de cada parte de um prédio: apartamentos, escritórios, repartições, recepções (desenhos em texto) | `src/units.h` |
| Uma dessas partes: medidas, paredes, portas e janelas | `src/unit.h`, `src/unit.cpp` |
| Uma dessas partes: o que cada cômodo recebe | `src/unit_rooms.cpp` |
| Elevadores: chamar, portas, viagem | `src/lifts.h` |
| Viagem de elevador na tela: poço escuro, luz dos andares, balanço | `src/liftride.cpp` |
| Botões do elevador e aviso do andar na tela | `src/liftpanel.h`, `src/liftpanel.cpp` |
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
| Cômodos de cada andar (preenchimento ao abrir a cena), interruptores | `src/rooms.h` |
| Trechos de parede encostados em outra parede, que pegam a luz do lado para não ficarem pretos, e o rodapé de cada cômodo | `src/joints.h`, `src/joints.cpp` |
| Trechos de parede abertos pelo recorte (em volta do personagem e do ponto olhado) e a espera para fechar | `src/wallcuts.h` |
| Quem vê quem (olhos, cone, vidro), igual para jogador e inimigos | `src/actor_sight.h` |
| Socos e chutes: tempos, força, empurrão e o caminho de cada mão e pé | `src/bare.h`. Quem escolhe o próximo soco: `Player::step`, em `src/motion.h`. Desenho em `src/pose.cpp` |
| Os 5 golpes de finalização: quando cada coisa acontece | `src/finish.h`. Quem começa, mata e gira: `seize` e `finishing` em `src/simulation.h` |
| Os 5 golpes de finalização: como os dois corpos se mexem | `src/grapple.h` e `src/grapple.cpp`: chaves de quem bate (`acts`) e o caminho do zumbi (`paths`), que é um corpo caindo levado pelas juntas |
| Sangue: gotas, manchas, poças, paredes, pegadas, cabeça solta e tripas | `src/gore.h` e `src/gore.cpp`. Roupa e pele sujas, cabeça amassada ou arrancada: `Avatar::soak`, `crushed` e `headless` em `src/avatar.cpp`. O sangue de cada golpe comum vem de `Simulation::spills` |
| Zumbi: como anda, persegue, cambaleia e fica atordoado | `src/zombie.h`. Quem o põe no mapa e traz o próximo: `raise` e `refill` em `src/simulation.h`. Postura e balanço (`Player::Daze`): `src/pose.cpp` |
| O que o zumbi sabe: vê, ouve, procura, desiste e vaga | `src/mind.h`. Até onde se ouve cada barulho: `carries`. Quem chama, abre a porta à força e espalha os que vagam: `wake`, `bang` e `scatter` em `src/simulation.h` |
| Caminho do zumbi em volta de paredes e móveis, e o pé de cada escada (`Flight`) | `src/paths.h`. Subir e descer, igual para jogador e zumbi: `ride` em `src/simulation.h` |
| Ataque do zumbi e infecção: tempos, força, o que solta e o que morde | números e `Infection` em `src/clinch.h`. O bote: `Zombie::step`. Quem segura, morde, solta e morre: `grabbed`, `struggle`, `bite`, `breakFree`, `sicken` e `die` em `src/simulation.h`. Os dois corpos: `clutch`, `clutchHands` e `feast` em `src/grapple.cpp` |
| Tela infectada: veias, cor doente, vermelho da mordida, olhos que fecham | `src/fever.h` e `src/fever.cpp`. Aviso de Espaço e tela de morte: `src/decor.cpp` |
| Queda de quem morre, com o corpo solto | `src/ragdoll.h`, `src/ragdoll.cpp` |
| Aparência dos zumbis | tabela em `modelos/pessoas.py`, lista em `assets/characters.txt` (`undead`), escolha em `Room::dressDead` |
| Jogar com amigos: quem entra, o que cada computador decide, mensagens e retratos (leia o topo primeiro) | `src/session.h`, `src/session.cpp` |
| O amigo dentro da simulação: corpo, quem o segura e o que ele fez (`Deed`) | `src/guest.h`. Zumbi que escolhe quem perseguir, agarra, solta e morre pelas mãos de um amigo: `choose`, `caught`, `tend` e `struckBy` em `src/simulation.h`. Zumbi visto de longe: `follow` |
| Amigo e zumbi como viajam pela rede, e o movimento entre dois retratos | `src/bodies.h` e `src/between.h` |
| Quando mostrar o que chegou, sem tremer nem saltar | `src/track.h` |
| Mensagens que não podem se perder, em cima do UDP | `src/link.h`. Bytes: `src/bytes.h`. Mapa comprimido: `src/pack.h` |
| Página de abrir, achar e entrar numa partida | `src/lobby.h`, `src/lobby.cpp`. Quem troca de mapa, entra e sai: `src/main.cpp` |
| Amigo no mundo: roupa, pose, arma e o zumbi que o segura | `src/friends.cpp` (funções de `Room`) |
| Nome em cima do amigo, seta na borda, lista com a vida e avisos de quem entrou | `src/party.h`, `src/party.cpp` |
| UDP no Linux e no Windows, e as redes do PC | `src/udp.h`, `src/udp.cpp` |
| Rede ruim de propósito, para testar | `src/weather.h` |
| Boneco parado para testar visão e contorno (`--dummy`) | `src/dummy.h` |
| Dano dos golpes: alcance, parte atingida, ferimentos, e os bonecos de treino | `src/combat.h`. Quem é atingido: `Simulation::land` em `src/simulation.h`. Força de cada arma: `hits` em `src/items.cpp` |
| Planta em texto de cada andar (`--plan`) | `src/plantext.h` |
| Chunks, colisão, tiros (`trace`), consultas | `src/world.h` |
| Grade de 10 cm, tiles, chunks e medidas da casa | `src/grid.h` |
| Móveis, paredes, portas e janelas: catálogo e posicionamento | `src/build.h` |

### Como um quadro funciona
1. `main.cpp` chama `Menu::draw` ou `Room::frame`.
2. `Room::frame` lê a entrada e avança a simulação em passos fixos de 1/120 s (`dt`), guardando `previous` e `player` (`Room::advance`). Com amigos, `Session::before` e `after` ficam em volta de cada passo, e com um menu aberto só `Room::idle` roda.
3. A pose desenhada é interpolada entre os dois (`sample`). Campo novo de `Player` que apareça no desenho precisa entrar em `sample`, senão treme.
4. `Solids` guarda as faces de cada parede e móvel e refaz, em vários núcleos, só o que mudou (porta, cortina, recorte, lado da câmera). A lista inteira vai de uma vez para a placa de vídeo. A visão de quem ainda não foi visto também é dividida (`Jobs::each`).
5. Nos prédios, só o andar atual e os vizinhos têm imagens prontas (`Room::stream`). As dos outros são feitas em segundo plano (`bakeStorey`, `Jobs::later`) e enviadas à placa quando chegam (`Room::show`). As casas continuam com tudo pronto ao abrir.
6. O piso escreve profundidade exceto no vão da escada. Itens e máscara de visão ficam no plano do piso. Paredes, móveis e corpo usam profundidade, seguidos pelo vidro e pelos contornos. Com `Rich lighting` o pós-processamento ocorre antes da HUD.

### Convenções que causam erros se ignoradas
- Mundo em **metros**, no plano XZ. A câmera fica no canto +X +Z: +X vai para a direita e para baixo na tela, +Z para a esquerda e para baixo. Ângulo 0 aponta para +Z. WASD é girado para a tela (`Room::frame`); trajetos e a simulação usam os eixos do mundo.
- `src/build.h` e as cenas usam **centímetros inteiros, múltiplos de 10** (`grid::cm`). Móveis a partir do canto mínimo, `placeAngled` pelo centro, paredes pela linha do eixo.
- `Gait` (incluindo `feet`) usa **unidades do corpo**: metros divididos por `scale` do próprio personagem (`bodyScale` é só o padrão, de 1,75 m). Converta ao misturar com o mundo.
- Nos pares, o índice 0 (`feet[0]`, `Thigh`, `LeftHand`) é o lado **direito** do personagem, em x negativo. O 1 é o esquerdo.
- `Body` é compartilhado e não muda. O que é de cada personagem fica em `Avatar`.
- Os objetos são caixas com a altura real em metros (`rise`). A altura nas escadas segue o lance. `visual` em `src/props.cpp` identifica a paleta, o tipo de parede das aberturas ou o lance do corrimão.
- Um andar é uma região do mesmo plano (`World::levels`). Os três primeiros são os da casa (`Street`, `Cellar`, `Upstairs`). Um prédio usa `World::heights`, a altura em andares acima da rua, com `World::at`, `above` e `below`. Nunca some 1 ao número do andar.
- ID de objeto zero significa "nenhum". IDs removidos são reutilizados.
