# Modelos e animações de personagem

`base.glb` é o corpo atual do jogo com o esqueleto pronto. Comece por ele.

## Novo personagem
1. No Blender: **Arquivo > Importar > glTF 2.0** e abra `modelos/base.glb`.
2. Mude a malha à vontade ou troque por outra. Para outra proporção, mova também os ossos no modo de edição, para ficarem nas juntas da malha.
3. Exporte em **glTF 2.0**, formato **glTF Binary (.glb)**, para `assets/nome.glb`.
4. Acrescente em `assets/characters.txt`: `character nome nome.glb`. Abaixo, se quiser, altura, velocidades e cores.
5. Veja no jogo: `./build-64/EndlessDead --dev . --screen game --character nome`. Cada vez que o Blender salvar por cima do arquivo, o jogo recarrega sozinho. Se houver erro, o motivo aparece no terminal.

6. Confira todos os movimentos de uma vez, em uma imagem só:
   `scripts/foto.sh build-64/nome.png --character nome --route modelos/conferir.txt --photos 49 --size 480x400 --zoom 220`
7. Rode `scripts/pronto.sh`. O teste `check_body` inclui sozinho todo modelo listado.

**Nenhuma animação precisa ser refeita.** Andar, correr, girar, agachar, guarda, mancar, gestos e controles são a base comum de todos, e se ajustam às medidas do esqueleto do modelo. Para trocar o personagem principal, ponha o arquivo na linha dele: `character default nome.glb`.

No jogo comum, a tecla **P** troca de personagem no modo de jogo.

## Regras do modelo
- Olhando para **-Y** no Blender (a vista frontal) e em pé. Os braços podem estar para baixo ou abertos, em pose T.
- A altura da malha não importa: o jogo ajusta para a `height` escrita em `characters.txt`. Chapéu e salto contam na altura.
- Ossos obrigatórios: `pelvis`, `spine`, `head` e, com `.L` e `.R`, `thigh`, `shin`, `foot`, `arm`, `forearm`, `hand`. `toe` é opcional. Também valem os nomes do Mixamo. Ossos extras, como dedos, acompanham o osso acima deles.
- Todo vértice precisa de peso em algum osso.
- Uma textura por personagem, dentro do arquivo. Acima de 1024 pixels, ela é reduzida. Sem textura, vale a cor do material.
- O nome do material é a parte que `color` pinta em `characters.txt`: `skin`, `shirt`, `pants`, `boots`. Com textura, a cor multiplica a imagem.
- Peso: até cerca de **1.500 triângulos e 1.000 vértices** para quem aparece em grupo. O custo vem dos vértices, e o Blender os duplica em arestas duras e emendas da textura. A medição está no README, e `bench_avatar` a repete.

## As pessoas da página de criação
`pessoas.py` gera as 12 de uma vez (`assets/beto.glb` a `assets/bia.glb`). Para mudar uma, edite a linha dela na tabela `G` (rosto, idade, peso, pele, cabelo, roupas e cores) e gere de novo só ela:

`python3 modelos/pessoas.py PASTA_MAKEHUMAN BLENDER beto`

- `PASTA_MAKEHUMAN` tem `src/` (o repositório `makehuman`) e `a/` (os pacotes de roupas e cabelos), os dois em CC0. `BLENDER` é o executável do Blender 5. Precisa de `numpy` e `Pillow`.
- **Uma pele só.** `reduzir.py` derrete corpo, roupa, sapato e cabelo em um volume fechado e pinta nele, em uma imagem de 512 pixels, o que se vê de fora. São 2.500 triângulos e cerca de 1.570 vértices. Não há camada por baixo de outra, então nada atravessa a roupa quando a pessoa se move. `check_body` reprova uma pessoa com peças soltas ou buracos: foi assim que a 0.9 saiu, com pele e cabelo vazando em quase toda pose. Passa um pouco do ideal acima porque é o personagem do jogador, visto de perto na criação.
- Vãos de até 2,4 cm (barra, punho, lapela) são preenchidos, e botões e passantes que sobressaem somem. As medidas estão no topo do arquivo.
- Ao mudar alguém, olhe de perto e dos quatro lados: parado, correndo, agachado, em guarda e no meio de um golpe.
- Os braços são alongados para a medida do jogo (`check_body` reprova braço curto) e as mãos já nascem fechadas, porque o jogo não anima dedos.
- Pessoa nova: além da linha em `G`, `character`, `person male|female Nome` e `height` em `assets/characters.txt`.
- **Zumbis:** `zombie1` a `zombie8` estão na mesma tabela e saem do mesmo jeito, com a variável `ZUMBI` apontando uma pasta com `mhz/` (o pacote de peles `skins03` da comunidade do MakeHuman) e `leak/` (`Leaking001` e `Leaking003` do ambientCG, para as manchas), todos em CC0: `ZUMBI=PASTA python3 modelos/pessoas.py PASTA_MAKEHUMAN BLENDER zombie1`. No jogo levam `undead` em vez de `person`.
- Use só peças CC0 e não pinte rostos por código (veja `docs/decisoes.md`).

## Novas animações
Ficam em `assets/animacoes.glb` e servem a todos os personagens, com qualquer proporção. Uma animação com o mesmo nome dentro do arquivo de um personagem vale só para ele.

O nome da ação no Blender decide o uso:

| Nome | Uso |
|---|---|
| `wave` | ação da tabela `actionTable`, em `src/stance.h`. O arquivo ainda traz `pickup`, que o jogo não usa mais: só os testes |
| `crouch_idle`, `crouch_walk` | trocam o agachar calculado pelo código |
| `crawl_idle`, `crawl_walk` | ainda não existem. Sem elas, rastejar aparece como agachado |

- Anime no lugar, sem sair do ponto: quem move o personagem é o jogo.
- As de andar são um ciclo completo, dois passos. No primeiro quadro, o pé **direito** toca o chão.
- Ação nova: uma linha em `Action` e em `actionTable`. Com `whole` falso, as pernas continuam andando, e o braço que a animação não mexe também.

`gerar.py` criou os três arquivos de exemplo: `base.glb`, `mulher.glb` e `animacoes.glb`. Rodá-lo de novo sobrescreve os três.
