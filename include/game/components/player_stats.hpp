#ifndef GAME_PLAYER_STATS_HPP
# define GAME_PLAYER_STATS_HPP

// Munição de reserva e chave do jogador. A munição passa de fase; a chave não.
// A vida fica no componente Health (igual à dos inimigos).
struct PlayerStats
{
	static const int MAX_AMMO = 99;

	int ammo;		// reserva compartilhada por todas as armas (fora dos pentes)
	bool hasKey;

	PlayerStats()
		: ammo(24), hasKey(false)
	{}
};

#endif
