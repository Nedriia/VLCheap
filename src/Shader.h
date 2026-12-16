#ifndef VLCHEAP_SHADER_H
#define VLCHEAP_SHADER_H

#include <iostream>
struct IShader { virtual ~IShader() = default; };

struct SDL_GPUShader;
struct SDL_GPUDevice;
class Shader : public IShader
{
public:
	~Shader();
	int CreateShaders( SDL_GPUDevice* _oDevice );
	void ReleaseShaders();
	int CreateVertexShader();
	int CreateFragShader();

	SDL_GPUShader* GetVertexShader() const { return m_pVertexShader; }
	SDL_GPUShader* GetFragShader() const { return m_pFragmentShader; }
private:
	SDL_GPUShader* m_pVertexShader = nullptr;
	SDL_GPUShader* m_pFragmentShader = nullptr;
	SDL_GPUDevice* m_pDevice = nullptr;
};


#endif //VLCHEAP_SDL_SHADER_H
