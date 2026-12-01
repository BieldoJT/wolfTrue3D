#ifndef GAME_GAME_EVENTS_HPP
# define GAME_GAME_EVENTS_HPP

# include <string>
# include <vector>

// Recados entre sistemas e a App/HUD num quadro.
// Som pedido pela lógica do jogo, tocado pela App (que conhece o áudio). Sem SDL aqui.
// event é um dos eventos de data/sounds.txt; name (arma, inimigo ou item) escolhe a sobrescrita, se houver.
struct SoundEvent
{
	std::string event;
	std::string name;
	bool positional;	// false = som do próprio jogador (no meio, volume cheio)
	float x;			// posição no mundo (só com positional)
	float z;
};

struct GameEvents
{
	std::string message;	// texto central temporário do HUD
	float messageTimer;
	bool exitRequested;		// jogador acionou o interruptor 'X'
	std::vector<SoundEvent> sounds;	// pedidos deste quadro (a App toca e esvazia)

	GameEvents()
		: messageTimer(0.0f), exitRequested(false)
	{}

	void show(const std::string& text)
	{
		this->message = text;
		this->messageTimer = 2.0f;
	}

	void play(const std::string& event, const std::string& name = std::string())
	{
		SoundEvent sound = {event, name, false, 0.0f, 0.0f};
		this->sounds.push_back(sound);
	}

	void playAt(const std::string& event, const std::string& name, float x, float z)
	{
		SoundEvent sound = {event, name, true, x, z};
		this->sounds.push_back(sound);
	}
};

#endif
