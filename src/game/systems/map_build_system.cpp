#include "game/systems/map_build_system.hpp"
#include "game/combat.hpp"
#include "game/player_loadout.hpp"
#include "game/scene.hpp"
#include "map/map_data.hpp"

#include <cmath>

namespace
{
	const float CELL = 1.0f;
	const float DOOR_THICKNESS = 0.1f;
	const float ITEM_SIZE = 0.5f;

	EntityId addBlock(Scene& scene, float x, float z, int textureId)
	{
		EntityId id = scene.createEntity();
		Transform& t = scene.transforms.add(id);
		t.position = glm::vec3(x, 0.0f, z);
		t.scale = glm::vec3(1.0f);
		MeshRenderer& r = scene.meshRenderers.add(id);
		r.mesh = &scene.cubeMesh();
		r.textureId = textureId;
		return id;
	}

	void spawnEnemy(Scene& scene, const EnemyDef& def, const MapObject& object)
	{
		int col = object.col;
		int row = object.row;
		EntityId id = scene.createEntity();
		Transform& t = scene.transforms.add(id);
		// Pés no chão (-0.5); altura 1 vai do chão ao teto. Largura e altura vêm do catálogo.
		t.position = glm::vec3(static_cast<float>(col) * CELL, -0.5f + def.height * 0.5f, static_cast<float>(row) * CELL);
		t.scale = glm::vec3(def.width, def.height, 1.0f);
		MeshRenderer& r = scene.meshRenderers.add(id);
		r.mesh = &scene.quadMesh();
		r.textureId = def.textureId;
		r.billboard = true;
		r.frameCount = 0;	// quadros contados pela textura (folha antiga de 8 ou nova com morte e corpo)
		r.rows = def.directions;
		Collider& c = scene.colliders.add(id);
		c.radius = Combat::ENEMY_RADIUS * def.width;
		scene.healths.add(id, Health(def.health));
		Enemy& e = scene.enemies.add(id);
		e.def = def;
		e.homeCol = col;
		e.homeRow = row;
		e.lastHp = def.health;
		// dir do mapa: 0 = norte (-Z), 90 = leste (+X). Sem dir, começa virado para um lado qualquer.
		e.facing = object.hasDir ? glm::radians(object.dir - 90.0f) : Combat::random01() * 6.2831853f;
		e.sightTimer = Combat::random01() * 0.2f;
		scene.histories.add(id).push(scene.time, t.position);
	}
}

EntityId MapBuildSystem::spawnItem(Scene& scene, const ItemDef& item, float x, float z)
{
	EntityId id = scene.createEntity();
	Transform& t = scene.transforms.add(id);
	t.position = glm::vec3(x, -0.5f + ITEM_SIZE * 0.5f, z);
	t.scale = glm::vec3(ITEM_SIZE);
	MeshRenderer& r = scene.meshRenderers.add(id);
	r.mesh = &scene.quadMesh();
	r.textureId = item.textureId;
	r.billboard = true;
	Pickup& p = scene.pickups.add(id);
	p.item = item;
	return id;
}

void MapBuildSystem::build(Scene& scene, const MapData& map, const std::map<char, ItemDef>& items,
	const std::map<char, EnemyDef>& enemies, const PlayerLoadout& loadout)
{
	// Visão do motor: paredes da grade mais portas e saída da lista de objetos.
	const std::vector<std::string> rows = mapCells(map);
	scene.grid().cellSize = CELL;
	scene.grid().rows = rows;

	std::size_t maxCols = 0;
	for (std::size_t r = 0; r < rows.size(); ++r)
		if (rows[r].size() > maxCols)
			maxCols = rows[r].size();

	// Uma textura por célula: o quad cobre a grade inteira e repete o tile.
	float cols = static_cast<float>(maxCols);
	float depth = static_cast<float>(rows.size());
	Mesh::uploadPlane(scene.planeMesh(), cols, depth);
	for (int i = 0; i < 2; ++i)
	{
		EntityId id = scene.createEntity();
		Transform& t = scene.transforms.add(id);
		t.position = glm::vec3((cols - 1.0f) * 0.5f * CELL, i == 0 ? -0.5f : 0.5f, (depth - 1.0f) * 0.5f * CELL);
		t.scale = glm::vec3(cols * CELL, 1.0f, depth * CELL);
		MeshRenderer& r = scene.meshRenderers.add(id);
		r.mesh = &scene.planeMesh();
		r.textureId = i == 0 ? map.floorTexture : map.ceilingTexture;
	}

	for (std::size_t row = 0; row < rows.size(); ++row)
	{
		const std::string& cells = rows[row];
		for (std::size_t col = 0; col < cells.size(); ++col)
		{
			char cell = cells[col];
			float x = static_cast<float>(col) * CELL;
			float z = static_cast<float>(row) * CELL;

			if (isMapSolidCell(cell))
				addBlock(scene, x, z, mapWallTextureFor(map, cell));
			else if (isMapDoorCell(cell))
			{
				// Folha fina no meio da célula, atravessando o corredor.
				EntityId id = addBlock(scene, x, z, mapWallTextureFor(map, cell));
				Door& door = scene.doors.add(id);
				door.col = static_cast<int>(col);
				door.row = static_cast<int>(row);
				door.locked = cell == 'L';
				door.alongX = mapDoorAxis(map, static_cast<int>(col), static_cast<int>(row)) != DoorAxisZ;
				door.closedPosition = glm::vec3(x, 0.0f, z);
				scene.transforms.get(id)->scale = door.alongX
					? glm::vec3(1.0f, 1.0f, DOOR_THICKNESS)
					: glm::vec3(DOOR_THICKNESS, 1.0f, 1.0f);
			}
		}
	}

	// Inimigos e itens da lista, pelo nome no catálogo (nome desconhecido: o validador já avisou).
	for (std::size_t i = 0; i < map.objects.size(); ++i)
	{
		const MapObject& object = map.objects[i];
		float x = static_cast<float>(object.col) * CELL;
		float z = static_cast<float>(object.row) * CELL;
		if (object.kind == MapObject::Item)
		{
			if (const ItemDef* item = findItemByName(items, object.name))
				spawnItem(scene, *item, x, z);
		}
		else if (object.kind == MapObject::Enemy)
		{
			if (const EnemyDef* enemy = findEnemyByName(enemies, object.name))
				spawnEnemy(scene, *enemy, object);
		}
	}

	EntityId player = scene.createEntity();
	scene.player = player;
	Transform& t = scene.transforms.add(player);
	// Olho na altura da cabeça dos inimigos (não no meio da parede), para eles não parecerem gigantes.
	t.position = glm::vec3(static_cast<float>(map.spawnCol) * CELL, Combat::EYE_HEIGHT, static_cast<float>(map.spawnRow) * CELL);
	Camera& camera = scene.cameras.add(player);
	camera.yaw = map.spawnDir - 90.0f;	// dir 0 (norte) = yaw -90, como a câmera sempre começou
	scene.colliders.add(player);
	scene.playerStats.add(player, loadout.stats);
	Health& health = scene.healths.add(player, Health(100));
	health.hp = loadout.health;
	scene.weapons.add(player, loadout.weapons);
}
