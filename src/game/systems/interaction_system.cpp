#include "game/systems/interaction_system.hpp"
#include "game/scene.hpp"
#include "map/map_data.hpp"
#include "platform/input.hpp"

#include <cmath>
#include <glm/glm.hpp>

namespace
{
	const float REACH = 1.2f;	// alcance a partir do centro do jogador, em células
	const float STEP = 0.05f;

	Door* doorAt(Scene& scene, int col, int row)
	{
		for (std::size_t i = 0; i < scene.doors.size(); ++i)
			if (scene.doors.at(i).col == col && scene.doors.at(i).row == row)
				return &scene.doors.at(i);
		return 0;
	}
}

void InteractionSystem::update(Scene& scene, const Input& input)
{
	if (!input.use)
		return;
	Transform* transform = scene.transforms.get(scene.player);
	Camera* camera = scene.cameras.get(scene.player);
	PlayerStats* stats = scene.playerStats.get(scene.player);
	if (!transform || !camera)
		return;

	MapGrid& grid = scene.grid();
	float yaw = glm::radians(camera->yaw);
	glm::vec3 dir(std::cos(yaw), 0.0f, std::sin(yaw));
	glm::vec3 origin = transform->position;
	int startCol = grid.cellAt(origin.x);
	int startRow = grid.cellAt(origin.z);

	// Anda pelo raio do olhar até a primeira célula que não é chão.
	for (float t = STEP; t <= REACH * grid.cellSize; t += STEP)
	{
		glm::vec3 p = origin + dir * t;
		int col = grid.cellAt(p.x);
		int row = grid.cellAt(p.z);
		if (col == startCol && row == startRow)
			continue;
		char cell = grid.cell(col, row);

		if (isMapExitCell(cell))
		{
			scene.events().exitRequested = true;
			scene.events().play("saida");
			return;
		}
		if (isMapDoorCell(cell))
		{
			Door* found = doorAt(scene, col, row);
			if (!found)
				return;
			Door& door = *found;
			if (door.locked)
			{
				if (!stats || !stats->hasKey)
				{
					scene.events().show("PORTA TRANCADA: PRECISA DA CHAVE");
					scene.events().playAt("porta_trancada", "", door.closedPosition.x, door.closedPosition.z);
					return;
				}
				door.locked = false;
				scene.events().show("PORTA DESTRANCADA");
				scene.events().playAt("porta_destranca", "", door.closedPosition.x, door.closedPosition.z);
			}
			if (door.state == Door::Closed || door.state == Door::Closing)
				door.state = Door::Opening;
			else if (door.state == Door::Open)
				door.timer = 0.0f;
			return;
		}
		if (cell == '\0' || isMapSolidCell(cell))
			return;
	}
}
