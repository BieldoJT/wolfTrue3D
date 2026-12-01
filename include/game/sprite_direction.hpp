#ifndef GAME_SPRITE_DIRECTION_HPP
# define GAME_SPRITE_DIRECTION_HPP

# include <cmath>

// Linha da folha de sprites para quem olha de (viewX, viewZ) um sprite em (x, z) virado para "facing"
// (radianos, atan2(z, x), a mesma convenção do Enemy). Com 8 direções:
//   0 de frente, 1 3/4 virado para a direita da tela, 2 perfil para a direita, 3 3/4 de costas para a direita,
//   4 de costas, 5 3/4 de costas para a esquerda, 6 perfil para a esquerda, 7 3/4 de frente para a esquerda.
// Com 1 direção (folha antiga) devolve sempre 0. Sem SDL/GL: testado por tests/sprite_test.cpp.
inline int spriteDirection(float facing, float x, float z, float viewX, float viewZ, int directions)
{
	if (directions <= 1)
		return 0;
	const float pi = 3.14159265f;
	float view = std::atan2(viewZ - z, viewX - x);
	float relative = view - facing;	// 0 = o sprite olha para quem vê
	float step = 2.0f * pi / static_cast<float>(directions);
	int index = static_cast<int>(std::floor(relative / step + 0.5f));
	index %= directions;
	if (index < 0)
		index += directions;
	return index;
}

#endif
