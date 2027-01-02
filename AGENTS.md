# EndlessDead: guia para IAs

Este é o ponto de partida para qualquer IA (ou pessoa) que vá continuar o projeto. Leia este arquivo inteiro. Ele é curto de propósito: os detalhes ficam em `docs/`, e você só abre o que a tarefa toca (veja a seção 3). O `README.md` traz detalhes técnicos e fontes, para consulta. CLAUDE.md e GEMINI.md apenas apontam para cá. Ao mudar algo que este guia descreve, atualize-o no mesmo commit.

Escreva para os donos do projeto em **português do Brasil**, de forma simples. Código, nomes e comentários ficam em **inglês**. O jogo, as cenas e os comandos de teste também ficam em inglês.

## 1. O que é o jogo

Sobrevivência com zumbis, cooperativa (PvE), no espírito de Project Zomboid. A movimentação busca a fluidez de Hatred e Zomboid. Dois amigos desenvolvem juntos, quase tudo por meio de IAs.

- **Visual:** câmera ortográfica na diagonal, do canto +X +Z, 30° acima do chão, como no Project Zomboid. Paredes, móveis, personagem e zumbis (e, no futuro, veículos) em 3D low-poly; piso e névoa da visão no chão.
- **Interface:** estilo AMOLED, fundo preto puro, bordas finas cinza e uma cor de destaque escolhida pelo jogador (laranja por padrão).
- **Alvo:** PC antigo. Intel HD 4000, 2 núcleos, 4 GB de RAM, 60 FPS. Desempenho é prioridade em toda decisão.
- **Tecnologia:** C++17 simples, Raylib 5.5 (em `vendor/`), OpenGL 2.1 / GLSL 120, CMake. Sem outras dependências.

### O que já existe
Menu, configurações em seis abas, painel de desempenho com CPU, GPU, VRAM e RAM (F3), criação do personagem em Play (6 homens e 6 mulheres, com rosto, cabelo e roupa em textura, e um nome, guardados para a próxima vez), seleção de mapas em seguida (Empty Tiles com todas as armas brancas no chão, três bonecos de treino, a coluna, armário e itens originais, House com quintal e porão, Random House com casas de um ou dois andares, às vezes com porão, geradas por semente, Buildings com prédios de 30 a 40 andares gerados por semente em quatro tipos, comercial, residencial, governo e em construção, com escadas de incêndio, elevadores e garagens, Zombie Room com um zumbi por vez para bater, que vem sozinho ou quando o jogador aperta Z, ou uma casa com zumbis em todos os andares, que vagam, veem, ouvem, procuram, contornam paredes, forçam portas e usam a escada, e Showroom com o catálogo completo), cinco golpes de finalização num zumbi atordoado e quase morto (F, com W, A, D ou S), sangue que voa, mancha chão, paredes, roupas e deixa pegadas, inventário rápido em dois painéis no topo e janela completa, com peso, volume, recipientes e barra rápida, tela de saúde (barras de status e efeitos, ainda sem regras, esqueleto, órgãos, lista de ferimentos, itens de tratamento) com miniatura sempre visível e duas janelinhas na tela (barras e efeitos, escolhidas por olhinhos), habilidades (34, com níveis, XP e multiplicadores, ainda sem efeito), personagens animados com modelos em GLB (um padrão e uma mulher de exemplo), correr, sprint, agachar, mancar, gestos, 26 armas de duas mãos e 7 de uma mão (facas, facão, martelo, porrete curto, chave de fenda e picador de gelo, as duas últimas só furam) com modelo 3D na mão e no chão, modelo 3D no chão para todos os outros itens, uma arma em cada mão, golpes que ferem e bonecos de treino no Showroom, três socos e dois chutes com as mãos vazias, um zumbi que anda até você, agarra e tenta morder (Espaço, várias vezes, para se soltar; até três seguram ao mesmo tempo, e eles cercam em vez de se atravessar), fica atordoado, cambaleia e cai com o corpo solto (oito aparências, no mapa Zombie Room), mordida que fere e infecta, tela que adoece com a infecção até a morte, zumbis que comem o corpo e tela de morte com nova tentativa, colisão, campo de visão com sombra e memória, recorte de objetos, bolha do personagem, sons gravados de verdade (passos por piso, portas, móveis, itens, golpes, máquinas, ambiente de cada lugar, chuva após trovões, barulhos de terror próximos e distantes, dor e mastigação e música no menu, eco conforme o tamanho e os móveis de cada cômodo, com doze volumes), voz própria para cada personagem e para os zumbis, até 10 amigos no mesmo mapa pela rede de casa ou por uma VPN, sem servidor (Play with friends), grade em chunks, catálogo de móveis e indicadores de desempenho.

### O que ainda NÃO existe
Cura ou remédio para a infecção, faca ou empurrão para se soltar mais rápido, zumbis nos outros mapas, zumbi que quebra janela, uso dos itens (comer, curar, atirar, fabricar), armas de fogo (a espingarda só tem a pose), os itens que não são arma na mão (só o que está em `weaponModels` aparece), fôlego, sangramento do jogador e tratamento dos ferimentos, regras das barras de status (a tela existe, e só a infecção muda duas delas), efeito do peso no movimento, itens visíveis no corpo (fora a arma nas mãos), salvamento de partida, mundo aberto procedural, animação de rastejar, efeito dos níveis de habilidade, leitura de livros, escolha de talentos, troca das outras teclas (só as dos inventários, da saúde e das habilidades mudam) e níveis de qualidade gráfica.

### Visão futura (não é autorização para fazer agora)
Mundo infinito em chunks, LOD, veículos, roupas e armas no personagem, modos de jogo e persistência. Faça só o que for pedido. Não amplie uma tarefa por causa desta lista.

## 2. Compilar, testar e jogar

```sh
bash scripts/testar.sh     # compila em build/ e roda os testes. Mostra só erros e uma linha final (VERBOSE=1 mostra tudo).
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
| `check_body` | malha fechada, guarda de boxe, mãos fora do quadril, empunhaduras, modelos das armas e seus golpes, modelo de cada item, cabeça no mouse, queda dos mortos (sem atravessar piso ou parede, sem ficar sentado, igual em qualquer taxa de quadros), os cinco golpes de finalização entre pessoas e zumbis de alturas diferentes (`check_body finishers` roda só eles), leitura dos GLB, `characters.txt` e ossos ligados em qualquer movimento, em todo modelo listado e em corpos de outras proporções |
| `check_world`, `check_build`, `check_angles` | grade, posicionamento, objetos girados |
| `check_simulation` | cenas, portas, janelas, escadas nos três andares, acesso aos recipientes da casa e das casas geradas, regras das plantas (janelas por cômodo, vãos, largura dos corredores), erros de cena, trajetos, 50 passeios ao acaso sem atravessar nada, atributos mudando no meio deles, posturas, ações, mancar, armas nas mãos vindas do inventário, socos, chutes, zumbis, golpes de finalização, agarrão, mordida, infecção e morte |
| `check_buildings` (`tests/buildings.cpp`) | prédios gerados dos quatro tipos: número de andares, uso de cada um, janelas, acesso a toda porta, recipiente e cortina, e um corpo que sobe e desce por escadas, rampas e elevadores com o código do jogo |
| `check_jobs` (`tests/jobs.cpp`) | divisão do trabalho entre núcleos, tarefas em segundo plano e resultado igual com qualquer número deles |
| `check_items` | peso, volume, comprimento, pilhas, atalhos, tempos e 60 sequências de ordens ao acaso sem sumir nem duplicar item |
| `check_health` | nomes únicos, lado certo de cada osso, ferimentos, vida e níveis dos efeitos |
| `check_skills` | tabela, XP por nível, multiplicadores e o que dá XP ao se mover |
| `check_sounds` (`tests/sounds.cpp`) | toda gravação lida e audível, som para todo item, piso e móvel, mistura sem estourar, pausa, ambiente de cada lugar, passos no ritmo das pernas, golpes, duração do eco, porta aberta para a rua, golpe em cada material, nenhuma música no jogo |
| `check_updater` | hash Git dos arquivos usado pela atualização |
| `check_net` (`tests/net.cpp`) | partidas inteiras entre até 10 computadores de mentira, com atraso e perda: quem entra e sai, portas, itens, elevador, zumbi que agarra, golpes, morte, troca de mapa, pacotes errados, e uma vez com os sockets de verdade |
| `check_hwstats` | leituras de CPU, GPU e RAM dentro dos limites |
| `check_vision` (opcional, precisa de tela) | pixels da visão, memória, recorte, bolha e recarga de shaders |
| `bench_grid` (opcional) | desempenho da grade |
| `bench_frame` (opcional, precisa de tela) | tempo de cada quadro num mapa, também trocando de andar, com o número de núcleos pedido |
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

Trajeto é uma lista de trechos `TIME KEYS AIM[@METERS] [run] [sprint] [guard] [crouch] [wave] [swing] [jab] [cross] [hook] [frontkick] [lowkick] [bodyslam] [headjob] [hammerspin] [disembowel] [suplex] [use]`, separados por `;` ou linha: `1.5s sd 200 run`. `onehand`, `otherhand`, `twoweapons`, `bothhands` e `longgun` põem os braços como se segurassem uma arma. `--hold fire_axe` começa com o item na mão, `--offhand machete` põe outro na mão esquerda, e `guard swing` bate. `jab`, `cross`, `hook`, `frontkick` e `lowkick` são os socos e chutes, `bodyslam`, `headjob`, `hammerspin`, `disembowel` e `suplex` são os golpes de finalização (só com um zumbi atordoado e quase morto por perto), e `call` chama um zumbi na cena `zombie_call`. `200@1.5` olha para um ponto a 1,5 m, e sem `@` o ponto é distante. `-` é nenhuma tecla, e tempo sem `s` conta passos de 1/120 s. Para reproduzir um defeito, a pessoa joga com `--record rota.txt`, e a IA repete com `--route rota.txt`.

Nos inventários (`--screen panels`, `inventory`, `health` ou `skills`), `--mouse` move e clica um mouse de mentira, em pixels da foto, e o fim da execução lista onde cada item ficou:
```sh
scripts/foto.sh build-64/i.png --screen inventory --pos -3.4,-1.4 --aim 180 --option hud_size=2 --mouse "0.1s 850,366; 0.1s 850,366 left; 0.3s 310,324 left; 0.1s 310,324; 2s 500,540"
```

Para os golpes de finalização: `--weak 44` faz os zumbis começarem com 44% da vida, então um soco já os deixa prontos. `--tame` faz os zumbis só andarem, sem agarrar: use nas fotos e testes de outra coisa. `--infected 0.6` começa com 60% da infecção. Num trajeto, soltar-se é repetir `0.1s - 90 frontkick; 0.1s - 90`. Para ver ferimentos: `--wound "Left femur=0.8"`, repetível, com os nomes de `src/health.cpp`. Para ver efeitos: `--effect Hunger=30`, repetível, com os nomes de `src/condition.h`. Para a temperatura de uma região: `--temperature "Right hand=30"`, com os nomes de `src/regions.h`. Para o nível de uma habilidade: `--skill "Carpentry=3.5"`, com os nomes de `src/skills.h`. A cena `tests/cenas/protegido.txt` tem o corpo quase todo coberto.

Nos prédios, `--scene building:commercial:42` abre um tipo e uma semente (`residential`, `government`, `construction`), `--storey 12` começa nesse andar, em frente aos elevadores (negativos são as garagens, e o último é a cobertura), e `--reveal` mostra o andar inteiro de uma vez, com `--zoom` a partir de 10. Num trajeto, `lift 12` é apertar o botão 12 dentro do elevador.
```sh
scripts/foto.sh build-64/p.png --scene building:residential:3 --storey 8 --reveal --zoom 24 --size 1600x900
```

### Simular sem janela
```sh
./build-64/EndlessDead --simulate --scene debug --seed 7 --time 600
```
Escreve posição, velocidade e apoio dos pés a cada meio segundo e para com erro se o personagem sair da sala, entrar num objeto ou passar da velocidade máxima. A mesma semente repete tudo.

### Ajustar com o jogo aberto
`./build-64/EndlessDead --dev . --screen game` relê `src/look.def`, `src/shaders/`, a cena, `characters.txt` e os modelos sempre que são salvos. Se houver erro, avisa no terminal e mantém o anterior. Compile no fim: a versão dos jogadores leva números e shaders embutidos.

## 3. Onde estão os detalhes (abra só o que a tarefa toca)

| Arquivo | Quando abrir |
|---|---|
| `docs/mapa.md` | para achar o arquivo de um assunto, como um quadro é desenhado e as convenções de unidades e eixos (leia as convenções antes de mexer em posição, pé ou osso) |
| `docs/decisoes.md` | **antes de mudar qualquer comportamento já existente**: o que os donos pediram e não deve ser desfeito |
| `docs/receitas.md` | passo a passo para móvel, parede, item, roupa, opção, HUD, planta de casa, shader, saúde, habilidades |
| `docs/personagens.md` | personagens, traits, animações e o que falta neles |
| `docs/sons.md` | antes de mexer em qualquer som: regras dos donos, fontes permitidas e como acrescentar |
| `docs/limites.md` | limitações conhecidas e próximos passos |

Ao mudar algo descrito num desses arquivos, atualize-o no mesmo commit. Arquivo novo em `src/` ganha uma linha em `docs/mapa.md` (o `check_simulation` confere).

### Gastar menos tokens
- Procure com `grep` em `docs/` e `src/` em vez de ler arquivos inteiros. Em arquivo grande (`inventory.cpp`, `house_rooms.cpp`), leia só o trecho. Para as casas geradas, `src/house.h` lista todas as funções.
- Para conferir uma planta, use texto, não foto: `./build/EndlessDead --plan --scene random:42` (ou `house`, ou um arquivo) desenha cada andar com um caractere por 50 cm e uma legenda dos móveis. Junte `--pos X,Z` para marcar outro ponto com `@`.
- Para conferir as regras de uma casa gerada: `./build/check_simulation houses 42 42` (uma semente) ou `houses 1 200`. Em caso de falha ele diz a regra, o cômodo e a posição.
- Para os prédios, leia o topo de `src/tower.h`. Para conferir as regras: `./build/check_buildings commercial 42 42` (tipo e sementes). `./build/EndlessDead --plan --scene building:commercial:42 --storey 7` desenha um andar em texto.
- Rode só o teste que importa enquanto trabalha (`cmake --build build --target check_simulation && ./build/check_simulation plans`) e o `scripts/testar.sh` completo no fim.
- Foto só para o que é visual de fato, e prefira `fotos.sh`, que diz quais mudaram. Para só conferir se algo aparece, use `--size 640x360`: a imagem custa cerca de um quarto dos tokens.
- Com o `ccache` instalado, a compilação reaproveita o que não mudou (o CMake o usa sozinho).

## 4. Regras de código

- Solução mais simples que resolva. Structs, funções e vetores. Sem herança profunda, templates complicados, ECS ou abstração sem uso.
- Arquivos pequenos, um assunto por arquivo, mudanças localizadas. Siga o estilo do arquivo (4 espaços, cerca de 110 colunas).
- Nada de alocação por quadro, estado global mutável ou consulta ao mundo inteiro. Use `world.visit` com uma área.
- Simulação (`stats.h`, `stance.h`, `hold.h`, `finish.h`, `motion.h`, `gait.h`, `world.h`, `build.h`, `items`, `carrier`, `health`, `skills.h`) não inclui Raylib nem lê entrada. Isso permite testar sem janela e, depois, rodar num servidor.
- Aleatório ou procedural sempre com semente fixa.
- Trabalho pesado e divisível vai para `Jobs` (`src/jobs.h`): `each` divide um laço entre os núcleos, `later` faz em segundo plano. Cada parte escreve só no que é seu, OpenGL fica na thread principal e o resultado não pode depender do número de núcleos (confira com `--threads 1`). Não crie `std::thread` por conta própria. Laço pequeno, de menos de 0,1 ms, fica como está: dividir custa mais do que ganha.
- Dependência nova só com aprovação. Não edite `vendor/`.
- Não use função direto como índice de uma escolha entre listas (`(a ? b : c)[std::min(x, 3)]`): o g++ 12 do container gera código errado. Guarde o índice antes.
- Otimize com medição, não por palpite. Comentários explicam o porquê.
- Nunca escreva laranja fixo: use a cor de destaque (`c.accent`, `accentOf(options)`). Toda HUD segue os 3 tamanhos (Small, Normal, Large). Não mostre opção que não faz nada. Detalhes em `docs/receitas.md`.
- Algo visual novo ganha uma linha em `tests/fotos.txt`.

## 5. Trabalhando em dupla com IAs

1. `git pull` antes de começar.
2. Um assunto por ramo e commits pequenos com mensagem clara.
3. Rode `bash scripts/testar.sh` antes de enviar e olhe o jogo se a mudança for visual.
4. Nunca use `git push --force` na `main` nem apague trabalho do outro.
5. Diga com clareza o que foi testado e o que não foi.
6. Não envie `settings.ini`, pastas `build*`, senhas ou dados pessoais.

Antes de um pedido grande ou ambíguo, confirme com a pessoa o que ela quer ver no jogo.

