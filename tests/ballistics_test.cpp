// Testes da balística do tiro tático (sem SDL/OpenGL). Rodado pelo `make test`.
#include "game/ballistics.hpp"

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
			std::cout << "FALHA balística: " << what << std::endl;
		}
	}

	bool same(glm::vec3 a, glm::vec3 b)
	{
		return a.x == b.x && a.y == b.y && a.z == b.z;
	}

	bool near(glm::vec3 a, glm::vec3 b, float eps)
	{
		return glm::length(a - b) < eps;
	}

	Ballistics::ShotCommand sampleShot(unsigned int seed)
	{
		Ballistics::ShotCommand shot;
		shot.shooter = 7;
		shot.weaponSlot = 2;
		shot.origin = glm::vec3(3.25f, 0.2f, -6.125f);
		shot.aim = glm::normalize(glm::vec3(0.3f, 0.1f, -1.0f));
		shot.spread = 4.0f;
		shot.time = 12.3456789f;
		shot.seed = seed;
		return shot;
	}

	void testSeed()
	{
		using namespace Ballistics;
		ShotCommand a = sampleShot(shotSeed(1234u, 7, 10));
		ShotCommand b = sampleShot(shotSeed(1234u, 7, 10));
		ShotCommand c = sampleShot(shotSeed(1234u, 7, 11));
		check(a.seed == b.seed, "mesma sessão, atirador e contador dão a mesma semente");
		check(a.seed != c.seed, "contador diferente dá semente diferente");
		check(same(shotDirection(a), shotDirection(b)), "mesma semente dá a mesma direção");
		check(!same(shotDirection(a), shotDirection(c)), "semente diferente dá direção diferente");
		check(shotDamage(a, 6, 12) == shotDamage(b, 6, 12), "mesma semente dá o mesmo dano");

		bool inRange = true;
		bool inCone = true;
		float limit = std::cos(glm::radians(4.0f)) - 1e-5f;
		for (unsigned int i = 0; i < 2000; ++i)
		{
			ShotCommand s = sampleShot(shotSeed(99u, 1, i));
			int damage = shotDamage(s, 6, 12);
			if (damage < 6 || damage > 12)
				inRange = false;
			float u = unit(s.seed, 5);
			if (u < 0.0f || u >= 1.0f)
				inRange = false;
			if (glm::dot(shotDirection(s), s.aim) < limit)
				inCone = false;
		}
		check(inRange, "dano e unit() ficam no intervalo");
		check(inCone, "direção fica dentro do cone de dispersão");

		ShotCommand still = sampleShot(5u);
		still.spread = 0.0f;
		check(near(shotDirection(still), still.aim, 1e-6f), "dispersão zero sai na mira");
	}

	void testEncode()
	{
		using namespace Ballistics;
		ShotCommand a = sampleShot(0xDEADBEEFu);
		ShotCommand b;
		check(decodeShot(encodeShot(a), b), "decodeShot lê o que encodeShot escreveu");
		check(a.shooter == b.shooter && a.weaponSlot == b.weaponSlot && same(a.origin, b.origin)
			&& same(a.aim, b.aim) && a.spread == b.spread && a.time == b.time && a.seed == b.seed,
			"ida e volta do comando é exata");
		check(same(shotDirection(a), shotDirection(b)), "comando decodificado acerta o mesmo lugar");
		check(!decodeShot("tiro 1 2 3", b), "linha incompleta é recusada");
		check(!decodeShot("bala 1 2 0 0 0 0 0 -1 1 0 5", b), "linha sem 'tiro' é recusada");
		check(!decodeShot(encodeShot(a) + " sobra", b), "linha com sobra é recusada");
	}

	void testRecoil()
	{
		using namespace Ballistics;
		RecoilPattern pattern;
		pattern.push_back(std::make_pair(0.0f, 1.0f));
		pattern.push_back(std::make_pair(0.5f, 2.0f));
		pattern.push_back(std::make_pair(-0.5f, 3.0f));
		check(recoilAt(RecoilPattern(), 3) == glm::vec2(0.0f), "padrão vazio não tem recuo");
		check(recoilAt(pattern, 0) == glm::vec2(0.0f, 1.0f), "primeiro ponto do padrão");
		check(recoilAt(pattern, 10) == glm::vec2(-0.5f, 3.0f), "passado do fim fica no último ponto");
		check(recoilIndexFor(pattern, 0.0f) == 0, "recuo zerado volta ao começo do padrão");
		check(recoilIndexFor(pattern, 2.1f) == 2, "no meio da volta continua de onde a mira está");
		check(recoilIndexFor(pattern, 10.0f) == 3, "recuo cheio fica no fim do padrão");

		glm::vec3 forward(0.0f, 0.0f, -1.0f);	// yaw -90 (para onde a câmera olha ao nascer)
		glm::vec3 up = offsetDirection(forward, 0.0f, 10.0f);
		check(std::fabs(std::asin(up.y) - glm::radians(10.0f)) < 1e-4f, "recuo para cima sobe o pitch");
		glm::vec3 right = offsetDirection(forward, 10.0f, 0.0f);
		check(right.x > 0.0f, "recuo para a direita gira para a direita (yaw maior)");
	}

	void testHistory()
	{
		Ballistics::PositionHistory history;
		glm::vec3 out(0.0f);
		check(!history.sample(1.0f, out), "histórico vazio não tem amostra");
		history.push(1.0f, glm::vec3(0.0f));
		history.push(2.0f, glm::vec3(10.0f, 0.0f, 0.0f));
		check(history.sample(1.5f, out) && near(out, glm::vec3(5.0f, 0.0f, 0.0f), 1e-5f), "interpola entre amostras");
		check(history.sample(5.0f, out) && near(out, glm::vec3(10.0f, 0.0f, 0.0f), 1e-5f), "depois da mais nova prende nela");
		check(history.sample(0.0f, out) && near(out, glm::vec3(0.0f), 1e-5f), "antes da mais antiga prende nela");
		history.push(2.0f, glm::vec3(20.0f, 0.0f, 0.0f));
		check(history.size() == 2, "mesmo instante só atualiza a amostra mais nova");
		for (int i = 0; i < 200; ++i)
			history.push(3.0f + static_cast<float>(i), glm::vec3(static_cast<float>(i)));
		check(history.size() == Ballistics::PositionHistory::CAPACITY, "buffer não passa da capacidade");
		check(history.oldestTime() == 3.0f + 200.0f - Ballistics::PositionHistory::CAPACITY,
			"buffer cheio descarta as amostras mais antigas");
		check(history.sample(150.5f, out) && near(out, glm::vec3(147.5f), 1e-4f), "interpola com o buffer dando a volta");
	}
}

int main()
{
	testSeed();
	testEncode();
	testRecoil();
	testHistory();
	if (failures > 0)
	{
		std::cout << failures << " de " << checks << " verificações de balística falharam." << std::endl;
		return 1;
	}
	std::cout << "ok    balística (" << checks << " verificações)" << std::endl;
	return 0;
}
