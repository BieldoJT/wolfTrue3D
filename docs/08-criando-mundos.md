# 08 — Criando mundos (guia para criadores)

Este guia é para quem quer **fazer fases**, não programar. Um mundo do wolfTrue3D é feito só de arquivos:

- os mapas em `maps/`;
- as imagens em `images/`;
- os sons em `sounds/`;
- os catálogos em `data/`.

Nada precisa ser recompilado.

## 1. Abrir o jogo e o editor

**Linux / WSL**, na pasta do projeto:

```
make deps     # só na primeira vez: instala o SDL2
make          # compila ./wolf (jogo) e ./wolf-editor (editor)
./wolf        # abre o menu de mapas
./wolf-editor # abre o editor com um mapa novo
```

**Windows:**
- Gere os `.exe` no Linux/WSL com `make deps-win` (uma vez) e `make win`.
- Copie para o Windows `wolf.exe`, `wolf-editor.exe`, `SDL2.dll` e as pastas `data/`, `maps/`, `shaders/`, `images/` e `sounds/`, tudo na mesma pasta.
- Abra o jogo e o editor **dessa pasta**: eles procuram os arquivos a partir dela.
- O TESTAR (F5) do editor abre o `wolf.exe` que está ao lado do `wolf-editor.exe`, então mantenha os dois juntos. Pode rodar direto da pasta do WSL (`\\wsl.localhost\...`) ou de uma cópia em `C:\`.

No jogo:
- **WASD** anda, o mouse olha, o **botão esquerdo** atira, **R** recarrega, **1** e **2** trocam de arma.
- **E** abre portas e aciona a saída.
- **Ctrl** abre as opções: sensibilidade, volume, resolução, lado da arma e o botão MAPAS.

## 2. Seu primeiro mapa

1. Abra `./wolf-editor`. O mapa novo tem 16×12 células, é cercado de paredes e tem o spawn (onde o jogador nasce) em `1 1`.
2. À direita, preencha **NOME**: é o que aparece no menu do jogo.
3. Desenhe paredes:
   - escolha **PAREDE #** na paleta da esquerda e pinte com o botão esquerdo;
   - o botão direito apaga;
   - **G** faz retângulos e **F** é o balde;
   - a roda dá zoom, e o botão do meio (ou espaço + arrastar) move a vista.
4. Coloque uma **SAÍDA** (o interruptor que termina a fase) numa célula encostada em parede, alcançável a partir do spawn.
5. Escolha o **CHÃO** e o **TETO** nos seletores de textura à direita.
6. **SALVAR COMO** (Ctrl+Shift+S): dê um nome, por exemplo `minha-fase`. O editor grava `maps/minha-fase.txt`.
7. **TESTAR** (F5) abre o jogo direto no mapa. Só funciona com a validação sem erros (o painel de baixo fica verde).

O mapa é um arquivo de texto legível. Pode abrir em qualquer editor de texto: o formato está em [03](03-formato-de-mapas.md).

## 3. Texturas próprias

1. Desenhe a textura. Paredes ficam melhores **quadradas, 64×64 ou 128×128**, em PNG.
2. No editor, escolha na paleta a parede que vai usar a textura (`#` ou `1`-`9`) e importe a imagem:
   - **IMPORTAR** (Ctrl+I) lista as imagens de `images/` que ainda não estão no catálogo; clique na sua;
   - ou **arraste** o arquivo de qualquer pasta para a janela do editor. Ele é copiado para `images/` com um nome sem espaços nem acentos.
3. O editor registra a imagem em `data/textures.txt` com um número novo (o **id**) e já aplica a textura na parede escolhida.
4. Para usar várias texturas de parede no mesmo mapa, pinte com `1`-`9`. Cada símbolo tem o seu seletor de textura em **TEXTURAS** quando está escolhido na paleta.
5. Anote de onde veio a imagem em `images/CREDITS.md`. Use só imagens suas ou com licença livre.

Avisos que o editor pode dar ao importar: imagem não quadrada, ou com lado fora de potência de 2. A textura funciona assim mesmo, mas pode ficar esticada.

## 4. Portas, chaves, itens e inimigos

- **PORTA**:
  - fica entre duas paredes (em cima e embaixo, ou à esquerda e à direita);
  - abre com **E** e fecha sozinha;
  - inimigos também abrem.
- **PORTA TRANCADA**: precisa da **chave** (item `chave`) para abrir. Ponha a chave num lugar alcançável antes da porta.
- **Itens** (paleta OBJETOS):
  - `municao` e `vida`;
  - `chave`;
  - `metralhadora`: a arma; se o jogador já tem, vira munição.
- **Inimigos**:
  - `soldado`: equilibrado;
  - `robo`: lento e resistente;
  - `criatura`: rápida, baixa e só ataca de perto.
- **Direção**: com o mouse em cima de um inimigo (ou do spawn), **R** gira 90°. A barra laranja na borda da célula mostra para onde ele olha. Também dá para escolher a DIREÇÃO dos objetos novos no painel da direita.
- **Um objeto por célula.** Pintar um objeto sobre uma parede abre a célula.

## 5. Campanha: uma fase depois da outra

No painel da direita, **PRÓXIMO** escolhe o mapa que vem depois da saída.
- Vida, munição e armas passam para a fase seguinte; a chave não.
- O último mapa fica sem próximo: a saída mostra a tela de fim.

No menu do jogo, todo mapa aparece e pode ser jogado sozinho. Para começar a campanha do início, escolha o primeiro mapa.

## 6. Conteúdo novo pelos catálogos

Os catálogos em `data/` são arquivos de texto, uma linha por coisa. Linhas com `//` são comentários.

| Quero... | Faço | Detalhes |
|---|---|---|
| Um inimigo novo | Folha de quadros quadrados: colunas de pose, morte e corpo, e 8 linhas de direção (ou só a de frente). Há um molde em `images/modelo_inimigo.png`. Importe a imagem e acrescente em `data/enemies.txt` a linha do inimigo e a `animacao` | [05 — Como criar um inimigo novo](05-assets.md#como-criar-um-inimigo-novo) |
| Um item novo | Sprite com fundo transparente, importe e acrescente uma linha em `data/items.txt` (efeito `ammo`, `health`, `key` ou `weapon`) | [05 — Catálogo de itens](05-assets.md#catálogo-de-itens-existente) |
| Uma arma nova | Folha de quadros em 3/4 e uma linha em `data/weapons.txt` (dano, cadência, pente, recarga, dispersão, recuo) | [05 — Catálogo de armas](05-assets.md#catálogo-de-armas-existente) |
| Trocar um som | Ponha o WAV em `sounds/` e troque o arquivo da linha do evento em `data/sounds.txt` | [05 — Catálogo de sons](05-assets.md#catálogo-de-sons-existente) |
| Um som só para o meu inimigo | Uma linha `inimigo_dor lobisomem sounds/uivo.wav` em `data/sounds.txt` (vale também para `inimigo_alerta`, `inimigo_tiro` e `inimigo_morte`) | idem |

Depois de mexer num catálogo, feche e abra o editor de novo para ele aparecer na paleta.

## 7. Conferir: validação e `mapcheck`

O painel de baixo do editor valida enquanto você desenha:
- **erros** (vermelho) impedem o jogo de abrir o mapa;
- **avisos** (amarelo) só informam.

Clicar numa mensagem destaca o lugar no mapa. Para conferir fora do editor, por exemplo todos os mapas de uma vez:

```
make mapcheck
./mapcheck --catalog data/textures.txt --items data/items.txt --enemies data/enemies.txt --weapons data/weapons.txt --sounds data/sounds.txt maps/*.txt
```

Mensagens comuns:

| Mensagem | O que fazer |
|---|---|
| mapa sem spawn | Coloque um SPAWN |
| nenhum interruptor de saída é alcançável a partir do spawn | A saída está fechada por paredes, ou só se chega a ela por uma porta trancada sem chave. Abra um caminho |
| porta sem paredes em dois lados opostos | A porta precisa de parede em cima e embaixo, ou à esquerda e à direita |
| ... em cima de parede | O objeto está numa célula de parede. Pinte o objeto de novo (o editor abre a célula) |
| textura N de ... não existe no catálogo de texturas | O id não está em `data/textures.txt`: importe a imagem pelo editor |
| inimigo/item 'x' não existe em data/... | O nome não está no catálogo (confira a grafia em `data/enemies.txt` ou `data/items.txt`) |
| grade não retangular / mapa aberto: dá para sair da grade | Deixe todas as linhas da grade com o mesmo tamanho e feche as bordas com paredes |
| próximo mapa 'x' não encontrado | O arquivo do PRÓXIMO não existe na mesma pasta do mapa |

## 8. Compartilhar o seu mundo

Para outra pessoa jogar, mande:
- os mapas (`maps/*.txt`);
- as imagens novas de `images/` e os sons novos de `sounds/`;
- os catálogos de `data/` que você mudou (`textures.txt`, `enemies.txt`, `items.txt`, `weapons.txt`, `sounds.txt`).

Ela copia tudo por cima da pasta do jogo (mesmas subpastas) e abre `./wolf`: os mapas aparecem no menu.

Cuidado com ids repetidos. Se a outra pessoa também importou texturas, os dois `textures.txt` podem ter usado o mesmo id para imagens diferentes. Nesse caso, renumere as suas linhas novas e troque os ids nos seus mapas. Um pacote de mundo que resolve isso sozinho está no backlog do [roadmap](06-roadmap.md).
