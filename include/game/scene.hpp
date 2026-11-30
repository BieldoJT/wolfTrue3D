#ifndef GAME_SCENE_HPP
# define GAME_SCENE_HPP

# include "game/ecs.hpp"
# include "game/components/transform.hpp"
# include "game/components/camera.hpp"
# include "game/components/mesh_renderer.hpp"
# include "game/components/collider.hpp"
# include "game/components/door.hpp"
# include "game/components/pickup.hpp"
# include "game/components/player_stats.hpp"
# include "game/components/health.hpp"
# include "game/components/enemy.hpp"
# include "game/components/weapon_inventory.hpp"
# include "game/game_events.hpp"
# include "game/map_grid.hpp"
# include "render/mesh.hpp"

// Mundo de uma fase: entidades (ids) e uma store por tipo de componente.
class Scene
{
	private:
		Mesh cube;
		Mesh plane;
		Mesh quad;
		MapGrid mapGrid;
		GameEvents gameEvents;
		EntityId nextId;

	public:
		ComponentStore<Transform> transforms;
		ComponentStore<Camera> cameras;
		ComponentStore<MeshRenderer> meshRenderers;
		ComponentStore<Collider> colliders;
		ComponentStore<Door> doors;
		ComponentStore<Pickup> pickups;
		ComponentStore<PlayerStats> playerStats;
		ComponentStore<Health> healths;
		ComponentStore<Enemy> enemies;
		ComponentStore<WeaponInventory> weapons;

		EntityId player;	// entidade com a câmera (NO_ENTITY antes de montar o mapa)

		Scene();

		EntityId createEntity();
		void destroyEntity(EntityId id);
		// Esvazia entidades, grade e eventos (troca de mapa). As malhas continuam.
		void clear();

		Mesh& cubeMesh();
		Mesh& planeMesh();
		Mesh& quadMesh();
		MapGrid& grid();
		GameEvents& events();
};

#endif
