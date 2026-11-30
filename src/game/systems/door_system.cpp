#include "game/systems/door_system.hpp"
#include "game/scene.hpp"

#include <utility>

namespace
{
	const float OPEN_SPEED = 1.25f;		// fração da porta por segundo (~0.8 s para abrir)
	const float STAY_OPEN = 4.0f;		// segundos aberta antes de tentar fechar
	const float PASSABLE_AT = 0.9f;		// a partir daqui jogador e inimigos passam
	const float SLIDE = 0.95f;			// quanto a folha entra na parede ao abrir

	// Jogador ou inimigo vivo dentro da célula da porta: ela não fecha.
	bool someoneInside(Scene& scene, const Door& door)
	{
		const MapGrid& grid = scene.grid();
		const Transform* player = scene.transforms.get(scene.player);
		const Collider* collider = scene.colliders.get(scene.player);
		if (player && grid.overlapsCell(player->position.x, player->position.z,
			collider ? collider->radius : 0.0f, door.col, door.row))
			return true;
		for (std::size_t i = 0; i < scene.enemies.size(); ++i)
		{
			if (scene.enemies.at(i).state == Enemy::Dead)
				continue;
			const Transform* t = scene.transforms.get(scene.enemies.ownerAt(i));
			if (t && grid.overlapsCell(t->position.x, t->position.z, 0.25f, door.col, door.row))
				return true;
		}
		return false;
	}
}

void DoorSystem::update(Scene& scene, float dt)
{
	MapGrid& grid = scene.grid();

	for (std::size_t i = 0; i < scene.doors.size(); ++i)
	{
		Door& door = scene.doors.at(i);
		Transform* transform = scene.transforms.get(scene.doors.ownerAt(i));

		// Som ao começar a abrir ou a fechar, venha o pedido do jogador, de um inimigo ou do próprio sistema.
		if (door.state != door.heardState && (door.state == Door::Opening || door.state == Door::Closing))
			scene.events().playAt(door.state == Door::Opening ? "porta_abre" : "porta_fecha", "",
				door.closedPosition.x, door.closedPosition.z);
		door.heardState = door.state;

		if (door.state == Door::Opening)
		{
			door.openAmount += OPEN_SPEED * dt;
			if (door.openAmount >= 1.0f)
			{
				door.openAmount = 1.0f;
				door.state = Door::Open;
				door.timer = 0.0f;
			}
		}
		else if (door.state == Door::Open)
		{
			door.timer += dt;
			if (door.timer >= STAY_OPEN && !someoneInside(scene, door))
				door.state = Door::Closing;
		}
		else if (door.state == Door::Closing)
		{
			// Não fecha em cima de ninguém: volta a abrir.
			if (someoneInside(scene, door))
				door.state = Door::Opening;
			else
			{
				door.openAmount -= OPEN_SPEED * dt;
				if (door.openAmount <= 0.0f)
				{
					door.openAmount = 0.0f;
					door.state = Door::Closed;
				}
			}
		}

		if (transform)
		{
			float offset = door.openAmount * SLIDE * grid.cellSize;
			transform->position = door.closedPosition
				+ (door.alongX ? glm::vec3(offset, 0.0f, 0.0f) : glm::vec3(0.0f, 0.0f, offset));
		}

		std::pair<int, int> key(door.col, door.row);
		if (door.openAmount >= PASSABLE_AT)
			grid.openDoors.insert(key);
		else
			grid.openDoors.erase(key);
	}
}
