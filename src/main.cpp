#include <iostream>
#include <inttypes.h>


#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "RenderDevice.h"
#include "Shader.h"
#include "Pipeline.h"
#include "VideoDecoder.h"
#include "Texture.h"

std::unique_ptr<IRenderDevice>	m_pRenderDevice;
std::unique_ptr<IPipeline>		m_pGraphicPipeline;
std::unique_ptr<VideoDecoder>	m_pVideoDecoder;

int InitApp()
{
	int iResult = m_pRenderDevice->InitWindow();
	if ( iResult != 0 )
		return iResult;
	auto pShaderManager = m_pRenderDevice->CreateShaders();
	if ( pShaderManager == nullptr )
		return -1;

	PipelineDesc oPipelineDesc{};
	oPipelineDesc.m_pShader = pShaderManager.get();
	oPipelineDesc.m_pRenderDevice = m_pRenderDevice.get();
	iResult = m_pGraphicPipeline->CreatePipeline( oPipelineDesc.m_pShader, oPipelineDesc.m_pRenderDevice );
	return iResult;
}

int main( int argc,char* argv[] )
{
	m_pRenderDevice =		std::make_unique<RenderDevice>();
	m_pGraphicPipeline =	std::make_unique<Pipeline>();
	m_pVideoDecoder =		std::make_unique<VideoDecoder>();

	if( InitApp() != 0 || !m_pVideoDecoder->CheckFile( argv[ 1 ] ) )
		return -1;

	m_pVideoDecoder->InitDecoder();

	SDL_Event event;
	bool quit = false;
	while( !quit )
	{
		while( SDL_PollEvent( &event ) )
		{
			switch( event.type )
			{
			case SDL_EVENT_KEY_DOWN:
			{
				if( event.key.key == SDLK_ESCAPE )
					quit = true;
				break;
			}
			case SDL_EVENT_QUIT:
				quit = true;
				break;
			default:
				break;
			}
		}

		if( m_pVideoDecoder->DecodeFrames( m_pGraphicPipeline.get() ) )
		{
			m_pGraphicPipeline->UpdateTexture();
			m_pGraphicPipeline->UpdateFrame();
		}
	}

	return 0;
}

