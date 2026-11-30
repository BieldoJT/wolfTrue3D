#ifndef MAP_MAP_VALIDATOR_HPP
# define MAP_MAP_VALIDATOR_HPP

# include "map/catalog.hpp"
# include "map/map_data.hpp"
# include "map/map_messages.hpp"

# include <map>
# include <set>
# include <vector>

// Catálogos usados na validação. Ponteiro nulo = aquele catálogo não é conferido.
struct MapCatalogs
{
	const std::set<int>* textureIds;
	const std::map<char, ItemDef>* items;
	const std::map<char, EnemyDef>* enemies;
	const std::map<int, WeaponDef>* weapons;

	MapCatalogs();
};

// Mapas v0: troca as letras da grade (objetos Symbol) pelo item ou inimigo de mesmo símbolo nos catálogos,
// pelo nome. Letra que não está em nenhum catálogo gera aviso e some. Sem catálogos de itens/inimigos não faz nada.
// Chame depois de ler o mapa e antes de validateMap (o jogo e o mapcheck fazem isso).
void resolveMapObjects(MapData& map, const MapCatalogs& catalogs, std::vector<MapMessage>& messages);

// Regras de conteúdo do mapa (ver docs/03-formato-de-mapas.md). Retorna false se houver erro.
bool validateMap(const MapData& map, const MapCatalogs& catalogs, std::vector<MapMessage>& messages);

#endif
