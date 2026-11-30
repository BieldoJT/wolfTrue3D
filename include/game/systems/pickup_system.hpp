#ifndef GAME_PICKUP_SYSTEM_HPP
# define GAME_PICKUP_SYSTEM_HPP

# include "map/catalog.hpp"

# include <map>

class Scene;

// Coleta itens quando o jogador passa por cima e aplica o efeito (vida, munição, chave, arma).
class PickupSystem
{
	public:
		void update(Scene& scene, const std::map<int, WeaponDef>& weapons);
};

#endif
