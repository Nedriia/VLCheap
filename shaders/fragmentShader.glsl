#version 460

layout(location = 0) in vec2 TexCoord;
layout(location = 0) out vec4 FragColor;

layout(set = 2, binding = 0) uniform sampler2D oTexture;

void main()
{
	FragColor = texture(oTexture, TexCoord);
}