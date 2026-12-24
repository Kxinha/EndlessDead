# Limitações e próximos passos possíveis

- Cada cena aceita um térreo, um porão e um andar de cima, cada um com até 100 m por lado. Há uma escada entre cada par de andares, com altura interpolada. Do lado de fora a casa aparece só com o térreo, sem telhado. Janelas são fixas.
- A textura da visão cobre uma região local (`Vision::init`). Num mundo grande ela precisa acompanhar a câmera, e a exploração deve ser salva por chunk.
- `Items` é uma lista única e cada consulta percorre todos. Serve para uma sala. Num mundo grande, separe por chunk, como os objetos.
- `World::unload` existe, mas não há carregamento automático nem gravação de chunks.
- Os quatro volumes são salvos, mas não há áudio.
- O que falta nos personagens está em `docs/personagens.md`.
- MSAA só muda ao reiniciar.
- Falta testar em Intel HD 4000 real e trocar a resolução em tela cheia em monitores variados.
- Ideias oferecidas e ainda sem resposta: pôr móveis na sala de teste e um trote de costas a cerca de 2,1 m/s.

O histórico do Git antes deste projeto contém outro jogo, feito em Godot. Ele não tem relação com este código.
