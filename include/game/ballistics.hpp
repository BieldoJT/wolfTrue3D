#ifndef GAME_BALLISTICS_HPP
# define GAME_BALLISTICS_HPP

# include "game/ecs.hpp"

# include <glm/glm.hpp>

# include <string>
# include <utility>
# include <vector>

// Peças do tiro tático que não dependem de SDL/OpenGL nem da cena: números pseudoaleatórios por semente,
// o comando de tiro (o que iria pela rede), padrão de recuo e histórico de posições para compensar latência.
// Tudo determinístico: a mesma entrada dá o mesmo resultado em qualquer máquina.
namespace Ballistics
{
	// Hash splitmix32 de (semente, n): o n-ésimo número da sequência daquela semente.
	unsigned int hash(unsigned int seed, unsigned int n);
	float unit(unsigned int seed, unsigned int n);				// [0, 1)
	int range(unsigned int seed, unsigned int n, int min, int max);	// [min, max]
	// Semente de um tiro: sessão (sorteada na fase; um servidor mandaria), atirador e contador de tiros.
	unsigned int shotSeed(unsigned int sessionSeed, EntityId shooter, unsigned int shotCount);

	// Tudo que é preciso para refazer um tiro igual em outra máquina.
	struct ShotCommand
	{
		EntityId shooter;
		int weaponSlot;
		glm::vec3 origin;
		glm::vec3 aim;		// direção da mira já com o recuo, sem a dispersão aleatória (normalizada)
		float spread;		// meio-ângulo do cone de dispersão, em graus
		float time;			// relógio da cena no instante do tiro (s)
		unsigned int seed;

		ShotCommand();
	};

	// Uma linha de texto ("tiro ..."), com floats exatos na volta. decodeShot devolve false se a linha não serve.
	std::string encodeShot(const ShotCommand& shot);
	bool decodeShot(const std::string& line, ShotCommand& out);

	// Desvia dir dentro de um cone de meio-ângulo "degrees" (uniforme no disco) usando u1, u2 em [0, 1).
	glm::vec3 coneDirection(glm::vec3 dir, float degrees, float u1, float u2);
	// Direção final da bala (aim + dispersão pela semente) e dano rolado pela semente.
	glm::vec3 shotDirection(const ShotCommand& shot);
	int shotDamage(const ShotCommand& shot, int min, int max);

	// Padrão de recuo: ponto do tiro "index" (0 = depois do 1º tiro), em graus (x direita, y cima).
	// Passado do fim, fica no último ponto. Padrão vazio = sem recuo.
	typedef std::vector<std::pair<float, float> > RecoilPattern;
	glm::vec2 recoilAt(const RecoilPattern& pattern, int index);
	// Maior índice do padrão cujo ponto não passa de "magnitude" graus (para continuar o spray no meio da volta).
	int recoilIndexFor(const RecoilPattern& pattern, float magnitude);
	// Gira dir em yaw (graus, para a direita) e pitch (graus, para cima) em volta do eixo vertical e do lado.
	glm::vec3 offsetDirection(glm::vec3 dir, float yawDegrees, float pitchDegrees);

	// Posições recentes de uma entidade, para o tiro testar onde ela estava no instante do comando.
	class PositionHistory
	{
		public:
			static const int CAPACITY = 64;

			PositionHistory();
			void push(float time, glm::vec3 position);
			// Interpola entre as amostras vizinhas; antes da mais antiga ou depois da mais nova, prende nela.
			// Devolve false se ainda não há amostras.
			bool sample(float time, glm::vec3& out) const;
			int size() const;
			float oldestTime() const;

		private:
			float times[CAPACITY];
			glm::vec3 positions[CAPACITY];
			int head;	// próxima posição a escrever
			int count;

			int slot(int age) const;	// 0 = mais nova
	};
}

#endif
