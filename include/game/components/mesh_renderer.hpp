#ifndef GAME_MESH_RENDERER_HPP
# define GAME_MESH_RENDERER_HPP

class Mesh;

struct MeshRenderer
{
	Mesh* mesh;
	int textureId;
	bool billboard;	// gira em Y para ficar de frente para a câmera (sprites)
	int frameCount;	// quadros lado a lado na textura (folha de sprites); 1 = imagem inteira;
					// 0 = quadros quadrados, contados pelo tamanho da textura (largura / (altura / rows))
	int frame;		// quadro desenhado (coluna da folha)
	int rows;		// direções da folha (linhas): 1, ou 8 vistas a cada 45° escolhidas pela câmera
	float facing;	// para onde o sprite olha (radianos, atan2(z, x)); escolhe a linha quando rows > 1
	bool visible;

	MeshRenderer()
		: mesh(0),
		  textureId(0),
		  billboard(false),
		  frameCount(1),
		  frame(0),
		  rows(1),
		  facing(0.0f),
		  visible(true)
	{}
};

#endif
