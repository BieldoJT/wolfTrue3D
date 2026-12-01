#ifndef GAME_ENEMY_HPP
# define GAME_ENEMY_HPP

# include "map/catalog.hpp"

// Inimigo controlado pelo EnemySystem. Copia a definição de data/enemies.txt.
struct Enemy
{
	enum State
	{
		Patrol,		// anda à toa perto de onde nasceu
		Chase,		// viu o jogador: persegue pela grade
		Aim,		// parado mirando antes do tiro
		Shoot,		// quadro do tiro
		Pain,		// levou tiro
		Dead		// cadáver
	};

	// Colunas da folha de sprites (ver docs/05-assets.md). Depois de FrameDead vêm os outros quadros de morte
	// (EnemyDef::deathFrames) e os do corpo em laço (EnemyDef::corpseFrames).
	enum Frame
	{
		FrameIdle,
		FrameWalk1,
		FrameWalk2,
		FrameWalk3,
		FrameAim,
		FrameShoot,
		FramePain,
		FrameDead,		// primeiro quadro da morte
		FrameCount
	};

	static const float DEATH_FPS;	// quadros de morte por segundo (tocam uma vez)
	static const float CORPSE_FPS;	// quadros do corpo por segundo (em laço)

	EnemyDef def;
	State state;
	float timer;			// tempo no estado atual
	float fireCooldown;
	float facing;			// direção em radianos (atan2 de z, x)
	float sightTimer;		// próxima checagem de visão
	float pathTimer;		// próximo recálculo do caminho
	float walkTime;			// anima os passos
	bool alerted;			// já sabe onde o jogador está
	int lastHp;				// vida no quadro anterior (caiu = levou tiro)
	int homeCol;
	int homeRow;
	int targetCol;			// célula para onde está andando (-1 = parado)
	int targetRow;

	Enemy()
		: state(Patrol), timer(0.0f), fireCooldown(0.0f), facing(0.0f), sightTimer(0.0f), pathTimer(0.0f),
		  walkTime(0.0f), alerted(false), lastHp(0), homeCol(0), homeRow(0), targetCol(-1), targetRow(-1)
	{}
};

#endif
