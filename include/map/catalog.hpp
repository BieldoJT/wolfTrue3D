#ifndef MAP_CATALOG_HPP
# define MAP_CATALOG_HPP

# include "map/map_messages.hpp"

# include <map>
# include <set>
# include <string>
# include <utility>
# include <vector>

// Lê data/textures.txt ("id caminho" por linha) sem carregar imagens.
// Retorna false se houver erro.
bool readTextureCatalog(const std::string& path, std::map<int, std::string>& out, std::vector<MapMessage>& messages);

std::set<int> catalogIds(const std::map<int, std::string>& catalog);

// Item coletável de data/items.txt: "símbolo nome textura efeito quantidade".
struct ItemDef
{
	enum Effect
	{
		Ammo,
		Health,
		Key,
		Weapon		// amount = slot da arma em data/weapons.txt
	};

	char symbol;		// letra maiúscula usada na grade
	std::string name;
	int textureId;		// sprite (id de data/textures.txt)
	Effect effect;
	int amount;

	ItemDef();
};

// Lê data/items.txt. Retorna false se houver erro.
bool readItemCatalog(const std::string& path, std::map<char, ItemDef>& out, std::vector<MapMessage>& messages);

// Arma de data/weapons.txt:
// "slot nome textura dano_min dano_max cadência pente recarga alcance modo
// [dispersão_parado dispersão_andando [dispersão_por_tiro dispersão_máxima recuperação]]".
// Recuo (opcional, linha própria): "recuo slot recuperação x,y x,y ..." (graus por tiro seguido).
struct WeaponDef
{
	int slot;			// 1-9, tecla para trocar
	std::string name;
	int textureId;		// folha de quadros quadrados: parada, tiro, recuo e N de recarga (N = largura/altura - 3)
	int damageMin;
	int damageMax;
	float fireRate;		// tiros por segundo
	int magazine;		// balas por pente
	float reloadTime;	// segundos
	float range;		// células
	bool automatic;		// "auto": segurar o botão atira sem parar; "semi": um tiro por clique
	float spreadStill;	// dispersão em graus parado (opcional, padrão 0.5)
	float spreadMoving;	// dispersão em graus andando (opcional, padrão 4)
	float spreadPerShot;	// graus somados a cada tiro seguido (opcional, padrão 1)
	float spreadMaxShots;	// teto da dispersão acumulada pelos tiros (opcional, padrão 4)
	float spreadRecovery;	// graus por segundo que a dispersão acumulada perde ao parar de atirar (opcional, padrão 6)
	// Padrão de recuo (spray): onde a mira vai parar depois de cada tiro seguido, em graus (x direita, y cima).
	// Vazio = sem recuo. Passado do último ponto, fica nele.
	std::vector<std::pair<float, float> > recoilPattern;
	float recoilRecovery;	// graus por segundo que o recuo volta ao parar de atirar

	WeaponDef();
};

bool readWeaponCatalog(const std::string& path, std::map<int, WeaponDef>& out, std::vector<MapMessage>& messages);

// Inimigo de data/enemies.txt:
// "símbolo nome textura vida velocidade dano_min dano_max cadência alcance visão precisão drop [altura largura]".
// Animação (opcional, linha própria, antes ou depois do inimigo): "animacao nome direções morte corpo".
struct EnemyDef
{
	char symbol;		// letra maiúscula usada na grade
	std::string name;
	int textureId;		// folha de quadros quadrados (ver docs/05-assets.md): colunas = quadros, linhas = direções
	int health;
	float speed;		// células por segundo ao perseguir
	int damageMin;
	int damageMax;
	float fireRate;		// ataques por segundo
	float range;		// alcance do ataque, em células
	float sight;		// distância de visão, em células
	float accuracy;		// 0-1: chance de acertar à queima-roupa
	char drop;			// item deixado ao morrer ('\0' = nenhum)
	float height;		// altura em células (opcional, padrão 1 = do chão ao teto)
	float width;		// largura relativa (opcional, padrão 1); escala sprite, área de acerto e colisão
	// Linha "animacao" (opcional). Sem ela: folha antiga de 1 linha e 8 quadros, morto parado no quadro 7.
	int directions;		// linhas da folha: 1 (sempre de frente) ou 8 (vistas a cada 45°)
	int deathFrames;	// quadros de morte a partir da coluna 7 (tocam uma vez)
	int corpseFrames;	// quadros do corpo depois da morte (em laço; 0 = fica no último da morte)

	EnemyDef();
};

bool readEnemyCatalog(const std::string& path, std::map<char, EnemyDef>& out, std::vector<MapMessage>& messages);

// Busca pelo nome (mapas v1 citam itens e inimigos pelo nome; os nomes são únicos em cada catálogo).
const ItemDef* findItemByName(const std::map<char, ItemDef>& items, const std::string& name);
const EnemyDef* findEnemyByName(const std::map<char, EnemyDef>& enemies, const std::string& name);

// Catálogo de sons (data/sounds.txt): "evento arquivo" (som padrão do evento) ou "evento nome arquivo"
// (só para a arma, o inimigo ou o item com esse nome). A chave do mapa é "evento" ou "evento nome".
// Os eventos são fixos no código (soundEventTarget); arquivos são WAV, caminho a partir da raiz do jogo.
enum SoundTarget
{
	SoundNoName,		// evento sem sobrescrita por nome (portas, jogador, saída)
	SoundWeaponName,	// nome = arma de data/weapons.txt
	SoundEnemyName,		// nome = inimigo de data/enemies.txt
	SoundItemName		// nome = item de data/items.txt
};

// Devolve false se o evento não existe.
bool soundEventTarget(const std::string& event, SoundTarget& target);
// Lê data/sounds.txt. Erros: linha mal formada, evento (ou evento + nome) repetido.
// Avisos: evento desconhecido, nome que não existe no catálogo do evento (só confere os catálogos passados,
// que podem ser nulos) e arquivo que não existe. Retorna false se houver erro.
bool readSoundCatalog(const std::string& path, std::map<std::string, std::string>& out, std::vector<MapMessage>& messages,
	const std::map<char, ItemDef>* items, const std::map<char, EnemyDef>* enemies, const std::map<int, WeaponDef>* weapons);

// Um símbolo não pode ser item e inimigo ao mesmo tempo (erro). Retorna false se houver conflito.
bool checkCatalogSymbols(const std::map<char, ItemDef>& items, const std::map<char, EnemyDef>& enemies,
	std::vector<MapMessage>& messages);

#endif
