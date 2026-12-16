#ifndef VLCHEAP_TEXTURE_H
#define VLCHEAP_TEXTURE_H

#include "SDL3/SDL_gpu.h"
#include <vector>

struct ITexture
{
	virtual ~ITexture() = default;

	std::vector<uint8_t> pixelData;

	int width = 0;
	int height = 0;
};

class Texture : public ITexture
{
public:
	Texture( SDL_GPUDevice* pDevice ) { m_pDevice = pDevice; }
	~Texture();

	SDL_GPUDevice* m_pDevice = nullptr;
	SDL_GPUTexture* texture = nullptr;
	SDL_GPUSampler* sampler = nullptr;
	SDL_GPUTransferBuffer* texturetransferBuffer = nullptr;
};
#endif //VLCHEAP_TEXTURE_H
