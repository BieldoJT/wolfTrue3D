#ifndef GAME_MAP_BUILD_SYSTEM_HPP
# define GAME_MAP_BUILD_SYSTEM_HPP

# include "game/ecs.hpp"
# include "map/catalog.hpp"

# include <map>

class Scene;
struct MapData;
struct PlayerLoadout;

// Monta a cena (chão, teto, paredes, portas, saída, itens, inimigos e jogador) a partir de um mapa validado.
class MapBuildSystem
{
	public:
		void build(Scene& scene, const MapData& map, const std::map<char, ItemDef>& items,
			const std::map<char, EnemyDef>& enemies, const PlayerLoadout& loadout);
		// Item solto no chão (usado também pelo drop dos inimigos).
		static EntityId spawnItem(Scene& scene, const ItemDef& item, float x, float z);
};

#endif
