#ifndef GAME_POSITION_HISTORY_HPP
# define GAME_POSITION_HISTORY_HPP

# include "game/ballistics.hpp"

// Posições recentes de uma entidade (inimigos), gravadas pelo HistorySystem a cada quadro.
// O tiro testa o alvo onde ele estava no instante do comando (compensação de latência).
typedef Ballistics::PositionHistory PositionHistory;

#endif
