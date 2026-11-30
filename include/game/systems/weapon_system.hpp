#ifndef GAME_WEAPON_SYSTEM_HPP
# define GAME_WEAPON_SYSTEM_HPP

# include "map/catalog.hpp"

# include <map>

class Scene;
class Input;
struct WeaponInventory;

// Arma do jogador: tiro hitscan com dispersão (botão esquerdo), recarga (R), troca animada (1-9), cadência e pente.
class WeaponSystem
{
	public:
		void update(Scene& scene, const Input& input, float dt, const std::map<int, WeaponDef>& weapons);
		// Começa a troca animada para o slot (cancela recarga em andamento). Usado também ao pegar arma nova.
		static void requestSwitch(Scene& scene, WeaponInventory& inv, int slot);
};

#endif
