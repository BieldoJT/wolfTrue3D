#version 330 core
out vec4 FragColor;

in vec2 TexCoord;

uniform sampler2D ourTexture;
// Recorte da textura (deslocamento xy, escala zw), o mesmo do vertex shader.
uniform vec4 uvRect;
// Sprites (folhas e arma na mão): prende a coordenada dentro do quadro, com meia textura de margem.
// Sem isso o filtro linear + GL_REPEAT mistura a borda do quadro com o lado oposto da imagem
// (ou com o quadro vizinho da folha) e aparece um risco escuro na borda do sprite.
// Chão, teto e paredes repetem a textura e deixam desligado.
uniform bool clampToRect;

void main()
{
	vec2 uv = TexCoord;
	if (clampToRect)
	{
		vec2 halfTexel = 0.5 / vec2(textureSize(ourTexture, 0));
		uv = clamp(uv, uvRect.xy + halfTexel, uvRect.xy + uvRect.zw - halfTexel);
	}
	vec4 color = texture(ourTexture, uv);
	// Pixels transparentes dos sprites não desenham (nem escrevem profundidade).
	if (color.a < 0.5)
		discard;
	FragColor = color;
}
