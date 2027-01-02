# EndlessDead

Vai desenvolver, com ou sem IA? Comece por [AGENTS.md](AGENTS.md), que é curto e aponta para os detalhes em `docs/`.

No Linux, execute ./Jogar.sh ou abra bin/EndlessDead64. Em Linux x86 de 32 bits, use bin/EndlessDead32. No Windows de 64 bits, abra bin/EndlessDead64.exe (testado no Windows 11 em máquina virtual, menu e atualização). Ao copiar o jogo, leve junto a pasta bin/assets. A pasta do executável deve permitir gravar settings.ini. Remover esse arquivo restaura os padrões.

O jogo e os comandos de teste estão em inglês. Para adaptar cenas ou trajetos antigos, consulte `assets/debug.txt`, `assets/characters.txt`, `modelos/conferir.txt` e `--help`.

Abra **Play**, escolha uma das seis pessoas de **Male** ou de **Female** (Tab troca de grupo, as setas escolhem, arrastar o corpo o gira), escreva o nome do personagem e use **Choose map** ou Enter. A escolha fica em `character.ini`, ao lado do executável, e volta na próxima vez. Depois, escolha um mapa com o mouse ou com as setas e Enter.

- **Empty Tiles** mantém a sala de testes original com a coluna, o armário e os itens.
- **House** começa no caminho do jardim, em frente à porta. Explore a cozinha e a sala de jantar, o quarto, o banheiro e o jardim. No canto da sala, a escada leva à lavanderia, à oficina e à despensa no porão. Use **E** perto de uma porta para abrir ou fechar. Afaste-se do vão para fechar. Para subir ou descer, caminhe entre os corrimãos. Você pode parar e voltar no meio da escada. O vidro impede a passagem e o alcance das mãos.
- **Random House** cria outra casa a cada escolha, com um ou dois andares e às vezes um porão. São 25 plantas, espelhadas e giradas, com medidas, janelas, móveis, acabamentos e itens que variam. A sala é o centro da casa e pode se abrir para a cozinha ou a sala de jantar por um vão largo com moldura. Use **Resume House** para continuar na casa atual depois de voltar ao menu. Anote a semente mostrada ali para recriar a casa inicial com `./bin/EndlessDead64 --scene random:42`, substituindo 42 pela semente desejada. Cada quarto tem guarda-roupa e cada banheiro tem pia. As bancadas de cozinha recebem armários superiores onde as janelas permitem. Os sofás deixam passagem dos dois lados. Cozinhas em L têm peças de canto e banheiros maiores podem ter box de vidro e bancadas extras. As bancadas próximas à pia ficam alinhadas. O gerador também confere o caminho até a banheira, o box e a privada. A luz da cozinha ilumina também os cantos em L e o revestimento entre a bancada e os armários superiores. O gerador tenta encaixar a pia e a bancada do banheiro juntas antes de usar paredes separadas. As paredes atrás do personagem permanecem inteiras ao se aproximar das quinas.
- **Buildings** abre outro menu com quatro tipos de prédio, todos com 30 a 40 andares, diferentes a cada escolha. **Commercial** tem escritórios de empresas diferentes em cada andar, refeitório e diretoria. **Residential** tem apartamentos de tamanhos variados, academia, salão de festas e coberturas. **Government** tem atendimento ao público, repartições, tribunal, arquivo e polícia. **Under Construction** fica menos pronto a cada andar, até sobrar só laje e ferragem no alto. Os três primeiros têm recepção, garagem em dois andares com rampas, um andar técnico com subestação de luz, gerador, bombas e manutenção, casa de máquinas e cobertura. Duas escadas de incêndio ligam todos os andares. Perto de um elevador, **E** o chama. Dentro dele, clique no andar desejado. O número do andar aparece na tela ao chegar. **Showroom**, no mesmo menu, mostra todas as peças criadas para os prédios. Para repetir um prédio, use `./bin/EndlessDead64 --scene building:commercial:42`, trocando o tipo (`residential`, `government`, `construction`) e a semente.
- **Zombie Room** é a sala para bater em zumbis. **One After Another** manda outro sozinho, 5 segundos depois de um morrer. Em **When You Call** a sala começa vazia e cada **Z** chama um zumbi, até quatro ao mesmo tempo. **In a House** abre uma casa gerada com zumbis vagando em todos os andares. Eles veem e ouvem você: ande agachado (**C**), feche as portas e se esconda atrás dos móveis. Se o perderem de vista, procuram um pouco e desistem. Porta fechada só os atrasa, e eles sobem e descem escadas atrás de você.
- **Showroom** é uma sala de testes de 34 × 36 m. À frente do personagem estão oito cômodas iguais, da madeira mais clara à mais escura. Atrás ficam duas fileiras com 16 amostras de piso e uma escala de cinza de 0 a 240. Os móveis ficam nas laterais, agrupados por uso. Siga pelo corredor central até a porta do fundo. De um lado estão os guarda-roupas de 4 e 6 portas, as prateleiras, os sofás de 2 e 4 lugares e as mesas oval de centro e quadrada de canto. Do outro ficam a geladeira de duas portas, o fogão de seis bocas, a lava-louças e as bancadas com armários aéreos. Esses modelos estão disponíveis para montar mapas, sem alterar a distribuição dos móveis nas casas aleatórias. Na ala do banheiro, compare a pia dupla, a bancada livre, a pia de coluna e a lavadora de porta circular. A lavadora de roupas (55 litros), as duas lixeiras e os fogões de quatro e seis bocas permitem retirar e guardar itens. Cada casa combina as lixeiras, geladeiras, fogões, lava-louças, lavadoras de roupa e aquecedores em um dos cinco tons neutros, do cinza bem escuro ao branco. Ande até uma amostra para ver o nome na legenda. O cenário inteiro fica visível para facilitar a comparação. O carpete que cobre o Showroom mantém o cinza original. Nas casas aleatórias, esse carpete pode aparecer nas salas, nos corredores e nos quartos, com uma das 15 cores por casa. Cada casa usa uma única cor de cortina entre creme, vermelho, azul, verde e ocre. Acesse por **Play → Showroom** ou com `./build/EndlessDead --scene showroom`.

## Jogar com amigos

Até 10 pessoas no mesmo mapa, com o mesmo jogo em todos os computadores (**a versão precisa ser igual**). Não existe servidor: os computadores conversam direto, então vocês precisam estar na **mesma rede de casa** ou na **mesma VPN** (Radmin, ZeroTier, Elo e parecidas).

1. **Quem abre:** **Play with friends**, escolha o personagem, **Choose the map** e um mapa. A partida já começa aberta. **Esc** mostra o endereço deste computador, quem está dentro e o botão para tirar alguém.
2. **Quem entra:** **Play with friends**, escolha o personagem e clique na partida que aparecer em **Games on your networks**. Se ela não aparecer, digite o endereço que o amigo vê no **Esc** dele e use **Join**.

Só quem abre precisa da porta **UDP 27777** liberada no firewall. No Windows, aceite o aviso do firewall na primeira vez (no Windows 10, marque as duas caixas, de rede privada e de rede pública). No Linux com firewalld: `sudo firewall-cmd --add-port=27777/udp` (com `--permanent` para sempre).

Cada um tem os próprios itens, vida e infecção. Os zumbis vão atrás de quem estiver mais perto, e quem está sendo agarrado aparece em vermelho com **needs help!**: bater no zumbi solta o amigo. Os golpes não machucam amigos. Quem morre volta com Enter, e o mundo continua. O jogo não pausa no menu nem com a janela em segundo plano. Se quem abriu sair, a partida acaba para todos. Quem sai deixa os itens no chão.

Em **House** e **Random House**, pressione **F** perto do interruptor, do lado de dentro da entrada do cômodo. A luz de teto começa apagada e funciona nos dois modos gráficos. O indicador laranja brilha mais forte com a luz apagada. A placa fica na parede ao lado da porta e permanece na altura da mão quando a parede abaixa. O Showroom começa iluminado.

As casas podem misturar janelas tradicionais e guilhotinas menores, com duas folhas sobrepostas. Todas as janelas da casa usam uma das dez tonalidades de pedra natural no peitoril, atrás das cortinas.

Em **House** e **Random House**, aproxime-se de uma janela por dentro e pressione **E** para fechar ou abrir as cortinas. Elas começam abertas. Quando fechadas, bloqueiam a visão nos dois sentidos. O que você já explorou continua na memória do mapa. A iluminação ambiente pré-calculada permanece a mesma.

Cada casa usa um tom natural de madeira para portas e móveis, com batentes e rodapés mais escuros. Quartos e banheiros têm tapetes. A louça é de porcelana branca e os espelhos têm acabamento azul. O gerador reserva espaço para alcançar as cortinas. As sementes da versão 0.4 geram outras casas na 0.5.

Em **Settings > Video**, marque **Rich lighting** para ativar a luz das janelas, dos abajures, reflexos de materiais e brilho suave. A opção vem desligada para poupar processamento. O piso texturizado e as variações de móveis funcionam nos dois modos.

A câmera olha na diagonal, do canto sudeste, 30° acima do chão. W anda para o alto da tela, S para baixo, A e D para os lados. O jogo abre trechos de parede perto de você no lado do cômodo voltado para a câmera. Paredes e móveis que escondem seu personagem também abrem. Girar a mira não altera o recorte.

Tudo segue uma grade de 10 cm (`src/grid.h`), com tiles de piso de 50 cm e chunks de 16 m. O pé-direito mede 2,70 m, as paredes internas 15 cm e as externas 20 cm. As portas têm 80 × 210 cm, num vão de 100 cm com dois batentes de 10 cm. As janelas têm peitoril a 90 cm e verga a 2,10 m. Camas, sofás, bancadas e armários usam medidas comuns de mercado.

Cada andar lembra o que você já viu. Você leva seus itens ao mudar de andar. Voltar ao menu e escolher o mesmo mapa fixo retoma a partida. Trocar de mapa ou sair do jogo descarta a partida atual.

Use **WASD** para se mover, **Shift** para correr, **Alt esquerdo** para o sprint e o **mouse** para girar em torno do tronco. A roda ajusta o zoom. Segurar o **botão direito** põe em postura de combate: guarda alta, corpo voltado para o mouse, passo mais lento, sem correr nem dar sprint. Com uma arma equipada, de uma ou de duas mãos, o **botão esquerdo** nessa postura bate, e com **Shift** o personagem corre e bate sem parar. Com o Alt, não. **Shift + número** da barra rápida põe a arma na outra mão: com uma em cada mão, os golpes alternam e são mais rápidos. O golpe fere quem está à frente, dentro do alcance da arma e sem parede no meio. Com as mãos vazias, o botão esquerdo dá socos em sequência. **Espaço** chuta de frente e **Shift + Espaço** chuta as pernas. Com o zumbi tonto e quase sem vida, a tela mostra cinco golpes de finalização: **F** o levanta de cabeça para baixo e o crava no chão, **A + F** arranca a cabeça, **D + F** o gira pelos pés e o solta (precisa de espaço em volta, e mata quem estiver perto), **S + F** arranca as tripas e **W + F** o agarra pela cintura e o joga para trás num suplex. O suplex também precisa de espaço livre. O sangue fica no chão, nas paredes e nas roupas. No mapa **Zombie Room** um zumbi vem até você, um de cada vez. Perto, ele geme, recua e se joga em você: bata nele ou dê um passo para trás nessa hora. Se ele agarrar, aperte **Espaço** muitas vezes para se soltar antes da mordida. **Toda mordida infecta:** a tela vai adoecendo, o personagem tosse e perde o fôlego, e uns 4 minutos depois ele morre. Morto, **Enter** começa de novo. No **Showroom**, ao lado das armas, três bonecos de treino mostram a vida ao serem atingidos, caem e se levantam inteiros depois de 4 segundos. **C** agacha, **G** acena, **E** usa portas, cortinas e elevadores e **P** troca de personagem, para teste. Os **painéis no topo** da tela mostram seus itens e o que há em volta, **I** os esconde, **Tab** abre o inventário completo e **1 a 9 e 0** usam a barra rápida. **Esc** fecha o inventário ou volta ao menu. Para fechar, escolha **Quit** ou use **Alt+F4**. Na tela inicial, as setas e Enter também funcionam.

O campo de visão horizontal tem 190° e parte da posição dos olhos projetada no piso. Em repouso, uma meia-volta de 180° termina em cerca de 0,50 s, incluindo o reposicionamento dos pés.

Na passada lateral, o pé da frente abre espaço e o outro se aproxima, a 1,50 m/s (`Stats::side`), com um voo curto entre os apoios. O ritmo lateral preferido é de 0,58 m/s ([Handford e Srinivasan, 2014](https://doi.org/10.1098/rsbl.2013.1006)), o voo surge perto de 1 m/s ([estudo de 2013](https://doi.org/10.1016/j.jelekin.2013.08.005)) e atletas sustentam de 1,6 a 2,0 m/s ([estudo de 2024](https://doi.org/10.52082/jssm.2024.418)). O jogo usa um valor alto para favorecer o combate. De costas, a velocidade é a da caminhada, 1,85 m/s, perto da transição para a corrida de costas ([estudo de 2003](https://doi.org/10.1007/s00421-003-0890-7)). As curvas em `swingKey` usam nove quadros-chave por balanço, interpolados a 120 Hz. Os pontos de apoio ficam no espaço do mundo.

A caminhada usa cerca de 140 passos por minuto, a corrida, 180, o sprint, cerca de 220, e agachado, 95, com passos longos e o pé quase plano. O pé toca o chão pelo calcanhar, apoia a sola e se solta pela ponta, com os dedos dobrados. O pé apoiado não desliza. Nas diagonais, a pelve e as pernas viram para o trajeto (`hipTurn`) e o peito mantém a mira. No balanço, o tornozelo segue trajetórias medidas em pessoas, nos quadros-chave de `animate`: caminhada a cerca de 1,8 m/s ([Fukuchi, 2018](https://doi.org/10.6084/m9.figshare.5722711)) e corrida a 4,5 m/s ([Fukuchi, 2017](https://doi.org/10.6084/m9.figshare.4543435)). A aceleração muda aos poucos, em vez de surgir em um só quadro, e fica em `Player::step`.

O corpo tem peso (`Player::carryWeight`): molas simples inclinam o tronco para a frente na arrancada e para trás na freada, dobram os joelhos, e deixam os braços soltos para trás num giro. Parado, o apoio passa devagar de uma perna para a outra (`ease`), e depois de correr a respiração fica funda e rápida (`effort`). É só visual: velocidade, colisão e controle não mudam.

Com Shift e uma direção de WASD, o corpo e o campo de visão seguem o teclado. Só a cabeça continua voltada para o mouse. Ao soltar Shift ou parar de indicar uma direção, o mouse volta a controlar o olhar. Na corrida, mudanças de até 45° mantêm a velocidade (`carry`, em `Player::step`). Nas maiores, o personagem freia e acelera conforme se alinha ao destino. A velocidade máxima é de 4,60 m/s em qualquer direção, inclusive nas diagonais. O ajuste fica em `Player::step`.

Segurar o Alt esquerdo dá o sprint, a 6,05 m/s. A proporção vem dos arquivos de movimento do Project Zomboid instalado: por ciclo de 0,667 s, a corrida avança 2,094 unidades e o sprint, 2,756, ou 1,32 vez. As velocidades são do personagem (`Stats`), e `Pace` diz só o que foi pedido: andar, correr ou sprint.

O jogo abre em tela cheia sempre que é iniciado, mesmo depois de usar o modo janela. Para mudar isso, desmarque **Sempre abrir o jogo em tela cheia** na aba Vídeo.

## Inventário

São dois, com os mesmos itens: os painéis do topo, para o dia a dia, e a janela completa.

### Equipamento e mãos

Acima do retrato há duas abas: o corpo com os quadrados, e "Equipados", a lista de tudo o que está vestido e nas mãos. Os quadrados têm proteções separadas (ombreiras, braçais, cotoveleiras, antebraços, coxais, joelheiras, caneleiras, virilha e pescoço), inspiradas nas armaduras anti-tumulto ([Praetorian](https://www.defense-technology.com/?p=2595), [Damascus](https://danasafetysupply.com/products/15482/view)), além de balaclava, óculos de proteção, ouvidos, porta-carregadores no colete, lanterna e coldre no cinto, bolsa de peito e bornais. Há bornal direito e esquerdo, pochete frontal e traseira, duas armas grandes nas costas mais uma no peito, e no cinto uma arma branca e um coldre de cada lado, que sacam bem mais rápido. Lugares que dependem de outra peça só aparecem com ela: a visão noturna só com um capacete que tenha encaixe, as armas do cinto só com um cinto. A espingarda, o machado e o taco usam as duas mãos. Com algo na mão secundária (Shift + número, ou o menu do item), passam a ser usados com uma mão só. O efeito disso no combate ainda não existe.

A barra rápida tem 10 atalhos (1 a 9 e 0). Ela não segura nada: o item fica onde você o guardou, e isso define quanto demora para sacá-lo. Do coldre ou da bandoleira é quase na hora, das costas demora mais, da mochila mais ainda. Arraste o item até um número, ou use "Barra rápida" no menu do botão direito. Em Configurações > HUD > "Barra rápida na tela" dá para mudar o tamanho e a opacidade da barra de baixo, esconder os atalhos vazios ou números específicos. As teclas continuam funcionando. Cada proteção rígida conta só nas regiões dela, as mesmas dos mapas de proteção balística e anticorte da aba Saúde.

### Painéis do topo

A primeira aba de cada painel é "Tudo": tudo o que você tem, e tudo ao alcance. Os móveis ao alcance ficam contornados na cor do tema, e clicar num deles no jogo o abre no painel (menos segurando o botão direito).

Cada painel tem uma caixa "Procurar" no título (nome ou categoria, sem acento) e colunas kg e L: clicar no título de uma coluna ordena por ela, e de novo inverte. O nome do recipiente fica sempre à esquerda, e a caixa usa o espaço que sobra (no mínimo duas palavras). Cabem 32 letras: o texto corre para acompanhar o cursor, que anda com as setas, Home, End ou um clique.

Seguem o funcionamento dos painéis do Project Zomboid, com desenhos próprios. O da esquerda é seu, o da direita é o que está em volta. Fora de uso, só o título aparece: passe o mouse nele para abrir. Fecha 2 segundos depois de o mouse sair, ou na hora ao clicar fora ou entrar em postura de combate.

| Ação | Como |
|---|---|
| Trocar de recipiente | ícones ao lado da lista, ou a roda sobre eles, ou Ctrl+roda na lista. Virar-se para um móvel, ou clicar nele, também o escolhe |
| Mover | arrastar para o outro painel, para um ícone, para a barra rápida ou para fora (chão). Fica vermelho, com o motivo, se não couber |
| Pegar rápido | clique duplo, ou o botão que aparece na coluna Categoria |
| Usar o que é seu | clique duplo veste, tira, segura ou guarda |
| Abrir um grupo igual | clicar na seta ou no ícone. Cada unidade pode ser movida só |
| Selecionar vários | Ctrl+clique, Shift+clique ou puxar uma caixa a partir da coluna Categoria |
| Tudo de uma vez | botões embaixo: pegar ou transferir tudo, só o mesmo tipo, ou mover para o chão |
| Ordenar | clicar em Item ou Categoria. O filtro ao lado ordena por peso |
| Manter aberto, mover, redimensionar | alfinete, barra do título e borda de baixo. Fica salvo |
| Esconder | X de cada painel. **I** esconde ou mostra os dois |

O botão do boneco reúne o que está no corpo, nas mãos e nos bolsos. Bolsas e mochilas têm botão próprio. Favoritos, roupas e atalhos não vão com "Transferir tudo".

### Janela completa

**Tab** abre e fecha (a tecla muda em Settings, Controls). A janela tem três colunas: o seu personagem com o que veste e a barra rápida, o que há em cada recipiente que você carrega e o que está ao alcance (móveis a 1,1 m, chão a 1,5 m). Dá para andar com ela aberta.

As **abas com ícones** em cima da sua lista escolhem o que ela mostra: tudo, só o seu inventário (o que está vestido, nas mãos e nos bolsos) ou só uma das bolsas equipadas, como mochila, pochete e cinto. A lista do que está perto tem as mesmas abas: tudo ao alcance, só o chão, cada móvel e cada bolsa no chão. O móvel da aba aparece contornado no cenário. Se as abas não couberem, role com a roda do mouse em cima delas ou use as setas. **Pegar tudo** pega o que a aba aberta mostra.

| Ação | Como |
|---|---|
| Mover | arrastar. O aviso fica vermelho, com o motivo, se não couber |
| Guardar numa bolsa | soltar o item na aba dela |
| Selecionar vários | Ctrl+clique, e arrastar qualquer um deles |
| Minimizar um recipiente | um clique no título |
| Passar para o outro lado | Shift+clique ou clique duplo |
| Escolher quantos levar de uma pilha | a setinha ao lado do item mostra as unidades. Clique escolhe uma, Ctrl+clique soma, Shift+clique escolhe até ali. Arrastar leva só as escolhidas, e clique duplo passa uma |
| Mover metade da pilha | soltar segurando Shift, ou botão direito |
| Vestir, segurar, largar, favoritar | botão direito, ou arrastar até o lugar |
| Girar o personagem | arrastar sobre ele, a roda do mouse, ou as setas ao lado dos pés. Clique duplo volta para a frente |
| Ver as camadas de uma parte do corpo | parar o mouse no quadrado dela: capacete, visão noturna e touca, calça e calça de baixo, cinto e sobrecinto |
| Criar atalho | arrastar até a barra rápida, ou apertar 1 a 5 com o mouse no item. Botão direito tira |
| Largar no chão | arrastar para fora da janela |
| Ordenar | clicar em Nome, Qtd, kg ou L. Outro clique volta à ordem por tipo |
| Mover e redimensionar a janela | pela barra do título e pelo canto inferior direito. Fica salvo |

Cada quadrado em volta do personagem mostra o item principal daquela parte, e os outros vestidos ali aparecem pequenos ao lado. São 24 lugares em 12 quadrados, mas a maioria ainda não tem roupa para usar. O retrato é refeito só quando algo é vestido, tirado ou ele gira, então não pesa no jogo. As roupas ainda não aparecem nele, porque não têm modelo 3D.

Cada item tem peso, volume e comprimento. O corpo leva até 45 kg ao todo. Cada recipiente tem litros e uma abertura: a espingarda, de 115 cm, não entra na mochila, e vai no ombro ou nas mãos. Uma mochila dentro de outra ocupa o próprio volume mais o do conteúdo. Mover leva de cerca de 0,4 s a 4 s: a conta, com peso, volume, comprimento e acesso ao recipiente, fica em `Carrier::seconds`. Afastar-se ou apertar Esc cancela. Ainda não há uso dos itens, e o peso ainda não muda o movimento.

## Saúde

Na tela de saúde, o olhinho ao lado de cada barra e no canto de cada quadrado de efeito escolhe o que aparece nas duas janelinhas do jogo (barras finas sem nome, que aparece só com o mouse em cima, e efeitos; as duas movem, fixam e abrem a saúde com um clique). "Na tela, só as caídas" mostra só as barras que perderam a primeira secção. Em Configurações, HUD, dá para desligar cada janelinha (corpo, barras, efeitos) e mudar a opacidade do fundo e do desenho de cada uma. Rolando a aba para baixo, cada status pode ter a sua cor, que vale para a barra e para o efeito.

**H** abre a tela de saúde. Ela também abre pela aba **Health**, em cima da janela do **Tab**, e com um clique na miniatura do corpo no canto superior direito. A miniatura pode ser arrastada e fixada com o alfinete, e segue o tamanho da HUD.

- **Status**: 14 barras de 5 secções, em porcentagem (100% é sempre bom, então a Fome cheia é alguém alimentado). Abaixo de 80% aparece embaixo o quadrado do efeito, na cor da barra, com 1 a 4 traços de intensidade. Os mais graves vêm primeiro. O mouse mostra o nome, e a roda rola a coluna. Por enquanto só a infecção mexe nelas: para experimentar, clique numa barra.
- **Corpo**: esqueleto com 53 ossos ou grupos de ossos e 13 órgãos, com os nomes ao passar o mouse. O osso quebrado ou o órgão danificado pisca com contorno vermelho. Embaixo fica a vida.
- **Abas do corpo**: temperatura corporal, isolamento térmico, isolamento contra o vento, permeabilidade, proteção balística e proteção anticorte. Cada uma mostra o valor em 24 regiões do corpo. A temperatura aparece em graus: 36,5 é o normal, azul é frio e laranja é quente. A permeabilidade é quanta água passa pelas roupas: 100% é sem proteção, e menos é melhor. Nas outras, o valor vem das roupas vestidas, e o mouse mostra quais. Camadas somam sem chegar a 100%: duas de 50% dão 75%. Os números das roupas são de jogo, não medidas reais.
- **Ferimentos**: dos mais graves, dos mais leves ou dos recentes. Passar o mouse mostra o lugar no corpo.
- **Itens de tratamento**: o que está com você ou ao alcance, em qualquer recipiente. **Em necessidade** mostra só o que trata um efeito ativo ou um ferimento (comida com fome, água com sede, bandagem ferido, analgésico com dor), do mais urgente para o menos. **Todos** mostra o resto também. A escolha fica salva. Arrastar, clique duplo e botão direito funcionam como no inventário.

As mordidas dos zumbis ferem e infectam (a barra Infection desce e a Fever sobe), e ainda não há tratamento. Para experimentar, o botão direito no corpo cria um ferimento, e na lista ele é retirado. A queda da vida nesse teste é provisória.

## Habilidades

**K** abre as habilidades, que também são a terceira aba da janela do **Tab**. São as 33 do Project Zomboid, nos mesmos seis grupos, e mais a Eficiência, cada uma numa barra de 10 níveis.

- **XP**: logo depois da barra aparece quanto já foi obtido e quanto pede o nível que está sendo aprendido. A tabela é a do Zomboid: de 75 a 9.000 por nível, e de 1.500 a 150.000 em Condicionamento e Força, que começam no nível 5.
- **Multiplicador**: ao lado do nome, um número só, com tudo já multiplicado. O mouse mostra cada parte: natural (x0,25 sem talento na maioria), livro (x3 a x16, só nos dois níveis dele), revista e mundo. Ele fica na cor do tema quando algo está ajudando.
- **O que já dá XP**: correr (Corrida e Condicionamento), andar agachado (Passos leves), andar em postura de combate (Destreza) e andar com mais da metade do peso máximo (Força).

**Eficiência** vem do mod [Efficiency Skill Mod 2](https://steamcommunity.com/sharedfiles/filedetails/?id=3374408921), de GersonRess, e fica em Passivas. Ela encurta as ações que levam tempo. Seguimos os números do mod: começa no nível 3, pede de 1.000 a 100.000 de XP por nível e rende x0,25 sem talento. Aqui ela ainda não faz nada nem ganha XP.

Os níveis ainda não mudam o personagem, e ainda não há livros para ler. Para experimentar, clique numa barra para mudar o nível, e use o botão direito para ligar livro, depois revista, depois nenhum. No Zomboid, revistas ensinam receitas: aqui elas também multiplicam, por decisão dos donos.

## Atualização

O item **Check for updates** do menu compara os arquivos prontos de `bin/` na branch `main` do GitHub com os instalados, pelo hash do Git, e baixa só o que mudou: o executável do seu sistema e `bin/assets`. Cada arquivo é conferido antes de substituir o antigo. Clique em **Install update** e depois em **Restart game**. Nada é instalado sem clique. A busca ao abrir o jogo pode ser desligada na aba General. No Linux o download usa `curl` (ou `wget`), no Windows o próprio sistema. Por isso, ao publicar uma mudança, recompile e envie os executáveis de `bin/`, senão ninguém recebe.

## Configurações

- **General**: zoom inicial, rapidez da câmera, tamanho da bolha, luz das áreas exploradas, tamanho das configurações, pausa ao perder o foco e busca de atualização ao abrir. Em Wall cutaway, escolha Lower (abaixar até 30 cm), Dots (pontinhos) ou Transparent (transparência). O padrão é Lower com animação. Desmarque Animate lowering walls para abaixar de uma vez.
- **HUD**: cor do tema (qualquer cor, com prévia na hora, também no menu), tamanho da HUD (Small, Normal ou Large: inventários, barra rápida, menus do item e painel de desempenho) e opacidade do inventário.
- **Video**: modo de tela, monitor, resolução, brilho, MSAA (exige reiniciar), limite de FPS, VSync e 30 FPS em segundo plano.
- **Controls**: correr segurando ou alternando Shift, sensibilidade e direção da roda, teclas dos dois inventários, da saúde e das habilidades e lista de comandos. No modo alternado, parar encerra a corrida.
- **Sound**: volume geral, música (só toca no menu), menus, ambiente e chuva, barulhos fora de cena (inclusive tiros e vidro quebrando de perto ou de longe), eco dos cômodos, passos, sua voz, dor, respiração, coração e mochila, zumbis, combate, portas e móveis e itens. Cada um dá um exemplo ao ser mudado. Há também a opção de silenciar com a janela em segundo plano.
- **Debug**: painel em texto puro, sem cores nem gráficos, com FPS (média e 1% baixo), tempo de quadro (mínimo e máximo), personagem (posição, velocidade, aceleração, direção, estado, pés), mundo (chunk, tile, objetos, câmera), render (tela, VSync, OpenGL, versão, tempo aberto), uso total da CPU e só do jogo, clock médio e temperatura, uso de cada núcleo, uso, temperatura, clock e energia da GPU, VRAM, RAM do jogo e do computador, nomes da CPU e da GPU, posição e velocidade. Cada linha liga separada, e **F3** mostra ou esconde o painel inteiro em qualquer tela menos nas configurações. A leitura roda numa thread própria uma vez por segundo, então não pesa no quadro. GPU NVIDIA é lida pela NVML do driver (Linux e Windows), AMD e Intel pelo sysfs no Linux. O que o sistema não informa aparece como N/A.

Os controles deslizantes aceitam arrastar, a roda do mouse e os botões − e +, que andam de 1 em 1. **Tab** troca de aba. **Apply** salva todas as abas, **OK** salva e fecha, **Cancel** descarta. Ao mudar modo, monitor ou resolução, o jogo pede confirmação e volta à tela anterior em 15 s se ninguém confirmar. Só depois de **Keep** a mudança é salva.

`settings.ini` guarda uma opção por linha, no formato `chave = valor`. Valores fora do limite são corrigidos. O formato numérico antigo é convertido, menos o modo de tela e a resolução, que voltam ao padrão. Para criar uma opção, inclua o campo em `Options` e uma linha na tabela `fields` de src/options.cpp. Salvar, carregar e restaurar padrões passam a incluí-la.

Os vídeos em capturas/ documentam versões anteriores.

## Organização

- src/main.cpp controla telas e recursos. src/diagnostics.cpp desenha os indicadores, src/hwstats.cpp lê CPU, GPU, VRAM e RAM sem Raylib e src/memory.cpp consulta a RAM do jogo no Linux e Windows.
- src/options.cpp guarda as opções, a persistência e o modo da janela. src/menu.cpp desenha a tela inicial e as configurações em uma área virtual de 1280 × 720.
- src/motion.h simula em metros a 120 Hz com aceleração, frenagem, giro, colisão e inclinação por aceleração.
- src/gait.h controla o apoio dos pés no mundo, a previsão da próxima passada, o giro e a recuperação de cada pé. Ao girar parado, pivot mantém um apoio e reposiciona o outro sem avançar o ciclo de caminhada.
- src/body.cpp monta uma superfície fechada de 641 vértices e 1.278 triângulos em perfis de oito lados. Ombros, quadris e demais articulações compartilham vértices. Cada seção define altura, raios, deslocamentos e pesos de dois ossos. O modelo de referência mede 1,79 m em pé e é desenhado com 1,75 m, contando o calçado. `Gait::scale` muda corpo e passada juntos, conforme a altura em src/stats.h, e as posições em `Gait::feet` usam essa unidade do corpo (metros divididos por `scale`). Antes da escala, o modelo tem joelhos a 0,502 m e quadris a 0,937 m. A profundidade do quadril é de cerca de 24 cm, com o ponto mais saliente a 90 cm do chão, perto da média masculina do ANSUR II para essa altura.
- src/model.cpp lê personagens e animações em GLB com a cgltf, que já vem na Raylib. Mede o esqueleto de cada modelo (`Rig`), guarda até quatro ossos por vértice e converte as animações em direções de ossos que não dependem do tamanho do corpo: a mesma animação serve a qualquer um. As regras dos arquivos estão em modelos/LEIA.md. src/body.h descreve a forma, compartilhada por todos que a usam.
- src/pose.cpp calcula 17 transformações a partir da simulação e do `Rig`, incluindo as pontas dos pés, agachar e mancar, e mistura as animações do arquivo por cima. src/avatar.cpp deforma os vértices e as normais, sem reconstruir os índices, e devolve a posição dos olhos. Cada personagem tem cores e vértices próprios.
- De mãos vazias, agachado ou na postura de combate, o personagem usa uma guarda de boxe relaxada: mão esquerda à frente, na altura da boca, direita logo abaixo do queixo, mãos afastadas e cotovelos baixos. Ela parte da guarda ortodoxa dos guias de técnica ([ExpertBoxing](https://expertboxing.com/the-perfect-boxing-stance), [CUNY](https://pressbooks.cuny.edu/homefitness/chapter/basic-boxing-stance-and-guard/)), mais baixa e aberta por escolha dos donos do projeto. Não encontramos estudo com os ângulos da guarda parada. As mãos são posicionadas a partir do queixo, e o cotovelo sai do comprimento dos braços de cada corpo.
- A cabeça acompanha o ponteiro até 75° em relação ao peito e 40° para baixo. Um pescoço saudável gira [cerca de 73° para cada lado](https://link.springer.com/article/10.1186/s12998-018-0223-x) (146° no total) a [78°](https://experts.umn.edu/en/publications/normal-range-of-motion-of-the-cervical-spine-an-initial-goniometr/), conforme o estudo.
- A postura de combate segue a do Project Zomboid, que é [mantida com o botão direito e tem velocidade própria](https://pzwiki.net/wiki/Nimble). Aqui ela é 20% mais lenta que o andar (`readyPace`, em `src/stance.h`), uma escolha nossa.
- Custo medido em 19/12/2026 no PC de desenvolvimento, em um núcleo: 40 personagens por quadro gastam 0,83 ms com o corpo padrão (641 vértices) e 1,29 ms com o modelo de exemplo (986). O gasto acompanha os vértices. Falta medir em um Intel HD 4000 real. Repita com `bench_avatar`.
- src/room.cpp interpola a câmera e a pose entre amostras de simulação, projeta o piso 2D, segue o jogador e desenha o corpo em câmera ortográfica. A memória visual é separada por andar. Os mapas fixos vêm de assets/debug.txt e assets/house.txt. O gerador (src/housegen.cpp, com src/house_place.cpp e src/house_rooms.cpp) monta as plantas desenhadas em src/plans.h, escolhe portas, vãos, janelas e móveis e verifica se há caminho até as portas, os patamares e os recipientes. Os prédios vêm de src/tower.cpp e dos arquivos vizinhos, com as plantas em src/units.h. src/bake.cpp desenha os pisos e a luz do dia de cada andar, em vários núcleos, e src/furniture.cpp as envia à placa de vídeo. src/props.cpp, src/props_city.cpp e src/props_shell.cpp dão a forma 3D dos móveis e src/solids.cpp guarda essas formas prontas de um quadro para o outro. src/jobs.h divide o trabalho pesado entre os núcleos do processador. O jogo usa todos por padrão. `--threads N` escolhe outro número, e a imagem é a mesma com qualquer um.
- src/world.h mantém tiles de piso, chunks e o índice espacial de objetos. src/cutaway.h consulta o campo visual e a linha de visão dos objetos.
- src/scene.cpp lê as cenas em texto, descritas em assets/debug.txt. src/simulation.h reúne mundo e personagem sem janela, usado pelo jogo, pelos testes e por `--simulate`.
- src/items.cpp tem a lista de itens e as regras de espaço, src/carrier.cpp a fila de movimentos e a barra rápida, sem Raylib. src/panels.cpp e src/panels_draw.cpp fazem os painéis do topo, src/inventory.cpp a janela completa, com o retrato de src/portrait.cpp. Os dois só enviam ordens e dividem src/itemui.cpp e os desenhos de src/icons.cpp.
- src/health.cpp guarda vida e ferimentos, sem Raylib. src/shapes.cpp tem os pontos do corpo, dos ossos e dos órgãos, e src/anatomy.cpp os desenha uma única vez numa textura: por quadro, só o que está ferido ou sob o mouse é redesenhado. As proporções seguem frações da altura de Drillis e Contini, e os órgãos, os níveis usuais da coluna e das costelas ([projeções dos órgãos do tronco](https://en.wikipedia.org/wiki/File:Surface_projections_of_the_organs_of_the_trunk.png)). É um desenho simplificado, não um atlas. src/healthpage.cpp, src/healing.cpp e src/minihealth.cpp fazem as telas.
- src/look.def guarda os números visuais da bolha e da visão. src/shaders/ guarda os shaders. Os dois são embutidos na compilação, e src/live.cpp só os relê com `--dev`.
- src/launch.cpp trata as opções de teste (`--help`) e src/route.cpp, os trajetos gravados.
- src/build.h é o catálogo e o posicionamento universal de móveis e construções. Cadastre peças novas nele.
- src/vision.cpp projeta a sombra dos obstáculos opacos em uma máscara local compartilhada pelo piso e pela memória. Máscara e memória usam 32 amostras por metro. A borda suave de 12 cm (`softness`, em src/look.def) é desenhada como geometria em degradê, sem passe de desfoque, e fica sempre do lado visível. Áreas nunca vistas ficam em preto puro. Áreas memorizadas fora da visão mantêm 60% da luz por padrão (opção da aba General).
- `src/rooms.h` identifica os cômodos de cada andar uma vez por carregamento. Portas e janelas separam as regiões. `src/wallcuts.h` abre trechos de 50 cm a até 2,5 m no lado do cômodo voltado para a câmera. A bolha de `src/bubble.h` também abre peças entre o corpo e a câmera. Cada trecho espera 0,3 s para fechar. A colisão, a visão e os tiros continuam usando o objeto inteiro.
- `src/actor_sight.h` testa a visão de um observador para outro, sem Raylib. O cone de 190° é individual. O raio entre os olhos considera altura, obstáculos e janelas. Um inimigo pode enxergar o jogador pelas costas. Só personagens percebidos são desenhados, com silhueta laranja nas partes ocultas pela câmera. O dano dos golpes está em `src/combat.h`. Ainda não há inimigos nem servidor.
- Para conferir, rode `./build/EndlessDead --scene debug --pos 2,-1.2 --aim 270 --dummy -1.2,-1.2`. A coluna esconde o boneco da câmera. Gire para o outro lado e ele desaparece. Para ver os três modos em fotos, use `--option wall_mode=0`, `1` ou `2` nos exemplos de `tests/fotos.txt`.

## Grade e objetos

As posições e caixas usam metros no plano XZ. Um tile de 50 cm tem um identificador de piso de 16 bits. Zero significa vazio. Empty Tiles usa o identificador como tom do piso. As casas usam materiais a partir de 241. Um chunk de 32 × 32 tiles mede 16 × 16 m e gasta 2 KiB só para piso. Objetos ficam numa lista separada, indexada em setores de 4 × 4 m por referências. Um objeto cruzando divisas continua tendo uma só identidade e uma visita por consulta de área. Coordenadas negativas usam divisão para baixo.

Posicione móveis com `place`, de src/build.h, e paredes com `addWall`, `addDoor` e `addWindow`. Posições e tamanhos são centímetros inteiros na grade de 10 cm (`src/grid.h`); móveis contam do canto mínimo, paredes da linha central. `place` devolve zero se o espaço já estiver ocupado por outro objeto sólido. Giros ímpares trocam largura e profundidade. Largura e profundidade opcionais substituem as do catálogo. `snap` alinha a um passo qualquer, para um futuro editor, e nunca é obrigatório. Use uma parede longa em vez de vários segmentos: é um só objeto para colisão e sombra, com recorte local no desenho.

```cpp
auto parede = addWall(world, Wall, -200, -350, 100, -350);   // 3 m, 15 cm, centrada na linha
auto divisoria = addWall(world, Wall, 140, 40, 140, 230, 5); // 1,90 m por 5 cm, ao longo de Z
auto porta = addDoor(world, -50, -350);                      // vão de 100 cm, devolve a folha
auto mesa = place(world, Table, 160, 90, 0, 140, 70);        // medidas próprias
auto hit = world.trace(0, 1.3f, 300, 1.3f, StopsShot);
```

Para ângulos livres, use `placeAngled`, que recebe o centro em centímetros e o ângulo em graus, no sentido horário da tela. Só peças com `anyAngle` no catálogo aceitam ângulos fora de 90 graus. Paredes e colunas ficam retas. Para veículos e entulho, monte a forma com `turnedBox`, em metros, e mova com `replace`. Múltiplos de 90 graus viram caixas retas comuns, que são mais baratas. Em objetos girados, `Fixture::box` guarda só os limites externos. Use `corners`, `nearest`, `local` e `overlap` para a forma real.

```cpp
auto cadeira = placeAngled(world, Table, 310, 120, 37, 45, 45);
world.replace(carro, turnedBox(x, z, 4.2f, 1.8f, graus, 1.1f, Solid | StopsShot | Cutaway));
```

Cada peça do catálogo define largura, profundidade e altura reais em centímetros, propriedades e cor. `src/props.cpp` monta a forma 3D de cada tipo com prismas, superfícies inclinadas e cores por material e desenha só as faces voltadas para a câmera. A luz de cada face vem da textura da visão no chão, um pouco à frente dela, então uma parede vista de um lado não acende do outro. Paredes usam `addWall` (centradas na linha), portas `addDoor` e janelas `addWindow`, que cortam a parede existente. `World::add` aceita caixas livres em metros para casos que não usam o catálogo.

Use `replace` para mudar uma caixa ou suas propriedades e `remove` para liberar o ID. IDs removidos podem ser reutilizados. Não altere o índice durante `visit`. `unload(cx,cz)` descarta o piso do chunk se não houver referências a objetos nele. Ainda não existe persistência nem carregamento automático. A grade só cria chunks ao escrever. Espaços sem dados são tratados como livres nas consultas, portanto um futuro carregador deve garantir os dados de colisão antes de validar um disparo.

`trace` percorre os setores do segmento até 300 m e devolve a primeira caixa atingida (ID zero em caso de falha). `clearSight` testa distância e obstáculos. `GroundView` acrescenta o cone. A altura desenhada não simula balística vertical. A região gráfica de `Vision::init` deve ser local, como a sala de debug atual. Evite criar uma textura cobrindo os 600 m de diâmetro. Em um mundo maior, a janela gráfica deverá acompanhar a câmera e a exploração deverá ser persistida separadamente por chunk.

As texturas das armas vêm da mesma fonte e são montadas por `scripts/armas.py`. As texturas de piso e os detalhes de materiais vêm do [ambientCG](https://ambientcg.com/) (CC0). As tábuas, os tacos, os ladrilhos e os azulejos são assentados peça por peça por esse script, sobre o grão das fotos. Os identificadores e o preparo estão em `scripts/texturas.py`. Para regenerar os PNGs, use `python3 scripts/texturas.py PASTA_DE_CACHE` com Pillow e numpy instalados. O jogo lê os arquivos prontos.

As 12 pessoas saem do [MakeHuman](http://www.makehumancommunity.org/) (corpo, rostos, cabelos e roupas, CC0), reduzidas para o jogo por `modelos/pessoas.py`. Os créditos estão em `assets/LICENSE-people`.

Todos os sons são gravações reais, CC0 ou em domínio público: efeitos do Freesound (acervo FSD50K) e da biblioteca de cinema da USC e lugares gravados no radio aporee. A música do menu é [*Oppressive Gloom*](https://incompetech.com/music/royalty-free/index.html?isrc=USUAN1100885), de Kevin MacLeod (incompetech.com), sob [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Tudo é cortado e nivelado por `scripts/sons.py`. Os créditos de cada gravação estão em `assets/LICENSE-sounds` e as regras em `docs/sons.md`.

## Verificação adicional

`cmake --build build --target bench_grid check_vision` compila os dois testes opcionais. Execute `build/check_vision` com um display OpenGL 2.1. Execute `build/bench_grid` em Release para comparar chunks de 8, 16 e 32 m. Cada rodada faz 20 mil consultas locais e 20 mil segmentos de 300 m numa grade de 600 × 600 m com 90 mil móveis baixos. O campo payload soma apenas o tamanho fixo dos chunks, sem os vetores dinâmicos, objetos, tabela de dispersão ou memória gráfica. O tempo não inclui desenho ou simulação de entidades.

## Recompilar

Raylib 5.5 está em vendor com a licença original. Use CMake, um compilador C++17 e, no Linux, bibliotecas de desenvolvimento X11, Xrandr, Xi, Xcursor, Xinerama e OpenGL. Em sistemas Wayland, use XWayland.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

Para Linux 32 bits em host x86-64, configure com -B build32 -DCMAKE_C_FLAGS=-m32 -DCMAKE_CXX_FLAGS=-m32 e dependências multilib. No Windows com Visual Studio, configure com -B build-win -A Win32 e compile com --config Release. O executável ficará ao lado de assets no diretório de saída. O binário Windows fornecido foi compilado com MinGW-w64 para x86-64. A lógica do jogo está em C++.

Os testes automatizados cobrem velocidade diagonal, colisão, giro, apoio dos pés, frenagem, limites de deslocamento e parada em oito direções, limites por direção, frenagens em giros sucessivos, recuperação da corrida, cadência, aceleração máxima e continuidade da inclinação dos pés. Também verificam os apoios em giros parados e se o corpo é uma superfície única, fechada, com até 1.500 triângulos. Teste manualmente em hardware real as opções de monitor, VSync e desempenho. As capturas em capturas/ foram feitas no Linux por renderização de software em OpenGL 2.1.

Com Podman ou Docker, scripts/pronto.sh compila Linux 64, Linux 32 e Windows 64 num container, testa e atualiza bin/. Sem container, para a compilação cruzada no Linux, use bash scripts/windows-x86.sh na raiz com Zig 0.13 no PATH ou com a variável ZIG apontando para o executável.

## Licença

[GPL-3.0-or-later](LICENSE). Copyright (C) 2026 Kxinha e AltS2.

Você pode usar, mudar e compartilhar este jogo. Se compartilhar, com ou sem mudanças, o código tem que continuar aberto na mesma licença, e o crédito a Kxinha e AltS2, que criaram o jogo, com o link deste repositório, tem que ficar. Esse crédito é um termo adicional da seção 7(b) da GPL, escrito no fim do [LICENSE](LICENSE). Raylib, fontes e texturas têm licenças próprias, citadas no mesmo arquivo.
