#include "Texture.h"
#include <memory>
#include <SDL3/SDL_log.h>
#include "VideoDecoder.h"

std::unique_ptr<Texture> Texture::Create( SDL_GPUDevice* pDevice,const int iWidth,const int iHeight )
{
	auto pTexture = std::make_unique<Texture>( pDevice );
	if( !pTexture->Init( iWidth,iHeight ) || !pTexture->InitSampler() )
		return nullptr;
	return pTexture;
}

bool Texture::Init( const int iWidth,const int iHeight )
{
	m_iWidth = iWidth;
	m_iHeight = iHeight;

	SDL_GPUTextureCreateInfo textureInfo{};
	textureInfo.type = SDL_GPU_TEXTURETYPE_2D;
	textureInfo.format = SDL_GPU_TEXTUREFORMAT_R8_UNORM;
	textureInfo.width = m_iWidth;
	textureInfo.height = m_iHeight;
	textureInfo.layer_count_or_depth = 1;
	textureInfo.num_levels = 1;
	textureInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;

	m_pTexture = SDL_CreateGPUTexture( m_pDevice,&textureInfo );

	if( m_pTexture == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUTexture: %s",SDL_GetError() );
		return false;
	}

	m_aPixelData.resize( static_cast< size_t >( m_iWidth ) * m_iHeight );
	return true;
}


bool Texture::InitSampler()
{
	SDL_GPUSamplerCreateInfo samplerInfo{};
	samplerInfo.min_filter = SDL_GPU_FILTER_NEAREST;
	samplerInfo.mag_filter = SDL_GPU_FILTER_NEAREST;
	samplerInfo.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
	samplerInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	samplerInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;

	m_pSampler = SDL_CreateGPUSampler( m_pDevice,&samplerInfo );
	if( m_pSampler == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUSampler: %s",SDL_GetError() );
		return false;
	}

	return true;
}

void Texture::FillPixelData( const std::vector<uint8_t>& _data )
{
	memcpy( ( void* )( m_aPixelData.data() ), ( const void* )_data.data(), _data.size() );
}