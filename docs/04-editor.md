# 04 — Editor de mapas

O editor (`wolf-editor`) é uma ferramenta **separada** do jogo para criar e editar mapas visualmente.

```
make                       # compila ./wolf e ./wolf-editor (make editor: só o editor)
./wolf-editor              # mapa novo
./wolf-editor maps/x.txt   # abre o mapa (ou cria, se o arquivo não existir)
make win                   # wolf.exe e wolf-editor.exe para Windows
```

Rode o editor da raiz do projeto: ele lê `data/`, `shaders/` e `images/` e lista os mapas de `maps/`.

## Tecnologia (decidido)

O editor usa o **mesmo stack do jogo** (C++14, SDL2, OpenGL) e é um segundo executável. Ele reaproveita:
- a biblioteca de mapa: `loadMapFile`, `resolveMapObjects`, `validateMap`, `writeMap` e `mapCells`;
- `Window`, `TextureCatalog`, `Shader`, `Mesh` e `PixelText`.

Assim existe uma fonte só da verdade do formato. A interface é desenhada com `PixelText` e retângulos, como o menu de opções do jogo, e não há dependência nova. Ficaram de fora: uma ferramenta web ou em Python, que duplicariam o formato em outra linguagem, e o Dear ImGui, que seria uma dependência nova.

## Tela

| Área | O que tem |
|---|---|
| Barra de cima | NOVO, ABRIR, SALVAR, SALVAR COMO, DESFAZER, REFAZER, TESTAR, e o nome do arquivo (`*` = não salvo) |
| Esquerda | Ferramentas e paleta: VAZIO, PAREDE `#`, paredes `1`-`9` (com a textura do mapa), SPAWN, PORTA, PORTA TRANCADA, SAÍDA, e os inimigos e itens dos catálogos (pelo nome, com miniatura) |
| Centro | A grade, com texturas e objetos. A letra no canto marca spawn (P), porta (D), porta trancada (L) e saída (X); a barra laranja na borda mostra a direção (`dir`) |
| Direita | Propriedades do mapa: NOME, PRÓXIMO (mapas de `maps/` ou fim do jogo), LARGURA e ALTURA, as texturas (parede escolhida na paleta, chão, teto, porta, trancada, saída) e a DIREÇÃO dos objetos novos |
| Embaixo | Validação ao vivo, com erros em vermelho e avisos em amarelo. Clicar numa mensagem destaca o objeto ou a linha da grade citada |
| Rodapé | Célula sob o mouse, nas mesmas coordenadas do arquivo, e a mensagem da última ação |

## Controles

| Ação | Como |
|---|---|
| Aplicar a ferramenta com o item da paleta | botão esquerdo (arraste para pintar) |
| Apagar | botão direito: remove o objeto; sem objeto, a célula vira vazio |
| Ferramentas | **B** pincel, **G** retângulo, **F** balde (só paredes e vazio), **I** conta-gotas (pega o que está na célula) |
| Girar spawn ou inimigo | **R** com o mouse em cima (+90°) |
| Zoom | roda do mouse |
| Mover a vista | botão do meio, ou espaço + botão esquerdo |
| Novo / abrir / salvar / salvar como | **Ctrl+N** / **Ctrl+O** / **Ctrl+S** / **Ctrl+Shift+S** |
| Desfazer / refazer | **Ctrl+Z** / **Ctrl+Y** (até 100 passos; um traço do mouse conta como um passo) |
| Testar no jogo | **F5** |
| Fechar diálogo ou sair | **Esc** |

## Regras de edição

- **Um objeto por célula.**
  - Pintar um objeto em cima de parede abre a célula.
  - Pintar parede sobre um objeto apaga o objeto.
- **Spawn único:** pintar outro spawn move o spawn.
- **Tamanho:** LARGURA e ALTURA crescem e diminuem pela direita e por baixo. As células novas são paredes, e objetos que ficam fora da grade são removidos.
- **Mapa novo:** 16×12, cercado de paredes, com spawn em `1 1`.

## Arquivos

- **ABRIR** lista os `.txt` de `maps/`.
  - Mapas v0 abrem normalmente, e a barra avisa que serão salvos em v1.
  - Um mapa com erro de sintaxe não abre, e os erros aparecem no diálogo.
- **SALVAR** grava em v1 canônico com `writeMap`.
  - Mantém os comentários do topo do arquivo; os comentários do meio se perdem.
  - Salvar com erros de validação é permitido, para guardar trabalho pela metade, mas a barra avisa que o jogo ainda não abre o mapa.
- **SALVAR COMO** pede o nome (letras, números, `-` e `_`) e grava em `maps/<nome>.txt`. Se o arquivo já existir, pede confirmação.
- **Alterações não salvas:** NOVO, ABRIR e sair perguntam "descartar alterações?".

## Testar

**TESTAR** (F5) só roda sem erros de validação. Nesse caso, o editor:
- grava uma cópia em `<pasta do mapa>/.editor-teste.txt`, sem tocar no arquivo do mapa, e o `next` relativo continua valendo;
- abre o jogo em segundo plano nesse mapa: `./wolf` no Linux, `wolf.exe` no Windows, procurados na pasta atual.

O arquivo de teste está no `.gitignore`.

## Código

`include/editor/` e `src/editor/`:

| Arquivo | Papel |
|---|---|
| `editor_main.cpp` | `main` do `wolf-editor` |
| `editor_app` | Laço, painéis, ferramentas, diálogos e validação. Redesenha só quando há entrada |
| `editor_document` | Edição sobre `MapData` (célula, objeto, retângulo, balde, tamanho, girar) e desfazer/refazer por fotos. Sem SDL; testado por `tests/editor_test.cpp` no `make test` |
| `editor_input` | Mouse (três botões e roda), teclas com Ctrl e Shift, e texto digitado (`SDL_TEXTINPUT`) |
| `editor_ui` | Widgets de modo imediato (botão, texto, recorte, miniatura de textura com o shader do jogo) |
| `editor_files` | Valida o nome do "salvar como" e monta e roda o comando do jogo (listar os mapas fica em `map/map_files`, compartilhado com o menu de mapas do jogo) |

A validação roda sobre o texto que seria gravado (`writeMap` → `parseMap` → `validateMap`). Assim as linhas das mensagens batem com o arquivo e com os objetos destacados.

## Fora do escopo do editor v1

- Visualização 3D, edição de modelos, scripts e gatilhos, multicamadas.
- Importar texturas: isso é da Fase 7. Por enquanto, uma textura nova entra por `data/textures.txt`.
