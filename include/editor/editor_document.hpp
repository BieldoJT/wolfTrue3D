#ifndef EDITOR_DOCUMENT_HPP
# define EDITOR_DOCUMENT_HPP

# include "map/map_data.hpp"

# include <deque>
# include <string>

// Mapa aberto no editor: as operações de edição sobre MapData e o histórico de desfazer/refazer.
// Só biblioteca padrão (testado por tests/editor_test.cpp, sem SDL/OpenGL).
//
// Regras do editor: um objeto por célula; objeto pintado sobre parede abre a célula; só existe um spawn
// (pintar outro move o spawn); pintar parede ou vazio remove o objeto da célula.
class EditorDocument
{
	public:
		static const std::size_t MAX_UNDO = 100;

		EditorDocument();

		// Mapa novo cercado de paredes, com spawn em 1 1 (largura e altura mínimas 3).
		void newMap(int width, int height);
		// Troca o mapa (aberto de arquivo); limpa o histórico.
		void load(const MapData& map, const std::string& path);

		const MapData& map() const;
		const std::string& path() const;
		void setPath(const std::string& path);
		bool modified() const;
		void markSaved();

		int width() const;
		int height() const;
		bool inside(int col, int row) const;
		char cellAt(int col, int row) const;	// '\0' fora
		// Objeto na célula (0 se não houver).
		const MapObject* objectAt(int col, int row) const;

		// Histórico: chame begin() antes de uma ação (um traço do mouse, um clique, uma mudança de
		// propriedade). Se a ação não mudar nada, a foto é descartada no próximo begin()/undo().
		void begin();
		bool undo();
		bool redo();
		bool canUndo() const;
		bool canRedo() const;

		// Edição (devolvem true se algo mudou). Não chamam begin().
		bool setCell(int col, int row, char cell);	// '#', '1'-'9' ou '.'
		bool placeObject(const MapObject& object);	// col/row do próprio objeto
		bool removeAt(int col, int row);			// objeto da célula; sem objeto, abre a parede
		bool rotateAt(int col, int row);			// +90 graus em spawn/inimigo
		bool fillRect(int col0, int row0, int col1, int row1, char cell);
		bool fillRectObject(int col0, int row0, int col1, int row1, const MapObject& object);
		// Balde: troca a região de células iguais e conectadas (4 vizinhos) à de (col,row).
		bool floodFill(int col, int row, char cell);
		// Muda o tamanho mantendo o canto de cima à esquerda; células novas são parede. Objetos que
		// saem da grade são removidos.
		bool resize(int width, int height);

		// Propriedades (também passam pelo histórico se begin() foi chamado antes).
		MapData& edit();	// acesso direto para texturas, nome e next; marca modificado

	private:
		MapData current;
		std::string filePath;
		std::deque<MapData> undoStack;
		std::deque<MapData> redoStack;
		bool dirty;
		bool pendingSnapshot;	// begin() tirou foto; ainda não se sabe se houve mudança

		void touched();
		void dropUnusedSnapshot();
		void syncSpawn();
		int objectIndex(int col, int row) const;
};

#endif
