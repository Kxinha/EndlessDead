# Sons

### Regras dos donos
- **Só gravação de verdade.** Nada de som feito por código, sintetizador ou IA. O código corta, nivela, filtra e mistura.
- **Terror primeiro:** silêncio, ambiente do lugar e, de vez em quando, algo longe.
- **Música só no menu**, por enquanto. O teste `check_sounds` reprova música durante o jogo.
- **Todo som tem um volume** na aba Sound.

### De onde vêm
Só CC0 ou domínio público, conferido por gravação pelo script. A exceção é a música do menu. `assets/LICENSE-sounds` (escrito por ele) tem título, autor e endereço de cada uma.
- Freesound, pelo acervo aberto FSD50K; biblioteca de efeitos de cinema da USC, radio aporee (lugares de verdade, como casas abandonadas), pelo archive.org.
- **Música do menu:** *Oppressive Gloom*, de Kevin MacLeod (incompetech.com), suspense para cordas, clarinete baixo e percussão, composta por uma pessoa. É CC BY 4.0: o crédito na aba Sound, em `assets/LICENSE-sounds` e no `LICENSE` é obrigatório. Se trocar a música, troque os três.
- **Não use:** freesound.org, bigsoundbank.com e opengameart.org por programa (o robots.txt deles proíbe IA), nem coletâneas de estúdio reenviadas ao archive.org como "domínio público". Nada de gravação com pessoas reais identificáveis.

### Como chegam ao jogo
1. `scripts/sons.txt` é a receita: cada som, as gravações dele e onde cortar. As opções estão no topo do arquivo.
2. `python3 -I scripts/sons.py PASTA_DE_CACHE [nome...]` lê a receita e escreve `assets/snd_*.ogg`, `assets/sounds.txt` e `assets/LICENSE-sounds`. Precisa de ffmpeg e numpy. Com nomes, só confere aqueles, sem gravar.
3. `src/mixer.cpp` (`SoundMixer`) lê e soma. Os efeitos ficam na memória (cerca de 48 MiB) e os ambientes são lidos do arquivo aos poucos. Custa 0,3% de um núcleo.
4. `src/listener.cpp` (`Listener`) decide o que se ouve: ambiente de cada lugar, distância, lado, paredes, máquinas por perto, respiração e os barulhos distantes.

A simulação não toca nada. Ela só anota em `Simulation::noises` o que fez barulho, onde e com que força. Um zumbi que ouve, ou um servidor, lê a mesma lista (hoje quem ouve a esvazia, então quem vier depois precisa ler antes).

### O lugar muda o som
- **Eco:** `Listener::acoustics` calcula quanto tempo o som dura no cômodo (fórmula de Sabine) pelo tamanho, piso, paredes e móveis de verdade. Tapete, cama e sofá abafam; concreto vazio ecoa. `SoundMixer::Echo` só repete as gravações, não cria som. Ao sair, o eco do lugar anterior termina sozinho. Volume próprio (`room_echo`).
- **Rua:** `Listener::leak` mede janelas e portas abertas para fora perto do personagem. O vento e os grilos entram por elas. Nos andares altos entra só o vento forte.
- **Outro cômodo:** parede abafa muito, porta aberta abafa pouco (`Listener::hear`).
- **Golpe sem alvo** acerta o que está na frente (`struckSound`): parede, madeira, metal, vidro ou estofado. Não quebra nada.
- **Corpo:** mochila cheia bate ao andar, e o coração aparece depois de correr muito. Agachado, passos e portas fazem menos barulho.
- **Goteira** e água do porão ficam baixas de propósito: os donos acharam altas na primeira versão.

- **Amigos** (`Noise::who`): passos, golpes e voz vêm de onde o corpo está, com a voz do personagem de cada um e os mesmos volumes dos seus. Respiração, coração e mochila são só de quem joga aqui. O barulho deles também chama zumbis.

### Chuva e sons fora de cena
- Depois de um trovão, a chuva entra aos poucos e dura de 35 a 75 segundos. A gravação de chuva no telhado (`snd_rain.ogg`) toca com o volume de ambiente. Dentro, portas e janelas abertas deixam passar mais som. No subsolo a chuva some.
- Em 40% das vezes que o jogo escolhe um tiro ou vidro quebrando, toca a versão próxima (`near_shot` ou `shatter`). As duas distâncias compartilham o intervalo entre repetições e o volume **Distant noises**. São acontecimentos fora de cena. Bater numa janela intacta continua tocando `hit_glass`.

### Vozes
Pedido dos donos: cada personagem tem a sua, e os zumbis também.
- **Quem fala com qual:** a linha `voice NOME [VELOCIDADE]` em `assets/characters.txt`. 1.05 sai mais aguda, 0.95 mais grave. Um personagem novo pode usar uma voz que já existe em outra velocidade.
- **Gente** (`snd_voices.ogg`): `NOME_effort`, o esforço de um golpe comum, e `NOME_shout`, o grito da hora forte. São 12 vozes. Ana e Bia são a mesma pessoa em gravações bem diferentes, e Yumi e Marta saem da mesma fita, uma da parte aguda e outra da grave: esforço de mulher em CC0 é raro. A respiração é uma por sexo, na velocidade da voz.
- **Zumbis** (`snd_undead.ogg`): quatro vozes (`man`, `big`, `old`, `woman`), cada uma com `groan`, `hurt` e `death`, e um `undead_choke` para todos. As oito aparências dividem as quatro em velocidades diferentes.
- **Quando:** a simulação anota `Effort`, `Shout`, `Groan`, `Hurt`, `Death` ou `Choke` (e `Pain`, `Cough` e `Dying`, do jogador) sem saber de quem é a voz, e `Listener::speak` escolhe a gravação. Nos golpes de finalização a hora está em `voices`, na `finishTable`. O gemido vem de `Zombie::groans`: mais vezes perto de alguém ou atordoado. Morto não fala.
- **Uma boca só:** quem começa a falar corta o que estava dizendo (`Listener::mouths`).
- **Volumes:** a voz do jogador vai com a respiração e o coração, e os zumbis têm um só deles.

- **Dor** — `Simulation::injure` registra uma reação por ferida. Na mordida, o grito do personagem toca primeiro. O gemido curto (`pain_man` ou `pain_woman`) espera o fim da gravação, conforme a voz e a velocidade. A perda gradual de vida pela infecção não dispara mais gemidos. Na hora da morte, o último suspiro tem prioridade.
- **Mastigação** — `chew` e `gut_dig` alternam ao acaso depois da morte. Só `bite` acompanha uma mordida no jogador vivo. Os três usam o volume de combate.
- **Todos os homens, e todas as mulheres:** `cough_man`, `cough_woman`, `dying_man` e `dying_woman` (a tosse da infecção e o último suspiro), na velocidade da voz de cada um. `bite` é a dentada, de comida de verdade, e vai com o volume do combate.

### Receitas
- **Voz nova:** `nome_effort` (quatro gravações ou mais) e `nome_shout` (duas ou mais) na receita, os dois seguidos em `SOUND_LIST`, junto das outras vozes, e a linha `voice` do personagem. Sem gemidos de conotação sexual.
- **Mais uma variação:** uma linha na receita e rodar o script. Nada muda no código.
- **Som novo:** o nome em `SOUND_LIST` (`src/sounds.h`), as gravações na receita e `noise(sound::Nome, x, z, força)` na simulação. O volume e o grupo saem de `Listener::noises`.
- **Item, piso ou móvel novo:** já tem som. `itemSound`, `stepSound`, `lidSounds` e `struckSound`, em `src/sounds.h`, dizem qual; mude ali se não combinar.
- **Ambiente de um lugar:** `Listener::scenery`. O que pode soar longe em cada um: tabela `scares`.
- **Ouvir sem placa de som:** `build/check_sounds listen assets/house.txt rota.txt saida.wav` faz o trajeto e grava o que se ouviria. Aceita `building:commercial:42` no lugar da cena. Com um número no fim (`44`), os zumbis começam com essa vida, para ouvir um golpe de finalização. Depois dele cabe o nome de quem joga (`rosa`), para ouvir a voz dela.

### Cuidados
- Os golpes de finalização têm sons próprios, em `snd_gore.ogg`: `GutStab`, `GutDig`, `GutPull` e `GutSplat` para carne e tripas, `NeckCrack` e `NeckSnap` para ossos do pescoço (pedido dos donos). São gravações de alguém comendo carne, melancia, mãos ensaboadas e ossos quebrando. A hora de cada um está em `finishTable` (`src/finish.h`). As de estalo começam baixo, então entram um pouco antes da pancada.
- **Pancada em camadas:** soco e chute usam `HitFist` (punho na mão, tapa na pele) e arma sem corte usa `HitBlunt`. Junto de todo golpe que acerta alguém toca `HitThud`, o peso do corpo, mais forte quanto mais forte o golpe. Não junte as camadas na receita: separadas, elas variam mais.
- **O grito vem depois:** o zumbi grita 90 ms depois da pancada (`Listener::late`), para um não cobrir o outro.
- **Fita antiga é abafada:** as da USC quase não têm nada acima de 3,5 kHz. Para golpe e voz, prefira o FSD50K. Quando só houver fita, `air=5` devolve parte do agudo.
- A batida precisa começar logo: confira se o pico cai nos primeiros 30 ms do corte.
- No máximo 28 arquivos `snd_`: as versões até a 0.9.3 baixam no máximo 32 arquivos por atualização. O teste confere. Por isso os efeitos ficam juntos em 12 arquivos. Com os ambientes e a música, são 26.
- Ao testar o jogo com janela, isole a saída de som (`PULSE_SERVER`), ou ele toca nas caixas do dono. Fotos (`--photo`) e `--headless` não abrem o áudio.
