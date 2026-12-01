# 02 — Arquitetura

## Visão geral

Executáveis (alvo):

- `wolf` — o jogo.
- `wolf-editor` — o editor de mapas (separado, ver [04-editor.md](04-editor.md)).

Ambos compartilham uma **biblioteca de formato de mapa** (parser/serializador + catálogos), para nunca divergirem.

## Camadas atuais (`include/` e `src/`)

| Pasta | Responsabilidade |
|---|---|
| `app/` | Ciclo de vida: init, loop principal, encerramento; `Settings` (opções do jogador em `settings.txt`) |
| `map/` | Biblioteca de formato: parser, validador, catálogos (texturas, itens, inimigos, armas) e `MapFiles` (listar os mapas de uma pasta), sem SDL/GL (compartilhada com `mapcheck` e o editor) |
| `platform/` | Janela SDL2 (resolução e modo: janela, janela sem borda, tela cheia), entrada (teclado/mouse) e `Audio` (SDL2 puro, mixer próprio) |
| `render/` | `Shader`, `Mesh`, `Texture` — wrappers de OpenGL |
| `game/` | `Scene` e `ComponentStore` (ECS por tipo), `MapGrid`, `GameEvents`, `Combat` (linha de visão, raios, dano), `PlayerLoadout` |
| `game/components/` | `Transform`, `Camera`, `MeshRenderer`, `Collider`, `Door`, `Pickup`, `PlayerStats`, `Health`, `Enemy`, `WeaponInventory` |
| `game/systems/` | `CameraSystem`, `MapBuildSystem`, `InteractionSystem`, `WeaponSystem`, `EnemySystem`, `DoorSystem`, `PickupSystem`, `RenderSystem` |
| `ui/` | `PixelText` (retângulos e fonte 5×7 via scissor), `Hud`, `OptionsMenu`, `MapMenu` (seleção de mapas) |

## Modelo de entidades

**ECS por tipo** (`include/game/ecs.hpp`): a entidade é só um número (`EntityId`) e cada tipo de componente vive na sua `ComponentStore<T>` — vetor denso + dono de cada item + índice esparso por id (`add`, `get`, `has`, `remove` com swap, `at(i)`/`ownerAt(i)` para percorrer). Componentes são structs sem lógica; sistemas percorrem a store que interessa e buscam os outros componentes com `get(id)`.

`Scene` guarda as stores (públicas), `player` (id do jogador), as malhas compartilhadas (cubo, plano, quad de sprite), o `MapGrid` e os `GameEvents` (mensagem do HUD e pedido de saída de fase). Cuidado: `add` pode realocar a store, então não guarde ponteiros da mesma store entre dois `add` (o `EnemySystem` cria os drops só depois do laço por isso).

Fluxo atual:

1. `App` lê os catálogos de texturas, itens, inimigos e armas. Sem mapa no argumento, abre o `MapMenu`: ele lista `maps/` (`MapFiles::listMaps`), valida cada mapa e mostra o `name`; os que têm erro aparecem em vermelho e não abrem. Com o mapa escolhido (ou vindo do argumento), chama `loadMapFile` + `validateMap` (módulo `map/`) e imprime erros/avisos; com erro, um mapa do argumento encerra o jogo e um do menu só mostra o erro na tela.
2. `MapBuildSystem` recebe o `MapData` validado, preenche o `MapGrid` da `Scene` e cria chão, teto, um cubo por parede/`X`, uma folha fina por porta (`Door`), um sprite por item (`Pickup`), um sprite animado por inimigo (`Enemy` + `Health` + `Collider`) e o jogador (`Camera`, `Collider`, `PlayerStats`, `Health`, `WeaponInventory`, vindos do `PlayerLoadout`).
3. A cada quadro (pausado com o menu aberto): `CameraSystem` move o jogador (paredes, portas fechadas e inimigos vivos bloqueiam); `InteractionSystem` usa portas/interruptor com E; `WeaponSystem` cuida de tiro hitscan, recuo, cadência, pente, recarga e troca; `EnemySystem` roda a IA, a dor, a morte e os drops; `HistorySystem` grava a posição dos inimigos no relógio da cena (`Scene::time`, que só anda com o jogo rodando); `DoorSystem` anima as portas; `PickupSystem` coleta itens.
4. `RenderSystem` desenha o mundo (sprites giram em Y e mostram o quadro da folha; inimigos de 8 direções mostram a linha da vista) e por cima a arma na mão; `Hud` desenha barra, mira, borda de dano e mensagens.
5. Se `GameEvents::exitRequested`, a `App` carrega o `next` do mapa (vida, munição e armas passam de fase, a chave zera) ou mostra a tela de fim. Vida 0 → tela "VOCE MORREU"; Enter recarrega a fase com o `PlayerLoadout` de entrada. Nas telas de fim e de morte, M abre o menu de mapas; o botão MAPAS do menu de opções também (com a fase pausada e VOLTAR). Escolher um mapa começa um jogo novo nele, e a tela de fim recomeça dele.

## Som

Os sistemas não tocam som: pedem com `GameEvents::play(evento, nome)` (som do jogador) ou `playAt(evento, nome, x, z)` (inimigos e portas), e a `App` toca a lista a cada quadro com o `Audio`, logo depois dos sistemas e antes da troca de fase (que limpa os eventos). Assim a lógica continua sem SDL e um servidor poderia mandar os mesmos eventos. O `Audio` abre o aparelho em float estéreo, carrega os WAVs do `data/sounds.txt` com `SDL_LoadWAV` convertidos para mono na frequência do aparelho e mistura até 16 vozes no callback do SDL, com ganho por lado (pan de potência constante pelo vetor "direita" da câmera) e por distância. Sem aparelho, fica mudo. Lista de eventos e formato em [05](05-assets.md).

## Combate

- **Arma (hitscan)**: raio do centro da tela na direção do olhar (com pitch), desviado dentro de um cone de dispersão pela semente do tiro (ver "Tiro tático" abaixo). A dispersão vai de `dispersão_parado` a `dispersão_andando` conforme `WeaponInventory::moveBlend` (sobe rápido ao andar, cai devagar ao parar), mais a dispersão acumulada por tiros seguidos (`WeaponInventory::bloom`: cada tiro soma `dispersão_por_tiro` até `dispersão_máxima`; após 0,15 s sem atirar cai `recuperação` graus/s). O primeiro tiro usa a dispersão de antes dele, então é o mais preciso. A mira do HUD abre na mesma medida (graus → pixels pelo FOV). Acerta o primeiro inimigo vivo (cilindro vertical, raio 0,3) antes da primeira parede/porta fechada/chão/teto. Dano entre `dano_min` e `dano_max`, rolado pela semente do tiro. "semi" atira um tiro por clique, "auto" enquanto segura. Pente vazio recarrega sozinho se houver reserva. Trocar de arma é animado (0,4 s: a atual desce, a nova sobe; não atira nem recarrega nesse tempo) e cancela a recarga em andamento ("RECARGA CANCELADA"). Todo tiro alerta inimigos num raio de 8 células.
- **Tiro tático (Fase 4, base para multiplayer)**: as peças puras ficam em `game/ballistics.*` (só biblioteca padrão e GLM; testadas por `tests/ballistics_test.cpp` no `make test`).
  - **Comando de tiro**: cada tiro vira um `Ballistics::ShotCommand` (atirador, arma, origem, direção da mira já com o recuo, dispersão, instante e semente), separado da entrada. `WeaponSystem::resolveShot(scene, comando, arma)` resolve só com o comando e a cena: é o que um servidor rodaria. `encodeShot`/`decodeShot` passam o comando para uma linha de texto com ida e volta exata, e a `Scene` guarda os últimos 32 em `shotLog`.
  - **Semente**: `semente = hash(sessionSeed, atirador, nº do tiro)`, com `sessionSeed` sorteado ao carregar a fase (num jogo em rede viria do servidor). A dispersão e o dano saem de `Ballistics::hash` (splitmix32), nunca de `rand`, então duas máquinas com o mesmo comando acertam o mesmo ponto e dão o mesmo dano.
  - **Recuo estilo CS**: a arma segue um padrão fixo (linha `recuo` no `weapons.txt`). O 1º tiro sai preciso, e depois de cada tiro o recuo vai para o próximo ponto. A câmera mostra só metade (`VIEW_KICK = 0.5`) e a bala leva o resto, então o jogador compensa puxando o mouse para baixo. Parando de atirar (0,15 s depois do momento em que o próximo tiro já podia sair), o recuo e a câmera voltam a `recuperação` graus/s; atirar de novo no meio da volta continua o padrão de onde a mira está. Sem linha `recuo`, a arma não tem recuo. A dispersão aleatória (parado/andando e acumulada) continua por cima do padrão.
  - **Registro de acerto com compensação de latência**: os inimigos têm `PositionHistory` (as últimas 64 posições com o instante, gravadas pelo `HistorySystem`). O tiro testa cada alvo onde ele estava no `time` do comando, interpolando, até `MAX_REWIND = 0,25 s` atrás. No jogo local o instante é o atual, então nada muda; quando o comando vier de outra máquina, o servidor acerta onde o cliente viu.
- **Altura e tamanho**: o olho do jogador fica em `y = 0,2` (`Combat::EYE_HEIGHT`, chão em −0,5 e teto em 0,5), na altura da cabeça de um inimigo de altura 1, para os inimigos não parecerem gigantes. Cada inimigo tem `altura`/`largura` no catálogo: o sprite é escalado com os pés no chão, e o cilindro de acerto (raio 0,3 × largura, topo em 90% da altura) e a colisão acompanham. Colisão e movimento continuam só em X/Z.
- **IA** (`EnemySystem`): *patrulha* (anda devagar perto de onde nasceu) → *vê* o jogador (distância ≤ visão, ângulo ≤ 75° da direção em que anda, ou já alertado, e linha de visão livre) → *persegue* (BFS na grade a cada 0,5 s; abre portas comuns no caminho) → *mira* 0,35 s → *atira* (chance = precisão × (1 − 0,5 × distância/alcance)). Levar tiro causa *dor* (0,25 s) e alerta. Morto vira cadáver sem colisão e solta o `drop`.
- **Sprites por folha**: o vertex shader recorta a textura com `uvRect`; `MeshRenderer.frame` escolhe a coluna e `MeshRenderer.rows` diz quantas linhas (direções) a folha tem. Inimigos: quadros quadrados, colunas contadas pela textura (`frameCount = 0`: largura ÷ (altura ÷ linhas)). Com 8 direções, a linha sai de `spriteDirection` (`include/game/sprite_direction.hpp`, testada em `tests/sprite_test.cpp`): o ângulo entre `MeshRenderer.facing` (copiado de `Enemy::facing` a cada quadro) e a direção inimigo→câmera, a cada 45°. Na morte o `EnemySystem` toca os quadros de morte a 10/s e depois o corpo em laço a 8/s (`EnemyDef::deathFrames/corpseFrames`, da linha `animacao`); o corpo mantém o `facing` da hora da morte; arma na mão: quadros quadrados em quantidade lida da imagem (largura ÷ altura: parada, tiro, recuo e o resto de recarga; as do jogo têm 12 de 128 px), desenhada em projeção ortográfica sem teste de profundidade. Os desenhos são em 3/4 para a mão direita, com o cano apontando para a mira; a ponta do cano (convenção do desenho, `MUZZLE_COL`/`MUZZLE_ROW`) fica 10% da altura abaixo da mira e 7% ao lado. Com a opção "arma na esquerda" a posição é espelhada em torno do centro da tela e o desenho é invertido com escala X negativa. O balanço ao andar é multiplicado por `moveBlend`, então a arma volta ao lugar aos poucos ao parar (~0,7 s). Na recarga os quadros dividem o tempo de recarga da arma; o movimento (inclinar, erguer, mão de apoio) está no próprio desenho.

## Decisões de arquitetura

- **ECS por tipo** (decidido na Fase 3): stores separadas por componente em vez da antiga `Entity` com flags `hasX`. Sistemas novos só precisam da store que usam; componente novo = struct + store na `Scene` + linha em `destroyEntity`/`clear`.
- **Mundo = grade + entidades**: a grade define paredes; objetos (spawn, portas, saída, inimigos, itens) vêm da lista de objetos do mapa v1 (`MapData::objects`; mapas v0 têm letras na grade, que o parser converte). O `MapBuildSystem` monta a grade do motor com `mapCells` (paredes + portas e saída) e cria inimigos e itens pelo nome no catálogo, com a direção inicial de `dir`.
- **Dados antes de código**: texturas, tipos de inimigo e itens vêm de catálogos em `data/`.
- **Render de paredes**: hoje um cubo por célula. Se virar gargalo, fundir faces visíveis numa malha só por mapa **[ABERTO]**.
- **Sprites**: itens e inimigos são billboards: quad vertical girado só em Y para a câmera, PNG com transparência descartada no fragment shader (alfa < 0,5). Em sprites (`billboard`, folhas e arma na mão) o shader prende a coordenada dentro do quadro com meia textura de margem (`clampToRect`): com `GL_REPEAT` e filtro linear a borda do quadro misturava o lado oposto da imagem e, em alguns drivers, aparecia um risco escuro (ex.: acima da arma). Sem ordenação por profundidade, já que não há semitransparência.
- **Portas**: folha fina (0,1) no meio da célula que desliza para dentro da parede vizinha; passável a partir de 90% aberta e não fecha com o jogador na célula.
- **Opções e janela**: `Settings` é carregado antes da `Window`, que já nasce com a resolução/modo salvos. O `OptionsMenu` (Ctrl) muda a sensibilidade e o lado da arma (direita/esquerda) na hora e a resolução/modo só ao APLICAR (`Window::applyVideo`); grava `settings.txt` ao aplicar e ao fechar. "Janela sem borda" usa `SDL_WINDOW_FULLSCREEN_DESKTOP` (resolução do monitor); "tela cheia" usa `SDL_WINDOW_FULLSCREEN` com o modo de vídeo mais próximo. Com o menu aberto o jogo fica pausado.
- **Viewport**: `RenderSystem` refaz o `glViewport` a cada quadro com o tamanho em pixels (`SDL_GL_GetDrawableSize`), então redimensionar ou trocar de modo não distorce a imagem. HUD e menus usam o mesmo tamanho em pixels; o menu converte o mouse de coordenadas de janela para pixels.
- **UV do cubo**: as quatro faces laterais mostram a textura de pé e sem espelhar quando vistas de fora (necessário para texturas com texto, como o interruptor de saída).

## Dependências

C++14, SDL2 (sistema, via `make deps`), glad e stb_image (em `include/`/`src/`), GLM (em `third_party/`).

## Editor de mapas

`wolf-editor` é um segundo executável (`src/editor/`, lista `EDITOR_FILES` no `Makefile`). Ele usa a mesma biblioteca de mapa (`src/map/`), `Window`, `TextureCatalog`, `Shader`, `Mesh` e `PixelText`, mas tem a sua própria entrada (`EditorInput`), sem ECS nem `Scene`. A edição fica em `EditorDocument`, sem SDL e testado por `tests/editor_test.cpp`, assim como a importação de texturas (`EditorFiles`: copiar a imagem e acrescentar a linha no `data/textures.txt`; o `TextureCatalog::add` carrega a textura nova sem reler o catálogo). Detalhes em [04](04-editor.md).
