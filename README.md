# wolfTrue3D

FPS 3D no estilo Wolfenstein 3D (mapas em grade, portas, chaves, inimigos e tiro) em que **qualquer pessoa cria e joga os próprios mundos**. Mapas, texturas, inimigos, itens, armas e sons são **dados** (arquivos de texto e imagens), editados num editor visual separado, sem recompilar.

C++14, SDL2, OpenGL e GLM.

## Jogar

```
make deps   # só na primeira vez (Linux/WSL): instala o SDL2
make        # compila ./wolf e ./wolf-editor
./wolf      # menu de mapas; ./wolf maps/level1.txt vai direto a um mapa
```

| Tecla | Ação |
|---|---|
| WASD / mouse | andar / olhar |
| Botão esquerdo | atirar |
| R | recarregar |
| 1, 2 | trocar de arma |
| E ou espaço | abrir portas, acionar a saída |
| Ctrl | opções (sensibilidade, volume, resolução, lado da arma) e MAPAS |
| Enter / M | recomeçar / menu de mapas, nas telas de fim e de morte |
| Esc | sair |

Para Windows, gere `wolf.exe` e `wolf-editor.exe` com `make deps-win` (uma vez) e `make win`, e copie para o Windows os `.exe`, `SDL2.dll`, `data/`, `maps/`, `shaders/`, `images/` e `sounds/`, tudo na mesma pasta.

## Criar

```
./wolf-editor                 # mapa novo
./wolf-editor maps/level1.txt # editar um mapa
```

No editor você desenha paredes, escolhe texturas, importa imagens próprias (Ctrl+I ou arrastando o arquivo para a janela) e posiciona spawn, portas, chaves, itens e inimigos. A validação mostra os problemas enquanto você desenha, e F5 testa o mapa no jogo.

**Comece pelo guia: [docs/08-criando-mundos.md](docs/08-criando-mundos.md).**

## Documentação

| Doc | Assunto |
|---|---|
| [01 — Visão do jogo](docs/01-visao-do-jogo.md) | O que é o jogo e o que está fora do escopo |
| [02 — Arquitetura](docs/02-arquitetura.md) | Engine, ECS, render, som, editor |
| [03 — Formato de mapas](docs/03-formato-de-mapas.md) | O arquivo `.txt` de mapa (v1) |
| [04 — Editor](docs/04-editor.md) | O `wolf-editor` em detalhe |
| [05 — Assets](docs/05-assets.md) | Texturas, sprites, sons e catálogos de `data/` |
| [06 — Roadmap](docs/06-roadmap.md) | Fases e próximos passos |
| [07 — Convenções](docs/07-convencoes.md) | Estilo de código, commits e branches |
| [08 — Criando mundos](docs/08-criando-mundos.md) | Guia passo a passo para criadores |

## Testes

```
make test   # balística, editor, mapcheck nos mapas e catálogos, migração v0 -> v1
```
