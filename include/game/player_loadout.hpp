#ifndef GAME_PLAYER_LOADOUT_HPP
# define GAME_PLAYER_LOADOUT_HPP

# include "game/components/player_stats.hpp"
# include "game/components/weapon_inventory.hpp"

// O que o jogador leva de uma fase para outra (e o ponto de volta ao morrer).
struct PlayerLoadout
{
	int health;
	PlayerStats stats;
	WeaponInventory weapons;

	PlayerLoadout()
		: health(100)
	{}
};

#endif
