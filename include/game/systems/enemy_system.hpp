#ifndef GAME_ENEMY_SYSTEM_HPP
# define GAME_ENEMY_SYSTEM_HPP

# include "map/catalog.hpp"

# include <map>

class Scene;

// IA dos inimigos: patrulhar, ver o jogador, perseguir pela grade, mirar e atirar, dor e morte (com drop).
// Também descarrega o hurtTimer de todas as vidas.
class EnemySystem
{
	public:
		void update(Scene& scene, float dt, const std::map<char, ItemDef>& items);
};

#endif
