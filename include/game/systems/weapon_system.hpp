#ifndef GAME_WEAPON_SYSTEM_HPP
# define GAME_WEAPON_SYSTEM_HPP

# include "map/catalog.hpp"
# include "game/ballistics.hpp"

# include <map>

class Scene;
class Input;
struct WeaponInventory;

// Arma do jogador: tiro hitscan com dispersão e recuo (botão esquerdo), recarga (R), troca animada (1-9), cadência e pente.
// Cada tiro vira um Ballistics::ShotCommand (registrado em Scene::shotLog) e é resolvido por resolveShot.
class WeaponSystem
{
	public:
		void update(Scene& scene, const Input& input, float dt, const std::map<int, WeaponDef>& weapons);
		// Começa a troca animada para o slot (cancela recarga em andamento). Usado também ao pegar arma nova.
		static void requestSwitch(Scene& scene, WeaponInventory& inv, int slot);
		// Resolve um tiro só pelo comando e pela cena (sem entrada nem câmera): dispersão e dano pela semente,
		// alvos onde estavam no instante do comando. É o que um servidor rodaria. Devolve quem levou o tiro.
		static EntityId resolveShot(Scene& scene, const Ballistics::ShotCommand& shot, const WeaponDef& def);
};

#endif
