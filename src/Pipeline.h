#ifndef VLCHEAP_SDL_PIPELINE_H
#define VLCHEAP_SDL_PIPELINE_H
#include "SDL3/SDL_gpu.h"
#include <iostream>
struct IPipeline { virtual ~IPipeline() = default; };

struct SDL_GPUGraphicsPipelineCreateInfo;
class Shader;
class RenderDevice;
class Pipeline : public IPipeline
{
	public :
		Pipeline();
		~Pipeline();
		int CreatePipeline( Shader* pShader, RenderDevice* pRenderDevice );
		void UpdateFrame();

	private:
		SDL_GPUGraphicsPipeline* graphicsPipeline;
		SDL_GPUBuffer* vertexBuffer;
		SDL_GPUBuffer* indexBuffer;
		SDL_GPUTexture* texture;
		SDL_GPUSampler* sampler;
		SDL_GPUTransferBuffer* transferBuffer;
		SDL_GPUTransferBuffer* texturetransferBuffer;

		SDL_GPUDevice*	m_pDevice;
		SDL_Window*		m_pWindow;
};


#endif //VLCHEAP_SDL_PIPELINE_H
