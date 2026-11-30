#ifndef GAME_WEAPON_INVENTORY_HPP
# define GAME_WEAPON_INVENTORY_HPP

// Armas do jogador (slots 1-9 de data/weapons.txt) e estado da arma na mão.
struct WeaponInventory
{
	static const int SLOTS = 10;	// índice = slot; 0 não é usado

	bool owned[SLOTS];
	int clip[SLOTS];		// balas no pente de cada arma
	int current;			// slot na mão (0 = nenhuma)
	float cooldown;			// tempo até poder atirar de novo
	float reloadTimer;		// > 0 enquanto recarrega
	float flashTimer;		// > 0 logo depois do tiro (quadro de clarão/recuo)
	float reloadTotal;		// duração da recarga em andamento (para escolher o quadro)
	float bobTime;			// fase do balanço (só avança andando)
	float moveBlend;		// 0 parado -> 1 andando; sobe rápido e desce devagar (balanço e dispersão)
	float bloom;			// graus de dispersão acumulados por tiros seguidos (somam à de parado/andando)
	float sinceShot;		// segundos desde o último tiro (a dispersão acumulada só cai depois de uma pausa)
	float switchTimer;		// > 0 durante a troca: primeira metade desce a arma, segunda sobe a nova
	int pendingSlot;		// arma que entra na metade da troca
	bool triggerReady;		// arma "semi" só atira de novo depois de soltar o botão

	// Duração total da animação de troca (desce + sobe), em segundos.
	static float switchTime() { return 0.4f; }

	WeaponInventory()
		: current(0), cooldown(0.0f), reloadTimer(0.0f), flashTimer(0.0f), reloadTotal(0.0f), bobTime(0.0f),
		  moveBlend(0.0f), bloom(0.0f), sinceShot(10.0f), switchTimer(0.0f), pendingSlot(0), triggerReady(true)
	{
		for (int i = 0; i < SLOTS; ++i)
		{
			this->owned[i] = false;
			this->clip[i] = 0;
		}
	}
};

#endif
