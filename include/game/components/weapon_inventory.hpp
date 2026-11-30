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
	float bobTime;			// balanço da arma ao andar
	bool triggerReady;		// arma "semi" só atira de novo depois de soltar o botão

	WeaponInventory()
		: current(0), cooldown(0.0f), reloadTimer(0.0f), flashTimer(0.0f), bobTime(0.0f), triggerReady(true)
	{
		for (int i = 0; i < SLOTS; ++i)
		{
			this->owned[i] = false;
			this->clip[i] = 0;
		}
	}
};

#endif
