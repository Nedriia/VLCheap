#include <iostream>
#include <inttypes.h>


#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "RenderDevice.h"
#include "Shader.h"
#include "Pipeline.h"
#include "VideoDecoder.h"

std::unique_ptr<RenderDevice>	m_pRenderDevice;
std::unique_ptr<Pipeline>		m_pGraphicPipeline;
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
	m_pGraphicPipeline->CreatePipeline( reinterpret_cast<Shader*>(oPipelineDesc.m_pShader ), reinterpret_cast<RenderDevice*>( oPipelineDesc.m_pRenderDevice ) );
	return 0;
}

int main( int argc,char* argv[] )
{
	m_pRenderDevice = std::make_unique<RenderDevice>();
	m_pGraphicPipeline = std::make_unique<Pipeline>();
	m_pVideoDecoder = std::make_unique<VideoDecoder>();

	if( InitApp() != SDL_APP_CONTINUE )
		return -1;

	m_pVideoDecoder->DecodeFrames( argv[ 1 ] );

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
		m_pGraphicPipeline->UpdateFrame();
	}

	return 0;
}

