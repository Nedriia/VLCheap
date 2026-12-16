#ifndef VLCHEAP_TEXTURE_H
#define VLCHEAP_TEXTURE_H

#include "SDL3/SDL_gpu.h"
#include <vector>
#include <cstdint>
#include <memory>

struct ITexture
{
	virtual ~ITexture() = default;
	virtual void FillPixelData( const std::vector<uint8_t>& _data ) = 0;

	std::vector<uint8_t> m_aPixelData;

	int m_iWidth = 0;
	int m_iHeight = 0;
};

class Texture : public ITexture
{
public:
	Texture() = delete;
	Texture( SDL_GPUDevice* pDevice ) { m_pDevice = pDevice; }
	~Texture();

	static std::unique_ptr<Texture> Create( SDL_GPUDevice* pDevice,const int iWidth,const int iHeight );
	bool InitTexture( const int iWidth,const int iHeight );
	bool InitSampler();
	bool Init( const int iWidth,const int iHeight );
	void FillPixelData( const std::vector<uint8_t>& _data ) override;

	SDL_GPUDevice* m_pDevice = nullptr;
	SDL_GPUTexture* m_pTexture = nullptr;
	SDL_GPUSampler* m_pSampler = nullptr;
	SDL_GPUTransferBuffer* m_pTexturetransferBuffer = nullptr;
};
#endif //VLCHEAP_TEXTURE_H
