#ifndef MAP_MAP_DATA_HPP
# define MAP_MAP_DATA_HPP

# include <string>
# include <vector>

// Objeto da lista do mapa (formato v1). Mapas v0 têm os objetos como letras na grade; o parser converte.
struct MapObject
{
	enum Kind
	{
		Spawn,		// "spawn col lin [dir=g]"
		Door,		// "door col lin [locked]"
		Exit,		// "exit col lin": interruptor de saída (célula sólida)
		Enemy,		// "enemy nome col lin [dir=g]" (nome em data/enemies.txt)
		Item,		// "item nome col lin" (nome em data/items.txt)
		Symbol		// letra de um mapa v0 ainda não resolvida pelos catálogos (resolveMapObjects)
	};

	Kind kind;
	int col;
	int row;
	std::string name;	// Enemy/Item: nome no catálogo
	char symbol;		// Symbol: letra da grade v0
	bool locked;		// Door: trancada (abre com chave)
	bool hasDir;		// Spawn/Enemy: direção inicial dada no mapa
	float dir;			// graus: 0 norte (linha diminuindo), 90 leste, 180 sul, 270 oeste
	int line;			// linha do arquivo

	MapObject();
	MapObject(Kind kind, int col, int row, int line);
};

// Conteúdo de um mapa já lido do arquivo, sem nada de engine (jogo e editor usam o mesmo).
struct MapData
{
	int version;				// 0 = formato antigo (sem "version"), 1 = atual
	std::string name;			// "name <texto>" (vazio = sem nome)
	std::vector<std::string> headerComments;	// comentários do topo do arquivo (a migração preserva)

	int wallTexture;			// textura de '#'
	int symbolTextures[9];		// textura de '1'-'9' (0 = sem linha "wall N <id>")
	int floorTexture;
	int ceilingTexture;
	int doorTexture;			// 'D' (0 = sem linha "door <id>")
	int lockedTexture;			// 'L' (0 = sem linha "locked <id>")
	int exitTexture;			// 'X' (0 = sem linha "exit <id>")
	std::string nextMap;		// como escrito em "next <arquivo>" (vazio = fim do jogo)
	std::string nextMapPath;	// nextMap resolvido a partir da pasta do mapa (loadMapFile)

	// Linha do arquivo onde cada diretiva apareceu (0 = ausente, usa o padrão).
	int wallLine;
	int symbolLines[9];
	int floorLine;
	int ceilingLine;
	int doorLine;
	int lockedLine;
	int exitLine;
	int nextLine;
	int versionLine;
	int nameLine;

	// Grade só com a estrutura: paredes ('#', '1'-'9') e vazio ('.' ou espaço). Num mapa v0 as letras
	// (P, D, L, X e objetos) saem daqui e viram objetos; a célula fica '.'.
	std::vector<std::string> rows;
	std::vector<int> rowLines;		// linha do arquivo de cada linha da grade
	std::vector<MapObject> objects;	// spawn, portas, saída, inimigos e itens, na ordem do arquivo

	int spawnCol;	// primeiro spawn (-1 = sem spawn)
	int spawnRow;
	float spawnDir;	// direção do primeiro spawn (graus, 0 = norte)

	MapData();
};

// Orientação de uma porta: em qual eixo a folha se estende (paredes nos dois lados desse eixo).
enum MapDoorAxis
{
	DoorAxisNone,
	DoorAxisX,	// paredes à esquerda e à direita (coluna-1 e coluna+1)
	DoorAxisZ	// paredes acima e abaixo (linha-1 e linha+1)
};

// '#' ou '1'-'9'
bool isMapWallCell(char cell);
// 'X': interruptor de saída (sólido)
bool isMapExitCell(char cell);
// Bloqueia sempre: paredes e 'X'
bool isMapSolidCell(char cell);
// 'D' porta, 'L' porta trancada
bool isMapDoorCell(char cell);
// Letras maiúsculas que não são 'P', 'D', 'L', 'X': objetos (itens de data/items.txt ou inimigos de data/enemies.txt)
bool isMapObjectCell(char cell);
// Células aceitas na grade: paredes, '.', ' ', 'P', portas, 'X' e letras de objeto
bool isMapGridChar(char cell);

// Célula como o jogo vê: parede da grade; senão 'D', 'L' ou 'X' de um objeto porta/saída; senão a célula da
// grade ('.' ou espaço). '\0' fora da grade.
char mapCellAt(const MapData& map, int col, int row);
// A grade inteira como o jogo vê (paredes + portas e saída dos objetos).
std::vector<std::string> mapCells(const MapData& map);
// Primeiro objeto do tipo na célula (0 se não houver).
const MapObject* mapObjectAt(const MapData& map, MapObject::Kind kind, int col, int row);
// Textura de uma célula sólida ou porta ('#', '1'-'9', 'D', 'L', 'X'), com os padrões de fallback.
int mapWallTextureFor(const MapData& map, char cell);
MapDoorAxis mapDoorAxis(const MapData& map, int col, int row);

#endif
