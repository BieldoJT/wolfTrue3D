// Testes do documento do editor (sem SDL/OpenGL). Rodado pelo `make test`.
#include "editor/editor_document.hpp"
#include "editor/editor_files.hpp"
#include "map/catalog.hpp"
#include "map/map_parser.hpp"
#include "map/map_validator.hpp"
#include "map/map_writer.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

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
			std::cout << "FALHA editor: " << what << std::endl;
		}
	}

	MapObject enemy(const char* name, int col, int row)
	{
		MapObject object(MapObject::Enemy, col, row, 0);
		object.name = name;
		return object;
	}

	std::string written(const MapData& map)
	{
		std::ostringstream out;
		std::vector<MapMessage> messages;
		writeMap(map, out, messages);
		return out.str();
	}

	void testNewMap()
	{
		EditorDocument doc;
		doc.newMap(6, 4);
		check(doc.width() == 6 && doc.height() == 4, "mapa novo tem o tamanho pedido");
		check(doc.cellAt(0, 0) == '#' && doc.cellAt(5, 3) == '#' && doc.cellAt(2, 1) == '.', "mapa novo é cercado de paredes");
		check(doc.map().spawnCol == 1 && doc.map().spawnRow == 1, "mapa novo tem spawn em 1 1");
		check(!doc.modified() && !doc.canUndo(), "mapa novo começa sem mudanças");
		std::vector<MapMessage> messages;
		check(validateMap(doc.map(), MapCatalogs(), messages) && messages.empty(), "mapa novo valida sem avisos");
	}

	void testPaintAndObjects()
	{
		EditorDocument doc;
		doc.newMap(8, 6);
		check(doc.setCell(3, 2, '2'), "pintar parede muda a célula");
		check(!doc.setCell(3, 2, '2'), "pintar o mesmo não conta como mudança");
		check(!doc.setCell(3, 2, 'G'), "letra não é célula de grade");
		check(doc.placeObject(enemy("soldado", 3, 2)) && doc.cellAt(3, 2) == '.', "objeto sobre parede abre a célula");
		check(doc.objectAt(3, 2) && doc.objectAt(3, 2)->name == "soldado", "objeto fica na célula");
		check(doc.placeObject(enemy("robo", 3, 2)) && doc.map().objects.size() == 2, "um objeto por célula (troca o anterior)");
		MapObject spawn(MapObject::Spawn, 5, 4, 0);
		check(doc.placeObject(spawn) && doc.map().spawnCol == 5 && doc.map().spawnRow == 4, "pintar spawn move o spawn");
		int spawns = 0;
		for (std::size_t i = 0; i < doc.map().objects.size(); ++i)
			if (doc.map().objects[i].kind == MapObject::Spawn)
				++spawns;
		check(spawns == 1, "só existe um spawn");
		check(doc.rotateAt(3, 2) && doc.objectAt(3, 2)->hasDir && doc.objectAt(3, 2)->dir == 90.0f, "girar dá dir=90");
		doc.rotateAt(3, 2);
		doc.rotateAt(3, 2);
		doc.rotateAt(3, 2);
		check(doc.objectAt(3, 2)->dir == 0.0f, "quatro giros voltam a 0");
		check(doc.setCell(3, 2, '#') && !doc.objectAt(3, 2), "parede por cima apaga o objeto");
		check(doc.removeAt(5, 4) && doc.map().spawnCol < 0, "apagar o spawn");
		check(doc.removeAt(0, 0) && doc.cellAt(0, 0) == '.', "apagar sem objeto abre a parede");
	}

	void testFill()
	{
		EditorDocument doc;
		doc.newMap(8, 6);
		check(doc.fillRect(2, 1, 4, 3, '1') && doc.cellAt(2, 1) == '1' && doc.cellAt(4, 3) == '1' && doc.cellAt(5, 3) == '.',
			"retângulo pinta só a área");
		check(doc.floodFill(1, 4, '3'), "balde pinta a região");
		check(doc.cellAt(6, 1) == '3' && doc.cellAt(1, 1) == '3' && doc.cellAt(3, 2) == '1' && doc.cellAt(0, 0) == '#',
			"balde para nas paredes e não atravessa outra cor");
		MapObject item(MapObject::Item, 0, 0, 0);
		item.name = "municao";
		check(doc.fillRectObject(2, 1, 3, 1, item) && doc.objectAt(2, 1) && doc.objectAt(3, 1), "retângulo de objetos");
	}

	void testResize()
	{
		EditorDocument doc;
		doc.newMap(8, 6);
		doc.placeObject(enemy("soldado", 6, 4));
		check(doc.resize(10, 7) && doc.width() == 10 && doc.height() == 7 && doc.cellAt(9, 6) == '#', "crescer acrescenta paredes");
		check(doc.resize(5, 4) && !doc.objectAt(6, 4) && doc.map().spawnCol == 1, "diminuir remove objetos de fora");
		check(!doc.resize(2, 2), "tamanho mínimo 3x3");
	}

	void testUndo()
	{
		EditorDocument doc;
		doc.newMap(8, 6);
		std::string start = written(doc.map());
		doc.begin();
		doc.setCell(2, 2, '#');
		doc.setCell(3, 2, '#');	// mesmo traço
		doc.begin();
		doc.placeObject(enemy("soldado", 4, 4));
		std::string after = written(doc.map());
		doc.begin();	// clique que não muda nada não vira passo
		doc.setCell(2, 2, '#');
		check(doc.undo() && !doc.objectAt(4, 4) && doc.cellAt(3, 2) == '#', "desfazer volta um passo");
		check(doc.undo() && written(doc.map()) == start, "desfazer o traço inteiro");
		check(!doc.undo(), "nada mais para desfazer");
		check(doc.redo() && doc.redo() && written(doc.map()) == after, "refazer volta tudo");
		check(!doc.redo(), "nada mais para refazer");
		doc.undo();
		doc.begin();
		doc.setCell(5, 1, '2');
		check(!doc.canRedo(), "editar depois de desfazer apaga o refazer");
		check(doc.modified(), "mudanças marcam modificado");
		doc.markSaved();
		check(!doc.modified(), "salvar limpa a marca");
	}

	std::string fileText(const std::string& path)
	{
		std::ifstream file(path.c_str(), std::ios::binary);
		return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
	}

	void writeFile(const std::string& path, const std::string& text)
	{
		std::ofstream file(path.c_str(), std::ios::binary);
		file << text;
	}

	void testImport()
	{
		// Pasta temporária dentro de tests/ (apagada no fim).
		const std::string dir = "tests/.tmp-import";
		const std::string images = dir + "/images";
		mkdir(dir.c_str(), 0755);
		mkdir(images.c_str(), 0755);
		std::remove((images + "/minha_parede.png").c_str());
		std::remove((images + "/minha_parede-2.png").c_str());
		std::remove((images + "/ja.png").c_str());

		std::set<int> ids;
		check(EditorFiles::nextTextureId(ids) == 1, "catálogo vazio começa no id 1");
		ids.insert(3);
		ids.insert(15);
		check(EditorFiles::nextTextureId(ids) == 16, "id novo é o maior + 1");

		check(EditorFiles::isImageName("a.PNG") && EditorFiles::isImageName("b.jpeg") && !EditorFiles::isImageName("c.txt")
			&& !EditorFiles::isImageName("png"), "reconhece extensões de imagem");
		check(EditorFiles::cleanFileName("Minha Parede É.PNG") == "minha_parede_e.png", "nome limpo sem espaço e acento");

		const std::string catalog = dir + "/textures.txt";
		writeFile(catalog, "// comentário do criador\n1 images/a.png");	// sem quebra no fim
		check(EditorFiles::appendTextureEntry(catalog, 2, "images/b.png"), "acrescenta linha no catálogo");
		check(fileText(catalog) == "// comentário do criador\n1 images/a.png\n2 images/b.png\n",
			"o catálogo mantém o que tinha e ganha a linha no fim");
		std::map<int, std::string> read;
		std::vector<MapMessage> messages;
		check(readTextureCatalog(catalog, read, messages) && read.size() == 2 && read[2] == "images/b.png",
			"o catálogo continua válido");

		const std::string source = dir + "/Minha Parede.png";
		writeFile(source, "imagem A");
		std::string first = EditorFiles::importCopy(source, images);
		check(first == images + "/minha_parede.png" && fileText(first) == "imagem A", "copia com o nome limpo");
		check(EditorFiles::importCopy(source, images) == first, "a mesma imagem de novo não duplica");
		writeFile(source, "imagem B");
		std::string second = EditorFiles::importCopy(source, images);
		check(second == images + "/minha_parede-2.png" && fileText(second) == "imagem B", "nome ocupado ganha sufixo -2");
		writeFile(images + "/ja.png", "dentro");
		check(EditorFiles::importCopy(images + "/ja.png", images) == images + "/ja.png", "imagem que já está na pasta fica");
		std::vector<std::string> listed = EditorFiles::listImages(images);
		check(listed.size() == 3 && listed[0] == "ja.png", "lista as imagens da pasta em ordem");

		std::remove(first.c_str());
		std::remove(second.c_str());
		std::remove((images + "/ja.png").c_str());
		std::remove(source.c_str());
		std::remove(catalog.c_str());
		rmdir(images.c_str());
		rmdir(dir.c_str());
	}

	void testFindGame()
	{
		// O jogo é achado na pasta do editor; sem ele lá, na pasta atual (a raiz do projeto, onde o make test roda).
		const std::string dir = "tests/.tmp-jogo";
		mkdir(dir.c_str(), 0755);
		const std::string beside = dir + "/" + EditorFiles::gameFileName();
		writeFile(beside, "jogo");
		check(EditorFiles::findGame(dir) == beside && EditorFiles::findGame(dir + "/") == beside,
			"acha o jogo na pasta do editor");
		std::remove(beside.c_str());
		bool here = std::ifstream(EditorFiles::gameFileName()).good();
		std::string fallback = EditorFiles::findGame(dir);
		check(here ? fallback == std::string("./") + EditorFiles::gameFileName() : fallback.empty(),
			"sem jogo na pasta do editor, procura na pasta atual");
		check(EditorFiles::findGame("tests/.nao-existe") == fallback, "pasta do editor inexistente cai na atual");
		rmdir(dir.c_str());

		std::string error;
		check(!EditorFiles::launchGame("jogo", "maps/a'b.txt", error) && !error.empty(), "caminho com aspas não abre");
	}

	void testRoundTrip()
	{
		EditorDocument doc;
		doc.newMap(9, 5);
		doc.edit().name = "Teste do editor";
		doc.setCell(4, 1, '#');
		doc.setCell(4, 3, '#');
		MapObject door(MapObject::Door, 4, 2, 0);
		door.locked = true;
		doc.placeObject(door);
		doc.placeObject(MapObject(MapObject::Exit, 7, 2, 0));
		doc.placeObject(enemy("soldado", 6, 1));
		doc.rotateAt(6, 1);
		std::string text = written(doc.map());
		std::istringstream in(text);
		MapData parsed;
		std::vector<MapMessage> messages;
		check(parseMap(in, parsed, messages) && !hasMapErrors(messages), "o que o editor grava é lido sem erro");
		check(written(parsed) == text, "gravar o que foi lido dá o mesmo texto");
		check(parsed.name == "Teste do editor" && parsed.objects.size() == 4, "nome e objetos sobrevivem");
	}
}

int main()
{
	testNewMap();
	testPaintAndObjects();
	testFill();
	testResize();
	testUndo();
	testRoundTrip();
	testImport();
	testFindGame();
	if (failures > 0)
	{
		std::cout << failures << " de " << checks << " verificações do editor falharam." << std::endl;
		return 1;
	}
	std::cout << "ok    editor (" << checks << " verificações)" << std::endl;
	return 0;
}
