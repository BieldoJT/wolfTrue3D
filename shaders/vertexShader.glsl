#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

uniform mat4 transform;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
// Recorte da textura: xy = deslocamento, zw = escala (folhas de sprites; 0,0,1,1 = imagem inteira)
uniform vec4 uvRect;

void main()
{
	gl_Position = projection * view * model * vec4(aPos, 1.0);
	TexCoord = uvRect.xy + aTexCoord * uvRect.zw;
}
