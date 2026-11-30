#include "game/systems/pickup_system.hpp"
#include "game/scene.hpp"
#include "game/systems/weapon_system.hpp"

#include <sstream>

namespace
{
	const float PICKUP_RADIUS = 0.5f;

	std::string gainText(int amount, const std::string& what)
	{
		std::ostringstream oss;
		oss << "+" << amount << " " << what;
		return oss.str();
	}

	std::string upper(std::string text)
	{
		for (std::size_t i = 0; i < text.size(); ++i)
			if (text[i] >= 'a' && text[i] <= 'z')
				text[i] = static_cast<char>(text[i] - 'a' + 'A');
		return text;
	}

	// Aplica o item. Retorna false se não serviu (vida/munição cheias): o item fica no chão.
	bool apply(Scene& scene, const ItemDef& item, const std::map<int, WeaponDef>& weapons)
	{
		PlayerStats* stats = scene.playerStats.get(scene.player);
		Health* health = scene.healths.get(scene.player);
		WeaponInventory* inventory = scene.weapons.get(scene.player);
		if (!stats)
			return false;

		if (item.effect == ItemDef::Health)
		{
			if (!health || health->hp >= health->max)
				return false;
			int before = health->hp;
			health->hp += item.amount;
			if (health->hp > health->max)
				health->hp = health->max;
			scene.events().show(gainText(health->hp - before, "VIDA"));
		}
		else if (item.effect == ItemDef::Ammo)
		{
			if (stats->ammo >= PlayerStats::MAX_AMMO)
				return false;
			int before = stats->ammo;
			stats->ammo += item.amount;
			if (stats->ammo > PlayerStats::MAX_AMMO)
				stats->ammo = PlayerStats::MAX_AMMO;
			scene.events().show(gainText(stats->ammo - before, "MUNICAO"));
		}
		else if (item.effect == ItemDef::Key)
		{
			stats->hasKey = true;
			scene.events().show("PEGOU A CHAVE");
		}
		else
		{
			std::map<int, WeaponDef>::const_iterator it = weapons.find(item.amount);
			if (!inventory || it == weapons.end())
				return false;
			int slot = it->first;
			if (inventory->owned[slot])
			{
				// Já tem a arma: vira munição (um pente).
				if (stats->ammo >= PlayerStats::MAX_AMMO)
					return false;
				int before = stats->ammo;
				stats->ammo += it->second.magazine;
				if (stats->ammo > PlayerStats::MAX_AMMO)
					stats->ammo = PlayerStats::MAX_AMMO;
				scene.events().show(gainText(stats->ammo - before, "MUNICAO"));
			}
			else
			{
				inventory->owned[slot] = true;
				inventory->clip[slot] = it->second.magazine;
				if (inventory->current == 0)
					inventory->current = slot;
				else
					WeaponSystem::requestSwitch(scene, *inventory, slot);	// guarda a atual e saca a nova
				scene.events().show("PEGOU " + upper(it->second.name));
			}
		}
		return true;
	}
}

void PickupSystem::update(Scene& scene, const std::map<int, WeaponDef>& weapons)
{
	const Transform* player = scene.transforms.get(scene.player);
	if (!player)
		return;
	glm::vec3 p = player->position;

	for (std::size_t i = 0; i < scene.pickups.size(); ++i)
	{
		Pickup& pickup = scene.pickups.at(i);
		EntityId id = scene.pickups.ownerAt(i);
		const Transform* t = scene.transforms.get(id);
		if (pickup.collected || !t)
			continue;
		float dx = t->position.x - p.x;
		float dz = t->position.z - p.z;
		if (dx * dx + dz * dz > PICKUP_RADIUS * PICKUP_RADIUS)
			continue;
		if (!apply(scene, pickup.item, weapons))
			continue;
		pickup.collected = true;
		scene.events().play("item", pickup.item.name);
		if (MeshRenderer* renderer = scene.meshRenderers.get(id))
			renderer->visible = false;
	}
}
