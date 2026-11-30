#ifndef UI_HUD_HPP
# define UI_HUD_HPP

# include <string>

class Window;
struct PlayerStats;
struct GameEvents;
struct Health;
struct WeaponInventory;

// HUD: barra com vida, arma (pente/reserva) e chave, mira, borda de dano, mensagens e telas de fim/morte.
class Hud
{
	public:
		// weaponName vazio = sem arma. crosshairGap: afastamento da mira em pixels (dispersão atual).
		void draw(Window& window, const Health& health, const PlayerStats& stats, const WeaponInventory& weapons,
			const std::string& weaponName, float crosshairGap, const GameEvents& events);
		void drawGameOver(Window& window);
		void drawDeath(Window& window);
};

#endif
