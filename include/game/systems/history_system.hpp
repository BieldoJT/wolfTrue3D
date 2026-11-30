#ifndef GAME_HISTORY_SYSTEM_HPP
# define GAME_HISTORY_SYSTEM_HPP

class Scene;

// Grava a posição de cada entidade com PositionHistory no relógio da cena (depois que elas se movem).
// O registro de acerto usa isso para testar o alvo onde ele estava no instante do tiro.
class HistorySystem
{
	public:
		void record(Scene& scene);
};

#endif
