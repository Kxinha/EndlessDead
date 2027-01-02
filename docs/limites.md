# Limitações e próximos passos possíveis

- Uma casa tem até três andares (térreo, porão e andar de cima) e um prédio tem quantos precisar (`storey`), cada um com até 100 m por lado. Do lado de fora aparece só o térreo, sem telhado nem os andares acima. Janelas são fixas.
- Nos prédios, o personagem não vê a cidade pelas janelas e a rua é só a calçada e a pista em volta. Ainda não há vários prédios no mesmo mapa.
- Todos os andares de um prédio ficam na memória com seus itens (perto de 7 MB por prédio). Para uma cidade, falta gravar e soltar os andares distantes.
- Com amigos (`src/session.h`): até 10 pessoas, IPv4. Se quem abriu sair, a partida acaba, e nada é salvo. Sem conversa por texto ou voz. Nada confere trapaça: cada um decide o que acertou e a própria vida, o que serve entre amigos. Com atraso alto (acima de uns 150 ms) um zumbi visto longe ainda pode agarrar, e o segundo que bate num zumbi que acabou de morrer bate no ar. O amigo aparece de 30 a 350 ms atrasado, conforme a rede. Um computador que trava por mais de 15 s sai da partida. Os zumbis continuam no máximo os do mapa, só os chamados com Z aumentam.
- A luz não falta nos prédios: gerador, subestação e bombas são cenário, ainda sem regras. Carros não andam.
- A textura da visão cobre uma região local (`Vision::init`). Num mundo grande ela precisa acompanhar a câmera, e a exploração deve ser salva por chunk.
- `Items` é uma lista única e cada consulta percorre todos. Serve para uma sala. Num mundo grande, separe por chunk, como os objetos.
- `World::unload` existe, mas não há carregamento automático nem gravação de chunks.
- Os tiros e o vidro quebrando são eventos sonoros fora de cena. O jogador ainda não atira nem quebra janelas. A chuva é só sonora. O som não dá a volta por mais de uma porta aberta.
- Em alguns lugares, uma parede no limite da vista sobe ou desce com milímetros de diferença na posição dos olhos (`hides` em `src/room.cpp`). Por isso uma mudança só de postura altera paredes em fotos como `peitoril-quarto` e `casa-banho`.
- O que falta nos personagens está em `docs/personagens.md`.
- O golpe só acerta os bonecos de treino (`dummy X Z AIM` numa cena) e os zumbis (`zombie X Z AIM`), um por vez. Não gasta fôlego nem a arma, e a força, as habilidades, as roupas de quem apanha e o sangramento não contam. O galho só existe no Showroom. `--dev` não recarrega o shader das armas.
- Os zumbis usam as escadas das casas, mas não as de incêndio nem os elevadores dos prédios. Quem só vaga não troca de andar. Na escada dois não passam um pelo outro. Não quebram janela, não pulam nem empurram móvel, e a luz acesa ou apagada não muda o que enxergam. A porta que cede só abre, não quebra. Só um zumbi procura caminho por passo da simulação (`Simulation::wake`), então com dezenas deles a reação atrasa um pouco. Durante um golpe de finalização os outros chegam perto e esperam.
- O agarrão só começa com o caminho livre, e quem está sendo agarrado não usa a arma nem anda. A roupa ainda não protege da mordida. A infecção não tem cura e não passa para mais ninguém. Quem morre começa de novo no mesmo mapa, com os itens como estavam. No máximo seis zumbis comem ao mesmo tempo, os outros esperam em pé, e o corpo não muda.
- Os golpes de finalização só existem para zumbis, no plano (não numa escada). Durante um deles ninguém agarra o jogador. O suplex pede um raio livre de 1,65 m em volta do jogador, mesmo que o obstáculo esteja do lado oposto à queda. O sangue não passa para outro andar, não escorre em móveis e só aparece nas paredes que a câmera vê, retas e em pé. Uma mancha no chão perto de uma parede pode passar um pouco por baixo dela.
- O corpo caído (`Ragdoll`) existe só no desenho: não é empurrado, não tem inventário, passa por cima de outros corpos sem encostar e bate nas paredes e nos móveis, mas não se apoia em cima deles. Ficam no máximo 5 por ponto de origem.
- Uma arma de duas mãos com a outra mão ocupada fica na pose de uma mão e não bate. Nas mãos só aparecem as armas, o martelo, a chave de fenda e a espingarda (que só tem a pose, não atira). Os outros itens têm modelo no chão, mas na mão não aparecem.
- MSAA só muda ao reiniciar.
- Falta testar em Intel HD 4000 real e trocar a resolução em tela cheia em monitores variados.
- Ideias oferecidas e ainda sem resposta: pôr móveis na sala de teste e um trote de costas a cerca de 2,1 m/s.

O histórico do Git antes deste projeto contém outro jogo, feito em Godot. Ele não tem relação com este código.
