# 03 — Formato de mapas

Mapas são arquivos de texto em `maps/`. Devem ser legíveis, editáveis à mão e geráveis pelo editor.

## Formato atual (v1)

A grade tem só a estrutura (paredes e vazio); spawn, portas, saída, inimigos e itens ficam numa **lista de objetos** com coordenadas. Inimigos e itens são citados **pelo nome** do catálogo.

```
// comentários do topo (a migração e o editor preservam)
version 1
name Primeiro Andar
next level2.txt
wall 1
wall 1 3
wall 2 2
floor 2
ceiling 2
door_texture 4
locked_texture 5
exit_texture 6

grid
################
#..........#...#
#....#1....#...#
#....22........#
#..........###.#
#..........#...#
################
end

spawn 3 4 dir=90
door 11 3
door 14 4 locked
exit 12 5
enemy soldado 9 1 dir=180
item municao 3 2
item chave 13 1
```

### Cabeçalho

- `version 1`: obrigatório no v1 e antes da grade. Sem `version` o arquivo é lido como v0; outra versão é erro (o arquivo não é lido).
- `name <texto>`: nome do mapa, mostrado no menu de seleção de mapas (sem `name`, o menu mostra o arquivo).
- `next <arquivo>`: próximo mapa, **relativo à pasta deste mapa**. Sem `next`, acionar a saída encerra o jogo (tela de fim).
- `wall <id>`: textura de `#`; `wall <1-9> <id>`: textura das paredes de símbolo `1`-`9`. Símbolo sem linha `wall` usa a textura de `#` (aviso).
- `floor <id>` / `ceiling <id>`: chão e teto (padrão `1`; a textura se repete uma vez por célula).
- `door_texture <id>` / `locked_texture <id>` / `exit_texture <id>`: texturas da porta, da porta trancada e do interruptor de saída. Sem a linha, porta e saída usam a textura de `#` e a trancada a de `door_texture` (ou `#`), com aviso. (No v0 essas diretivas se chamavam `door`, `locked` e `exit`; no v1 esses nomes são dos objetos.)
- Ids vêm de `data/textures.txt`.

### Grade

- Entre `grid` e `end` (uma grade por mapa). Só `#` (parede), `1`-`9` (parede com textura própria), `.` ou espaço (vazio). Letras na grade são erro: no v1 elas vão para a lista.
- A grade deve ser retangular e fechada por paredes (aviso se não for).

### Objetos

Coordenadas em `coluna linha` da grade, **a partir de 0** no canto de cima à esquerda (`spawn 3 4` = 4ª coluna, 5ª linha). Cada objeto ocupa uma célula vazia da grade.

| Objeto | Sintaxe | O que é |
|---|---|---|
| spawn | `spawn <col> <lin> [dir=graus]` | onde o jogador nasce (exatamente um; extras são ignorados com aviso) |
| porta | `door <col> <lin> [locked]` | abre com **E**/espaço, fica aberta 4 s e fecha; `locked` só abre depois de pegar uma chave. Precisa de paredes em dois lados opostos, que definem para onde a folha desliza |
| saída | `exit <col> <lin>` | interruptor de saída: a célula vira sólida; encoste e aperte **E** para ir ao `next` |
| inimigo | `enemy <nome> <col> <lin> [dir=graus]` | nome em `data/enemies.txt` (hoje `soldado`, `robo`, `criatura`) |
| item | `item <nome> <col> <lin>` | nome em `data/items.txt` (hoje `municao`, `vida`, `chave`, `metralhadora`) |

- **`dir=graus`** (spawn e inimigo): para onde começa olhando. `0` norte (para cima na grade), `90` leste, `180` sul, `270` oeste. Sem `dir`, o jogador olha para o norte e o inimigo para um lado qualquer.
- Parâmetros `chave=valor` desconhecidos geram aviso e são ignorados (reservados para versões futuras).
- Linhas que começam com `//` são comentários; diretiva desconhecida gera aviso e é ignorada.

### Validação

Mensagens no formato `arquivo:linha: erro|aviso: texto`. **Erro** impede o carregamento; **aviso** só informa. As regras de conteúdo valem para v0 e v1 (no v0, "objeto" é a letra da grade).

| Tipo | Regra |
|---|---|
| erro | Arquivo não abre; mapa sem grade; `grid` sem `end`; segunda grade; `version` depois da grade ou diferente de 1 |
| erro | Caractere inválido na grade (no v1, letras também) |
| erro | Diretiva de textura sem id inteiro maior que zero, símbolo fora de `1`-`9`, `next`/`name` vazios; no v1, `door <id>`/`exit <id>`/`locked <id>` (nomes antigos) |
| erro | Objeto com argumentos faltando, coordenada que não é inteiro ≥ 0 ou `dir=` que não é número |
| erro | Nenhum spawn |
| erro | Objeto fora da grade ou em cima de parede; porta ou saída na mesma célula de outro objeto |
| aviso | Texto extra depois do id; diretiva desconhecida; diretiva repetida (vale a última); parâmetro `chave=valor` desconhecido; `locked`/`dir` em objeto que não os aceita |
| aviso | Mais de um spawn (vale o primeiro); dois objetos que não são porta/saída na mesma célula |
| aviso | Grade não retangular; mapa aberto (do spawn dá para sair da grade) |
| aviso | Id de textura fora de `data/textures.txt`; símbolo `1`-`9` sem `wall N <id>` (ou `wall N` sem uso); `#` sem `wall <id>` |
| aviso | Porta, porta trancada ou saída sem a linha de textura (ou a linha sem objeto) |
| aviso | Porta sem paredes em dois lados opostos |
| aviso | Inimigo ou item fora do catálogo (no v0, letra que não é item nem inimigo): o objeto é ignorado |
| aviso | Sprite de item ou inimigo fora do catálogo de texturas; item `weapon` com slot inexistente; `drop` de inimigo que não é item |
| aviso | Porta trancada sem nenhuma chave no mapa; nenhuma saída alcançável a partir do spawn (portas contam como passagem) |
| aviso | `next` sem saída no mapa, ou arquivo de `next` não encontrado |

Para conferir mapas sem abrir o jogo: `make mapcheck` e `./mapcheck --catalog data/textures.txt --items data/items.txt --enemies data/enemies.txt --weapons data/weapons.txt maps/*.txt`. Casos de teste em `tests/maps/` (`make test`, que também roda os testes da balística do tiro e confere a migração).

### Migração e gravação

- `./mapcheck --catalog data/textures.txt --items data/items.txt --enemies data/enemies.txt --weapons data/weapons.txt --migrar mapa.txt [...]` regrava cada mapa sem erro em **v1 canônico** (no lugar; com `--saida pasta`, numa pasta). Precisa de `--items` e `--enemies` para trocar letras por nomes. Mapa com erro não é gravado.
- Canônico: comentários do topo, cabeçalho, grade e objetos na ordem spawn, portas, saída, inimigos, itens. Comentários do meio do arquivo se perdem. Regravar um mapa v1 canônico dá o mesmo arquivo (o `make test` confere isso para `maps/`).
- O gravador (`writeMap`) é o mesmo que o editor vai usar.

## Formato antigo (v0, legado)

Mapas sem `version` são v0: os objetos são letras na grade. Continuam carregando (o parser converte as letras em objetos na memória), e `mapcheck --migrar` regrava o arquivo em v1. Não crie mapas novos em v0.

```
// comentário
wall 1
floor 1
ceiling 1
door 4
locked 5
exit 6
next level2.txt
##############
#..........#X#
#....##....#.#
#..P..A..H.L.#
#####D########
#..K.#########
##############
```

- Linhas começando com `//` são comentários.
- `wall <id>`: textura das paredes, id do catálogo `data/textures.txt`.
- `floor <id>` / `ceiling <id>`: textura do chão e do teto (ids do catálogo; opcionais, padrão `1`). A textura se repete uma vez por célula.
- `wall <símbolo> <id>`: textura das paredes de símbolo `1`-`9` (várias texturas no mesmo mapa). Símbolo sem linha `wall` usa a textura de `#` e gera aviso.
- `door <id>` / `locked <id>` / `exit <id>`: texturas da porta `D`, da porta trancada `L` e do interruptor de saída `X`. Sem a linha, `D` e `X` usam a textura de `#` e `L` a de `door` (ou `#`), com aviso.
- `next <arquivo>`: próximo mapa, **relativo à pasta deste mapa** (`next level2.txt`). Sem `next`, acionar o `X` encerra o jogo (tela de fim).
- Grade: `#` parede (textura de `wall <id>`), `1`-`9` parede com textura própria, `.` ou espaço vazio, `P` spawn do jogador.
- `D` porta (abre com **E**/espaço, fica aberta 4 s e fecha sozinha), `L` porta trancada (abre só depois de pegar uma chave), `X` interruptor de saída (parede: encoste e aperte **E** para ir ao `next`). Portas precisam de paredes em dois lados opostos, que definem para onde a folha desliza.
- Outras letras maiúsculas (exceto `P`, `D`, `L`, `X`) são **objetos**: itens de `data/items.txt` ou inimigos de `data/enemies.txt` (ver [05](05-assets.md)). Hoje: `A` munição, `H` vida, `K` chave, `M` metralhadora; `G` soldado (o padrão nos mapas), `R` robô, `C` criatura. Uma letra não pode estar nos dois catálogos.
- Linhas que começam com letra minúscula são diretivas; diretiva desconhecida gera **aviso** e é ignorada (a grade nunca tem minúsculas).

### Validação

Mensagens no formato `arquivo:linha: erro|aviso: texto`. **Erro** impede o carregamento; **aviso** só informa.

| Tipo | Regra |
|---|---|
| erro | Arquivo não abre |
| erro | Mapa sem grade |
| erro | Caractere inválido na grade |
| erro | `wall`/`floor`/`ceiling`/`door`/`locked`/`exit` sem id inteiro maior que zero, símbolo fora de `1`-`9`, ou `next` sem arquivo |
| erro | Nenhum spawn `P` |
| aviso | Texto extra depois do id (ignorado) |
| aviso | Diretiva desconhecida (ignorada) |
| aviso | Diretiva repetida (vale a última) |
| aviso | Mais de um `P` (vale o primeiro) |
| aviso | Grade não retangular |
| aviso | Mapa aberto: do spawn dá para andar até fora da grade |
| aviso | Id de textura que não existe em `data/textures.txt` |
| aviso | Símbolo `1`-`9` sem `wall N <id>` (usa a textura de `#`), ou `wall N` sem uso na grade |
| aviso | `#` na grade sem linha `wall <id>` (usa a textura 1) |
| aviso | `D`/`L`/`X` sem a linha `door`/`locked`/`exit`, ou a linha sem uso na grade |
| aviso | Porta sem paredes em dois lados opostos |
| aviso | Letra que não é item nem inimigo nos catálogos (célula fica vazia) |
| aviso | Sprite de item ou inimigo fora do catálogo de texturas |
| aviso | Item `weapon` com slot que não existe em `data/weapons.txt`; `drop` de inimigo que não é item |
| aviso | `L` no mapa sem nenhum item de efeito `key` |
| aviso | Nenhum `X` alcançável a partir do spawn (portas contam como passagem) |
| aviso | `next` sem `X` na grade, ou arquivo de `next` não encontrado |

## Onde fica o código

Biblioteca de formato em `include/map/` e `src/map/`, só com a biblioteca padrão (sem SDL/OpenGL), usada pelo jogo, pelo `mapcheck` e, no futuro, pelo editor:

- `map_data` — `MapData` (grade só com a estrutura + `MapObject`s) e `mapCellAt`/`mapCells`, a grade como o jogo vê (paredes + portas e saída dos objetos).
- `map_parser` — `loadMapFile`/`parseMap`: sintaxe v1 e v0 → `MapData` (no v0, as letras viram objetos).
- `map_validator` — `resolveMapObjects` (letras v0 → nomes dos catálogos) e `validateMap` (regras de conteúdo).
- `map_writer` — `writeMap`: grava em v1 canônico (migração e editor).
- `catalog` — `readTextureCatalog`, `readItemCatalog`, `readEnemyCatalog`, `readWeaponCatalog` e `checkCatalogSymbols`: lê os catálogos de `data/` sem carregar imagens.
- `map_messages` — `MapMessage` (erro/aviso + linha) e impressão.

