#include "game/systems/history_system.hpp"
#include "game/scene.hpp"

void HistorySystem::record(Scene& scene)
{
	for (std::size_t i = 0; i < scene.histories.size(); ++i)
	{
		EntityId id = scene.histories.ownerAt(i);
		if (const Transform* t = scene.transforms.get(id))
			scene.histories.at(i).push(scene.time, t->position);
	}
}
