#ifndef GAME_WEAPON_SYSTEM_HPP
# define GAME_WEAPON_SYSTEM_HPP

# include "map/catalog.hpp"

# include <map>

class Scene;
class Input;

// Arma do jogador: tiro hitscan (botão esquerdo), recarga (R), troca (1-9), cadência e pente.
class WeaponSystem
{
	public:
		void update(Scene& scene, const Input& input, float dt, const std::map<int, WeaponDef>& weapons);
};

#endif
