# Limitações e próximos passos possíveis

- Uma casa tem até três andares (térreo, porão e andar de cima) e um prédio tem quantos precisar (`storey`), cada um com até 100 m por lado. Do lado de fora aparece só o térreo, sem telhado nem os andares acima. Janelas são fixas.
- Nos prédios, o personagem não vê a cidade pelas janelas e a rua é só a calçada e a pista em volta. Ainda não há vários prédios no mesmo mapa.
- Todos os andares de um prédio ficam na memória com seus itens (perto de 7 MB por prédio). Para uma cidade, falta gravar e soltar os andares distantes.
- A luz não falta nos prédios: gerador, subestação e bombas são cenário, ainda sem regras. Carros não andam.
- A textura da visão cobre uma região local (`Vision::init`). Num mundo grande ela precisa acompanhar a câmera, e a exploração deve ser salva por chunk.
- `Items` é uma lista única e cada consulta percorre todos. Serve para uma sala. Num mundo grande, separe por chunk, como os objetos.
- `World::unload` existe, mas não há carregamento automático nem gravação de chunks.
- Sons: só o que existe no jogo faz barulho. Faltam tiros de perto, a voz dos zumbis, vidro quebrando, chuva e o personagem se ferindo. O som não dá a volta por mais de uma porta aberta.
- Em alguns lugares, uma parede no limite da vista sobe ou desce com milímetros de diferença na posição dos olhos (`hides` em `src/room.cpp`). Por isso uma mudança só de postura altera paredes em fotos como `peitoril-quarto` e `casa-banho`.
- O que falta nos personagens está em `docs/personagens.md`.
- O golpe só acerta os bonecos de treino (`dummy X Z AIM` numa cena) e os zumbis (`zombie X Z AIM`), um por vez, e nunca o jogador. Não gasta fôlego nem a arma, e a força, as habilidades, as roupas de quem apanha e o sangramento não contam. Vida em zero não faz nada com o jogador. O galho só existe no Showroom. `--dev` não recarrega o shader das armas.
- O zumbi só anda em linha reta até o jogador, no mesmo andar, e não ataca. Se uma parede o esconde, segue em frente por até 2,6 m e para. Um zumbi não desvia de outro.
- Os golpes de finalização só existem para zumbis, no plano (não numa escada), e o jogador não pode ser agarrado. O sangue não passa para outro andar, não escorre em móveis e só aparece nas paredes que a câmera vê, retas e em pé. Uma mancha no chão perto de uma parede pode passar um pouco por baixo dela.
- O corpo caído (`Ragdoll`) existe só no desenho: não é empurrado, não tem inventário, passa por cima de outros corpos sem encostar e bate nas paredes e nos móveis, mas não se apoia em cima deles. Ficam no máximo 5 por ponto de origem.
- Uma arma de duas mãos com a outra mão ocupada fica na pose de uma mão e não bate. Nas mãos só aparecem as armas, o martelo, a chave de fenda e a espingarda (que só tem a pose, não atira). Os outros itens têm modelo no chão, mas na mão não aparecem.
- MSAA só muda ao reiniciar.
- Falta testar em Intel HD 4000 real e trocar a resolução em tela cheia em monitores variados.
- Ideias oferecidas e ainda sem resposta: pôr móveis na sala de teste e um trote de costas a cerca de 2,1 m/s.

O histórico do Git antes deste projeto contém outro jogo, feito em Godot. Ele não tem relação com este código.
