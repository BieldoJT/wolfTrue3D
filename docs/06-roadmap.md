# 06 — Roadmap

Marque `[x]` ao concluir. Cada fase deve terminar jogável/testável. Não adiantar fases sem alinhar.

## Fase 0 — Base (feito)

- [x] Janela SDL2 + contexto OpenGL
- [x] Shaders, malha de cubo, texturas
- [x] Câmera FPS com mouse look livre  (modo relativo nativo do SDL)
- [x] Menu de opções (Ctrl): sensibilidade do mouse, volume, resolução, modo de tela (janela, janela sem borda, tela cheia) e lado da arma (direita/esquerda), salvos em `settings.txt`
- [x] Mapa em grade carregado de arquivo + catálogo de texturas
- [x] Colisão do jogador com paredes
- [x] `make deps` e GLM vendido

## Fase 1 — Mundo sólido

- [x] Chão e teto renderizados (`floor`/`ceiling` no mapa)
- [x] Várias texturas de parede no mesmo mapa (símbolos `1`-`9`)
- [x] Jogo aceita mapa por argumento (`./wolf <mapa>`)
- [x] Parser com validação e avisos (ver [03](03-formato-de-mapas.md))
- [x] Extrair parser para biblioteca compartilhada (`map/` + ferramenta `mapcheck`)

## Fase 2 — Interação

- [x] Portas (abrem/fecham)
- [x] Itens coletáveis (munição, vida, chaves)
- [x] Saída de fase e troca de mapa
- [x] HUD mínimo (vida, munição)

## Fase 3 — Combate

- [x] Arma hitscan com tiro, recarga e cadência
- [x] Sprites billboard para inimigos
- [x] Vida e dano (jogador e inimigos)
- [x] IA simples: patrulhar, ver o jogador, perseguir, atirar
- [x] Catálogos `enemies`, `items`, `weapons` (e migração para ECS por tipo)

## Fase 4 — Tiro tático (base para multiplayer)

Trocar o tiro "acerta onde a mira aponta" por um modelo de **bala com direção**, no estilo Counter-Strike/Valorant: a arma tem dispersão e recuo próprios, a precisão depende do que o jogador está fazendo, e cada tiro vira um comando que pode ser repetido igual em outra máquina (pré-requisito para multiplayer).

- [x] Imprecisão ao andar com mira dinâmica (a mira abre ao andar e fecha ao parar; dispersão por arma no `weapons.txt`)
- [x] Tiro como comando com direção (origem, direção, instante, arma), separado da entrada, pronto para ir pela rede
- [x] Dispersão determinística por semente do tiro (cliente e servidor calculam o mesmo desvio)
- [x] Padrão de recuo por arma (spray) e recuperação; primeiro tiro preciso
- [x] Imprecisão ao atirar em sequência (dispersão acumulada por tiro, com teto e recuperação por arma)
- [ ] Imprecisão ao pular/agachar/cair (quando existirem)
- [x] Registro de acerto preparado para servidor autoritativo (histórico de posições para compensar latência)
- [x] Parâmetros de recuo e recuperação no `weapons.txt`

## Fase 5 — Formato v1 de mapa

- [x] Lista de objetos no mapa (inimigos, itens, portas, saída)
- [x] Versionamento e migração de mapas v0
- [x] Fechar o formato e atualizar [03](03-formato-de-mapas.md)

## Fase 6 — Editor

- [x] Decidir tecnologia do editor ([04](04-editor.md))
- [x] Grade 2D com pincel e paleta de texturas
- [x] Posicionar objetos
- [x] Salvar/abrir, validar, desfazer
- [x] Botão "Testar" no jogo

## Fase 7 — Polimento e criação (feito)

- [x] Menu de seleção de mapas (`./wolf` sem argumento, botão MAPAS das opções e tecla M nas telas de fim e de morte)
- [x] Sons básicos (catálogo `data/sounds.txt` por evento com sobrescrita por arma/inimigo/item, som posicional, volume nas opções)
- [x] Importar texturas próprias pelo editor (IMPORTAR lista `images/`; arrastar copia e registra no `data/textures.txt`)
- [x] Documentação para criadores (como fazer seu mundo): [08](08-criando-mundos.md) e o `README.md`

## Fase 8 — Visual dos inimigos e armas

- [x] Folha de inimigo com 8 direções e quadros de morte e de corpo (linha `animacao` no `enemies.txt`; folhas antigas continuam valendo)
- [x] Sprites 3D pré-renderizados dos inimigos (8 direções, morte e corpo animado: sangue do soldado, fumaça do robô, poça borbulhando do slime)
- [x] Pistola com o cabo visível (cabo quadriculado, guarda-mato, indicador no gatilho e base do pente)

## Depois (backlog)

Pacotes de mundo compartilháveis, modelos 3D e sons importáveis, edição in-game, multiplayer.

## Ordem sugerida

A Fase 1 destrava tudo (formato + parser compartilhado). O tiro tático (4) vem logo depois do combate (3), enquanto ele está fresco, e prepara a base do multiplayer. O editor (6) depende do formato v1 (5).
