#ifndef GAME_MESH_RENDERER_HPP
# define GAME_MESH_RENDERER_HPP

class Mesh;

struct MeshRenderer
{
	Mesh* mesh;
	int textureId;
	bool billboard;	// gira em Y para ficar de frente para a câmera (sprites)
	int frameCount;	// quadros lado a lado na textura (folha de sprites); 1 = imagem inteira
	int frame;		// quadro desenhado
	bool visible;

	MeshRenderer()
		: mesh(0),
		  textureId(0),
		  billboard(false),
		  frameCount(1),
		  frame(0),
		  visible(true)
	{}
};

#endif
