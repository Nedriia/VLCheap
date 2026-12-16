#include "Shader.h"
#include <SDL3/SDL.h>
#include <string>
#include <memory>

Shader::~Shader()
{
	SDL_ReleaseGPUShader( m_pDevice, m_pVertexShader );
	SDL_ReleaseGPUShader( m_pDevice, m_pFragmentShader );
}

int Shader::CreateShaders( SDL_GPUDevice* _oDevice )
{
	if( _oDevice == nullptr )
		return SDL_APP_FAILURE;

	this->m_pDevice = _oDevice;
	if( CreateVertexShader() != SDL_APP_CONTINUE ) return SDL_APP_FAILURE;
	if( CreateFragShader() != SDL_APP_CONTINUE ) return SDL_APP_FAILURE;

	return SDL_APP_CONTINUE;
}

void Shader::ReleaseShaders()
{
	SDL_ReleaseGPUShader( m_pDevice,m_pVertexShader );
	SDL_ReleaseGPUShader( m_pDevice,m_pFragmentShader );
}

int Shader::CreateVertexShader()
{
	size_t vertexCodeSize;
	void* vertexCode = SDL_LoadFile( ( std::string( SHADERS_PATH ) + "vertexShader.spv" ).c_str(),&vertexCodeSize );
	if( vertexCode == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_LoadFile: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	SDL_GPUShaderCreateInfo vertexInfo{};
	vertexInfo.code = ( Uint8* )vertexCode; //convert to an array of bytes
	vertexInfo.code_size = vertexCodeSize;
	vertexInfo.entrypoint = "main";
	vertexInfo.format = SDL_GPU_SHADERFORMAT_SPIRV; // loading .spv shaders
	vertexInfo.stage = SDL_GPU_SHADERSTAGE_VERTEX; // vertex shader
	vertexInfo.num_samplers = 0;
	vertexInfo.num_storage_buffers = 0;
	vertexInfo.num_storage_textures = 0;
	vertexInfo.num_uniform_buffers = 0;
	m_pVertexShader = SDL_CreateGPUShader( m_pDevice,&vertexInfo );

	SDL_free( vertexCode );
	if( m_pVertexShader == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUShader: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	return SDL_APP_CONTINUE;
}

int Shader::CreateFragShader()
{
	size_t fragmentCodeSize;
	void* fragmentCode = SDL_LoadFile( ( std::string( SHADERS_PATH ) + "fragmentShader.spv" ).c_str(),&fragmentCodeSize );
	if( fragmentCode == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_LoadFile: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	SDL_GPUShaderCreateInfo fragmentInfo{};
	fragmentInfo.code = ( Uint8* )fragmentCode;
	fragmentInfo.code_size = fragmentCodeSize;
	fragmentInfo.entrypoint = "main";
	fragmentInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
	fragmentInfo.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
	fragmentInfo.num_samplers = 1;
	fragmentInfo.num_storage_buffers = 0;
	fragmentInfo.num_storage_textures = 0;
	fragmentInfo.num_uniform_buffers = 0;

	m_pFragmentShader = SDL_CreateGPUShader( m_pDevice,&fragmentInfo );

	SDL_free( fragmentCode );
	if( m_pFragmentShader == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUShader: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	return SDL_APP_CONTINUE;
}