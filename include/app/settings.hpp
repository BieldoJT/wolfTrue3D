#ifndef APP_SETTINGS_HPP
# define APP_SETTINGS_HPP

# include "platform/window.hpp"

# include <string>

// Lado da tela em que a arma aparece em primeira pessoa.
enum WeaponHand
{
	HandRight,
	HandLeft
};

// Opções do jogador guardadas em settings.txt (fora do git).
struct Settings
{
	Resolution resolution;
	DisplayMode mode;
	float mouseSensitivity;
	WeaponHand weaponHand;
	int volume;		// volume geral do som, 0-100 (0 = mudo)

	Settings();
};

// Arquivo ausente ou linha inválida: mantém o padrão e avisa no stderr. Nunca impede o jogo de abrir.
Settings loadSettings(const std::string& path);
bool saveSettings(const std::string& path, const Settings& settings);

const char* displayModeKey(DisplayMode mode);	// "window", "borderless", "fullscreen"
const char* weaponHandKey(WeaponHand hand);	// "right", "left"

#endif
