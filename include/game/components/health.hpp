#ifndef GAME_HEALTH_HPP
# define GAME_HEALTH_HPP

// Vida de quem pode levar dano (jogador e inimigos).
struct Health
{
	int hp;
	int max;
	float hurtTimer;	// > 0 logo depois de levar dano (HUD pisca, inimigo sente dor)

	Health(int max = 100)
		: hp(max), max(max), hurtTimer(0.0f)
	{}
};

#endif
