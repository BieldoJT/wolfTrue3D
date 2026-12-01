// Testes da escolha de direção dos sprites (sem SDL/OpenGL). Rodado pelo `make test`.
#include "game/sprite_direction.hpp"

#include <cmath>
#include <iostream>

namespace
{
	int failures = 0;
	int checks = 0;

	void check(bool ok, const char* what)
	{
		++checks;
		if (!ok)
		{
			++failures;
			std::cout << "FALHA sprite: " << what << std::endl;
		}
	}

	const float PI = 3.14159265f;

	// Quem vê está a 3 células do sprite, no ângulo "view" (graus, convenção atan2(z, x)).
	int seen(float facingDeg, float viewDeg)
	{
		float a = viewDeg * PI / 180.0f;
		return spriteDirection(facingDeg * PI / 180.0f, 5.0f, 7.0f, 5.0f + 3.0f * std::cos(a), 7.0f + 3.0f * std::sin(a), 8);
	}
}

int main()
{
	check(seen(0.0f, 0.0f) == 0, "olhando para quem vê: de frente");
	check(seen(0.0f, 180.0f) == 4, "quem vê atrás: de costas");
	// Sprite virado para +X visto do lado +Z: a câmera olha para -Z e a direita da tela é +X.
	check(seen(0.0f, 90.0f) == 2, "visto de +Z: perfil para a direita da tela");
	check(seen(0.0f, -90.0f) == 6, "visto de -Z: perfil para a esquerda da tela");
	check(seen(0.0f, 45.0f) == 1 && seen(0.0f, 135.0f) == 3 && seen(0.0f, -135.0f) == 5 && seen(0.0f, -45.0f) == 7,
		"diagonais 1, 3, 5 e 7");
	check(seen(0.0f, 22.0f) == 0 && seen(0.0f, 23.0f) == 1 && seen(0.0f, -22.0f) == 0 && seen(0.0f, -23.0f) == 7,
		"troca de linha a cada 22,5 graus");
	check(seen(90.0f, 90.0f) == 0 && seen(-170.0f, 10.0f) == 4 && seen(170.0f, -170.0f) == 0,
		"funciona com qualquer facing (dá a volta em ±180)");
	check(spriteDirection(1.0f, 0.0f, 0.0f, 3.0f, 3.0f, 1) == 0, "folha de 1 direção é sempre a linha 0");
	if (failures > 0)
	{
		std::cout << failures << " de " << checks << " verificações de sprite falharam." << std::endl;
		return 1;
	}
	std::cout << "ok    sprites (" << checks << " verificações)" << std::endl;
	return 0;
}
