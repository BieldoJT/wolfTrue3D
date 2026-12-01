# wolfTrue3D

FPS 3D inspirado em Wolfenstein 3D, cujo diferencial é **criar mundos**: mapas em grade, paredes e assets definidos por dados, editados num **editor separado**.

Documentação detalhada em `docs/`. Leia o que for relevante à tarefa:

| Doc | Quando ler |
|---|---|
| [docs/01-visao-do-jogo.md](docs/01-visao-do-jogo.md) | Entender o que é o jogo, escopo e o que está fora dele |
| [docs/02-arquitetura.md](docs/02-arquitetura.md) | Mexer em código de engine/ECS/render |
| [docs/03-formato-de-mapas.md](docs/03-formato-de-mapas.md) | Mexer em mapas, parser ou catálogos |
| [docs/04-editor.md](docs/04-editor.md) | Trabalhar no editor de mapas |
| [docs/05-assets.md](docs/05-assets.md) | Texturas, sprites, sons, catálogos |
| [docs/06-roadmap.md](docs/06-roadmap.md) | Saber o que fazer a seguir e em que ordem |
| [docs/07-convencoes.md](docs/07-convencoes.md) | Estilo de código, commits, branches |
| [docs/08-criando-mundos.md](docs/08-criando-mundos.md) | Guia para criadores (sem programar); atualize quando mudar o editor, os catálogos ou o validador |

## Comandos

```
make deps   # instala SDL2 no sistema (GLM já vem em third_party/)
make        # compila o jogo e o editor -> ./wolf e ./wolf-editor (make editor: só o editor)
./wolf      # abre o menu de seleção de mapas (lista maps/); ./wolf maps/x.txt vai direto ao mapa
./wolf-editor [maps/x.txt]  # editor de mapas (docs/04-editor.md); Ctrl+I importa texturas para data/textures.txt
make re     # recompila do zero
make deps-win  # MinGW + SDL2 para Windows (cross-compile, 1ª vez)
make win    # gera wolf.exe + wolf-editor.exe + SDL2.dll para rodar no Windows
make mapcheck  # validador de mapas sem SDL/GL: ./mapcheck --catalog data/textures.txt --items data/items.txt --enemies data/enemies.txt --weapons data/weapons.txt [--sounds data/sounds.txt] maps/*.txt
make test   # testes da balística e do editor (tests/*_test.cpp), o mapcheck nos casos de tests/maps/, nos mapas de maps/ e nos catálogos de tests/data/ (armas, inimigos, sons), e a migração v0 -> v1
./mapcheck --catalog data/textures.txt --items data/items.txt --enemies data/enemies.txt --weapons data/weapons.txt --migrar mapa.txt  # regrava em formato v1
python3 scripts/gerar-assets.py  # recria os PNGs gerados (portas, saída, itens, armas e os inimigos 3D de scripts/inimigos3d.py) em images/
python3 scripts/gerar-sons.py    # recria os WAVs gerados em sounds/ (ligados aos eventos em data/sounds.txt)
```

Controles: WASD anda, mouse olha, botão esquerdo atira, R recarrega, 1/2 trocam de arma, E/espaço usa (portas e interruptor de saída), Ctrl abre o menu de opções (sensibilidade, volume, resolução, modo de tela, arma na direita ou esquerda; salvo em `settings.txt`, fora do git), Ctrl → MAPAS ou M (nas telas de fim e de morte) abre o menu de mapas, Enter recomeça na tela de fim ou de morte, Esc sai.

O `Makefile` lista os `.cpp` **explicitamente** em `SRC_FILES` (jogo), `EDITOR_FILES` (editor) e `MAP_FILES` (formato de mapa, usado pelos dois e pelo `mapcheck`): ao criar um arquivo novo, adicione-o lá.

## Regras do projeto

- C++14, SDL2, OpenGL via glad, GLM. Sem dependências novas sem conversar antes.
- Mundos são **dados**, não código: conteúdo novo (mapa, textura, inimigo) deve entrar por arquivo/catálogo, sem recompilar.
- O formato de mapa é compartilhado entre jogo e editor: mudou o formato, atualize `docs/03-formato-de-mapas.md` e o parser no mesmo commit.
- Siga o roadmap: não adiantar fases sem pedir. Decisões em aberto estão marcadas como **[ABERTO]** nos docs.
- Documentação e commits em português; identificadores no código seguem o que já existe.
