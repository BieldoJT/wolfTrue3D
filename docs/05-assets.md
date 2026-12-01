# 05 — Assets

Princípio: **adicionar conteúdo = colocar um arquivo + uma linha num catálogo**. Nada de recompilar.

## Pastas

| Pasta | Conteúdo |
|---|---|
| `images/` | Texturas e sprites (PNG, carregados com stb_image) |
| `sounds/` | Sons (WAV, carregados com o SDL2) |
| `data/` | Catálogos de assets |
| `maps/` | Mapas |
| `shaders/` | GLSL |

## Catálogo de texturas (existente)

`data/textures.txt`: uma linha por textura, `id caminho`.

```
1 images/CRVascodaGama png.png
4 images/porta.png
```

Mapas referenciam o **id**, nunca o caminho. Ids são estáveis: não renumerar.

O editor registra texturas sozinho (IMPORTAR, ou arrastar a imagem para a janela; ver [04](04-editor.md)): ele acrescenta a linha com o próximo id no fim do arquivo.

## Catálogo de itens (existente)

`data/items.txt`: uma linha por item coletável, `símbolo nome textura efeito quantidade`.

```
A municao 7 ammo 8
H vida 8 health 25
K chave 9 key 1
```

- **símbolo**: letra maiúscula que representa o item na grade de mapas antigos (v0; exceto `P`, `D`, `L`, `X`, reservadas). Mapas v1 citam o item pelo **nome** (`item municao 3 2`), que precisa ser único no catálogo.
- **textura**: id do sprite em `data/textures.txt`. Sprites são PNG com fundo transparente (pixels com alfa < 50% não desenham) e aparecem como billboard, sempre de frente para a câmera, apoiados no chão.
- **efeito**: `ammo` (munição de reserva, máx. 99), `health` (vida, máx. 100), `key` (abre as portas `L` do mapa) ou `weapon` (a quantidade é o **slot** da arma em `weapons.txt`; se o jogador já tem a arma, vira um pente de munição). Com vida ou munição cheias o item fica no chão.
- Item novo = sprite + linha no `textures.txt` + linha aqui, sem recompilar. Efeitos novos exigem código.

## Catálogo de armas (existente)

`data/weapons.txt`: `slot nome textura dano_min dano_max cadência pente recarga alcance modo [dispersão_parado dispersão_andando [dispersão_por_tiro dispersão_máxima recuperação]]`. Linhas opcionais `recuo slot recuperação x,y x,y ...` definem o padrão de recuo (abaixo).

```
1 pistola 13 8 14 3 8 1.2 20 semi 0.4 3.5 1.5 4 5
2 metralhadora 14 6 12 9 30 1.8 20 auto 0.8 5 0.7 6 10
```

- **slot**: 1–9, a tecla que seleciona a arma. O jogo começa com a arma do menor slot.
- **textura**: folha de **quadros quadrados lado a lado** — parada, tiro (clarão), recuo e **os quadros de recarga** (todos os que sobrarem; mínimo 4 quadros no total). O jogo conta os quadros pela imagem (largura ÷ altura), sem campo no catálogo: as armas do jogo usam **1536×128, 12 quadros (9 de recarga)**, e uma folha antiga de 512×64 (5 de recarga) continua valendo. Folha fora do formato vira quadro único, com aviso. A arma é desenhada **em 3/4 para a mão direita**: a mão e a manga saem do canto de baixo à direita e o cano aponta para cima e para a esquerda, com a **ponta do cano no ponto (48, 24) de um quadro de 128** (coluna 37,5% e linha 18,75%; o jogo alinha a arma por ela). Para quem joga com a arma na esquerda o jogo espelha o desenho, então não desenhe versões espelhadas. Os quadros de recarga dividem igualmente o tempo de `recarga`; cada arma conta a sua história (na pistola, a mão direita segura o cabo por baixo, deixando à mostra o alto do cabo quadriculado, o guarda-mato com o indicador no gatilho e a base do pente; ela inclina, solta o pente, a outra mão traz o novo, encaixa e puxa o ferrolho; a metralhadora tira o pente lateral, encaixa o novo, bate nele e puxa a alavanca).
- **dispersão** (opcional): meio-ângulo do cone, em graus, parado e andando (padrão 0,5 e 4). A mira do HUD abre e fecha conforme ela.
- **dispersão por tiro** (opcional, só junto com a dispersão): graus somados a cada tiro seguido, teto dessa soma em graus e recuperação em graus/s depois de 0,15 s sem atirar (padrão 1, 4 e 6). Rajada longa abre a mira; o primeiro tiro é sempre o mais preciso.
- **recuo** (opcional, em linha própria, antes ou depois da arma): `recuo slot recuperação x,y x,y ...`. Cada ponto `x,y` é onde a mira vai parar depois daquele tiro seguido, em graus (`x` para a direita, `y` para cima), de -45 a 45, com até 60 pontos; passado o último, a mira fica nele. A câmera sobe metade do recuo e o resto só a bala leva (estilo CS); `recuperação` é em graus/s, ao parar de atirar. Exemplo da metralhadora: sobe reto nos 5 primeiros tiros e depois puxa para a esquerda e para a direita. Erros: slot sem arma, `recuo` repetido, ponto mal formado ou fora do limite, recuperação ≤ 0.
- **cadência** em tiros/s, **recarga** em segundos, **alcance** em células; **modo** `semi` (um tiro por clique) ou `auto`.
- A munição de reserva é uma só para todas as armas.

## Catálogo de inimigos (existente)

`data/enemies.txt`: `símbolo nome textura vida velocidade dano_min dano_max cadência alcance visão precisão drop [altura largura]`. Uma linha opcional `animacao nome direções morte corpo`, antes ou depois do inimigo, descreve a folha de sprites (abaixo).

```
G soldado 10 30 1.6 4 9 0.8 8 10 0.6 A
R robo 11 60 1.0 6 12 1.2 9 12 0.5 A 1 1.25
C criatura 12 45 2.2 5 11 0.9 2 8 0.8 - 0.7 1.2
animacao soldado 8 6 6
```

- **símbolo**: letra da grade em mapas v0 (não pode repetir uma letra de `items.txt`). Mapas v1 citam o inimigo pelo **nome** (`enemy soldado 9 1`), único no catálogo.
- **velocidade** em células/s (perseguindo; patrulha anda a 40%); **cadência** em ataques/s; **alcance** do ataque e **visão** em células; **precisão** de 0 a 1 (chance de acertar de perto, cai até a metade no limite do alcance).
- **drop**: letra do item que deixa ao morrer, ou `-`.
- **altura largura** (opcional, padrão `1 1`): tamanho do inimigo em células. Altura 1 vai do chão ao teto (o olho do jogador fica a 0,7 do chão, na altura da cabeça de um inimigo de altura 1); largura escala o sprite, a área de acerto e a colisão. Inimigos baixos (ex.: criatura 0,7) exigem mirar para baixo. Altura acima de 1 atravessa o teto (aviso), já que as salas têm 1 célula de altura.
- **textura**: folha de **quadros quadrados** (qualquer tamanho; as do jogo têm 128×128). As **colunas** são os quadros, nesta ordem:

| 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 … 7+M−1 | 7+M … |
|---|---|---|---|---|---|---|---|---|
| parado | andar 1 | andar 2 | andar 3 | mirar | atirar | dor | morte (M quadros) | corpo (C quadros) |

  As **linhas** são as direções de onde o jogador vê o inimigo (com 8 direções; com 1, a folha tem só a linha de frente):

| Linha | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| Vista | de frente | 3/4 de frente, virado para a direita da tela | perfil, para a direita | 3/4 de costas, para a direita | de costas | 3/4 de costas, para a esquerda | perfil, para a esquerda | 3/4 de frente, para a esquerda |

- **animacao** (opcional): `animacao nome direções morte corpo`.
  - **direções**: `1` (sempre a mesma vista) ou `8` (o jogo escolhe a linha pelo ângulo entre para onde o inimigo olha e onde está o jogador, a cada 45°).
  - **morte**: quantos quadros de morte (1 a 30). Tocam uma vez, a 10 por segundo.
  - **corpo**: quantos quadros do corpo depois da morte (0 a 30). Ficam em laço a 8 por segundo (fumaça, poça, sangue); com 0, o inimigo fica no último quadro da morte.
  - O corpo continua virado para onde o inimigo morreu, então muda de vista quando o jogador anda em volta.
  - **Sem a linha** vale a folha antiga: 1 direção e 8 quadros (o 7 é o morto, parado). Uma folha 512×64 continua funcionando.
  - Erros: inimigo que não existe, `animacao` repetida, direções diferentes de 1 e 8, quadros fora dos limites. Folha com menos colunas do que 7 + morte + corpo: o jogo avisa e repete o último quadro.

O sprite ocupa a altura toda de uma célula (pés na linha de baixo do quadro, centro no meio). Andar alterna 1→2→3→2.

### Como criar um inimigo novo

1. Copie `images/modelo_inimigo.png` (folha-guia com as molduras rotuladas por quadro e direção, a linha do chão e o centro) e desenhe por cima, com fundo transparente. Salve como `images/inimigo_<nome>.png` e apague as guias. Pode desenhar só a primeira linha (de frente) e usar `animacao <nome> 1 ...`.
2. Registre a imagem em `data/textures.txt` com um id novo (ex.: `16 images/inimigo_lobisomem.png`).
3. Acrescente uma linha em `data/enemies.txt` com uma letra livre (ex.: `W lobisomem 16 80 2.5 8 15 1.0 1.5 9 0.7 H 1 1.3`, mais largo que um soldado) e a linha `animacao lobisomem 8 6 6` com as direções e os quadros de morte e de corpo que desenhou.
4. Coloque no mapa pelo nome (`enemy lobisomem 5 3 dir=180`) e confira com `./mapcheck --catalog data/textures.txt --items data/items.txt --enemies data/enemies.txt --weapons data/weapons.txt maps/seu_mapa.txt`.

Nada precisa ser recompilado. Comportamentos novos (voar, explodir, invocar) exigem código.

## Catálogo de sons (existente)

`data/sounds.txt`: uma linha por som, `evento arquivo` (som padrão do evento) ou `evento nome arquivo` (só para a arma, o inimigo ou o item com esse nome; vence o padrão).

```
tiro sounds/tiro_pistola.wav
tiro metralhadora sounds/tiro_metralhadora.wav
inimigo_morte robo sounds/robo_morte.wav
```

Os eventos são fixos no código (o jogo é quem sabe quando cada coisa acontece):

| Evento | Quando | Nome aceito |
|---|---|---|
| `tiro`, `recarga`, `troca`, `sem_municao` | o jogador atira, começa a recarregar, saca a arma, aperta o gatilho sem munição | arma (`weapons.txt`) |
| `inimigo_alerta`, `inimigo_tiro`, `inimigo_dor`, `inimigo_morte` | o inimigo vê o jogador, atira, leva tiro, morre | inimigo (`enemies.txt`) |
| `item` | o jogador pega um item | item (`items.txt`) |
| `porta_abre`, `porta_fecha`, `porta_trancada`, `porta_destranca` | a porta começa a abrir ou a fechar; o jogador tenta a porta trancada sem chave ou a destranca | — |
| `jogador_dor`, `jogador_morte`, `saida` | o jogador leva dano, morre, aciona a saída | — |

- **Arquivo**: WAV (PCM 8/16 bits ou float, mono ou estéreo, qualquer frequência; o jogo converte), caminho a partir da raiz do jogo e sem espaços.
- **Posição**: sons de inimigos e portas caem com a distância (metade a 4 células, mudo a partir de 24) e saem mais do lado esquerdo ou direito conforme a câmera. Os do jogador tocam no meio.
- **Volume** geral no menu de opções (VOLUME, salvo em `settings.txt`).
- Até 16 sons ao mesmo tempo; o mais antigo cede lugar.
- Erros (o jogo avisa e segue com os outros sons): linha mal formada e evento repetido. Avisos: evento desconhecido, nome que não existe no catálogo do evento e arquivo ausente. Confira com `./mapcheck ... --sounds data/sounds.txt` (com `--items`, `--enemies` e `--weapons` para conferir os nomes).
- Sem placa de som (ou com o driver recusado) o jogo abre mudo, com um aviso.
- **Trocar um som** = trocar o arquivo da linha, sem recompilar. **Som para um inimigo novo** = uma linha `inimigo_dor lobisomem sounds/uivo.wav`; sem ela, ele usa o som padrão do evento.

## Assets gerados por script

Portas, interruptor de saída, sprites de itens, folhas dos três inimigos, armas em primeira pessoa e o `modelo_inimigo.png` são pixel art **gerada por código**: `python3 scripts/gerar-assets.py` (Python puro, sem dependências, alguns segundos) recria os PNGs em `images/`. Para trocar o visual, edite o script ou substitua os PNGs mantendo os ids. Os desenhos são originais do projeto.

**Inimigos em 3D pré-renderizado** (como os sprites do Doom):
- Os três inimigos são modelos 3D montados com caixas, elipsoides e cilindros em `scripts/inimigos3d.py`. Cada um é uma função `pose(tipo, i, n)` para parado, andar, mirar, atirar, dor, morte e corpo.
- `scripts/sprites3d.py` renderiza o modelo em pixels nas 8 direções:
  - um raio por pixel, com luz em 4 tons, contorno escuro e linhas nas quinas;
  - a câmera fica a 15° acima, subindo para 24° na morte e no corpo, para a poça e o corpo no chão aparecerem;
  - o que fica no chão à frente do inimigo é levantado até encostar na base do quadro (`ground_lift`).
- Partículas (sangue, fumaça, bolhas, faíscas) são esferas que andam com o tempo. No corpo, o tempo dá a volta, então o último quadro emenda com o primeiro.
- Os três geram folhas de 2432×1024, em paralelo.
- Para um inimigo novo nesse estilo, acrescente um modelo em `POSES`/`SIZES` (largura e altura do catálogo) e a folha em `ENEMY_SHEETS` no `gerar-assets.py`.

Os sons de `sounds/` também são **sintetizados por código**: `python3 scripts/gerar-sons.py` (Python puro) recria os WAVs (22050 Hz, mono, 16 bits). Também são originais do projeto.

## Regras

- Texturas de parede quadradas e potência de 2 (64×64 ou 128×128) para estilo e desempenho; folhas de sprite em tiras de quadros de 64×64 (256×64, 512×64).
- Nomes de arquivo sem espaços em assets novos (o atual `CRVascodaGama png.png` é legado).
- Respeitar licença: só adicionar assets próprios ou com licença livre; anotar a origem em `images/CREDITS.md` (imagens) ou `sounds/CREDITS.md` (sons).

## Futuro

Importar sons (hoje entram pelo catálogo, sem editor) e modelos pela UI do editor. Fora da v1.
