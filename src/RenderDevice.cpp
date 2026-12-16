#include <SDL3/SDL.h>
#include <iostream>
#include "RenderDevice.h"

#include <algorithm>

int constexpr DefaultWidth = 1280;
int constexpr DefaultHeight = 720;

RenderDevice::RenderDevice() :
	m_pWindow( nullptr ),
	m_pDevice( nullptr )
{

}

RenderDevice::~RenderDevice()
{
	SDL_DestroyGPUDevice( m_pDevice );
	SDL_DestroyWindow( m_pWindow );
}

int RenderDevice::InitWindow()
{
	m_pWindow = SDL_CreateWindow( "VLCheap",DefaultWidth,DefaultHeight,SDL_WINDOW_RESIZABLE );
	if( m_pWindow == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateWindow: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	if( CreateGPUDevice() != SDL_APP_CONTINUE ) return SDL_APP_FAILURE;
	if( ClaimWindowForGPUDevice() != SDL_APP_CONTINUE ) return SDL_APP_FAILURE;
	return SDL_APP_CONTINUE;
}

std::unique_ptr<IShader> RenderDevice::CreateShaders()
{
	std::unique_ptr pShaderManager = std::make_unique<Shader>();
	int iResult = pShaderManager->CreateShaders( m_pDevice );
	return iResult == SDL_APP_CONTINUE ? std::move( pShaderManager ) : nullptr;
}

int RenderDevice::CreateGPUDevice()
{
	m_pDevice = SDL_CreateGPUDevice( SDL_GPU_SHADERFORMAT_SPIRV,true,nullptr );
	if( m_pDevice == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUDevice: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}
	return SDL_APP_CONTINUE;
}

int RenderDevice::ClaimWindowForGPUDevice()
{
	if( !SDL_ClaimWindowForGPUDevice( m_pDevice,m_pWindow ) )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_ClaimWindowForGPUDevice: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}
	return SDL_APP_CONTINUE;
}

void RenderDevice::WindowDeleter::operator()( SDL_Window* _window ) const noexcept
{
	SDL_DestroyWindow( _window );
}

void RenderDevice::DeviceDeleter::operator()( SDL_GPUDevice* _device ) const noexcept
{
	SDL_DestroyGPUDevice( _device );
}