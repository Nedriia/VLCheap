#include "Pipeline.h"
#include <SDL3/SDL.h>
#include <iostream>
#include "Shader.h"
#include "RenderDevice.h"
#include "Texture.h"

struct Vertex
{
	float x,y,z;
	float UV_x,UV_y;
};

static Vertex vertices[]
{
	{ -1.0f,  1.0f, 0.0f, 0.00f, 0.00f },// top left
	{ 1.0f,  1.0f, 0.0f, 1.00f, 0.00f },// top right
	{ -1.0f, -1.0f, 0.0f, 0.00f, 1.00f },// bottom left
	{ 1.0f, -1.0f, 0.0f, 1.00f, 1.00f }// bottom right
};

unsigned int indices[] = {
	0, 1, 2,
	1, 2, 3
};

Texture::~Texture()
{
	SDL_ReleaseGPUTexture( m_pDevice, texture );
	SDL_ReleaseGPUSampler( m_pDevice, sampler );

	SDL_ReleaseGPUTransferBuffer( m_pDevice,texturetransferBuffer );
}

Pipeline::Pipeline() :
	graphicsPipeline( nullptr ),
	vertexBuffer( nullptr ),
	indexBuffer( nullptr ),
	transferBuffer( nullptr ),

	m_pDevice( nullptr ),
	m_pWindow( nullptr )
{

}

Pipeline::~Pipeline()
{
	SDL_ReleaseGPUBuffer( m_pDevice,vertexBuffer );
	SDL_ReleaseGPUBuffer( m_pDevice,indexBuffer );

	SDL_ReleaseGPUTransferBuffer( m_pDevice,transferBuffer );

	SDL_ReleaseGPUGraphicsPipeline( m_pDevice,graphicsPipeline );
}

int Pipeline::CreatePipeline( IShader* _pShader,IRenderDevice* _pRenderDevice )
{
	auto pRenderDevice = reinterpret_cast< RenderDevice* >( _pRenderDevice );
	auto pShader = reinterpret_cast< Shader* >( _pShader );

	this->m_pDevice = pRenderDevice->GetGPUDevice();
	this->m_pWindow = pRenderDevice->GetWindow();

	SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{};
	//bind shaders
	pipelineInfo.vertex_shader = pShader->GetVertexShader();
	pipelineInfo.fragment_shader = pShader->GetFragShader();

	// draw triangles
	pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

	// describe the vertex buffers
	SDL_GPUVertexBufferDescription vertexBufferDescriptions[ 1 ];
	vertexBufferDescriptions[ 0 ].slot = 0;
	vertexBufferDescriptions[ 0 ].input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
	vertexBufferDescriptions[ 0 ].instance_step_rate = 0;
	vertexBufferDescriptions[ 0 ].pitch = sizeof( Vertex );

	pipelineInfo.vertex_input_state.num_vertex_buffers = 1;
	pipelineInfo.vertex_input_state.vertex_buffer_descriptions = vertexBufferDescriptions;

	// describe the vertex attribute
	SDL_GPUVertexAttribute vertexAttributes[ 2 ];

	// a_position
	vertexAttributes[ 0 ].buffer_slot = 0; // fetch data from the buffer at slot 0
	vertexAttributes[ 0 ].location = 0; // layout (location = 0) in shader
	vertexAttributes[ 0 ].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3; //vec3
	vertexAttributes[ 0 ].offset = 0; // start from the first byte from current buffer position

	// a_color
	vertexAttributes[ 1 ].buffer_slot = 0; // use buffer at slot 0
	vertexAttributes[ 1 ].location = 1; // layout (location = 1) in shader
	vertexAttributes[ 1 ].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
	vertexAttributes[ 1 ].offset = sizeof( float ) * 3; // 4th float from current buffer position

	pipelineInfo.vertex_input_state.num_vertex_attributes = 2;
	pipelineInfo.vertex_input_state.vertex_attributes = vertexAttributes;

	// describe the color target
	SDL_GPUColorTargetDescription colorTargetDescriptions[ 1 ];
	colorTargetDescriptions[ 0 ] = {};
	colorTargetDescriptions[ 0 ].format = SDL_GetGPUSwapchainTextureFormat( pRenderDevice->GetGPUDevice(),pRenderDevice->GetWindow() );

	pipelineInfo.target_info.num_color_targets = 1;
	pipelineInfo.target_info.color_target_descriptions = colorTargetDescriptions;

	// create the pipeline
	graphicsPipeline = SDL_CreateGPUGraphicsPipeline( pRenderDevice->GetGPUDevice(),&pipelineInfo );
	if( graphicsPipeline == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUGraphicsPipeline: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	// create the vertex buffer
	SDL_GPUBufferCreateInfo bufferInfo{};
	bufferInfo.size = sizeof( vertices );
	bufferInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
	vertexBuffer = SDL_CreateGPUBuffer( pRenderDevice->GetGPUDevice(),&bufferInfo );

	if( vertexBuffer == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUVertexBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	// create the index buffer
	SDL_GPUBufferCreateInfo indexInfo{};
	indexInfo.size = sizeof( indices );
	indexInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
	indexBuffer = SDL_CreateGPUBuffer( pRenderDevice->GetGPUDevice(),&indexInfo );

	if( indexBuffer == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUIndexBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}
	int width = 0;
	int height = 0;
	SDL_GetWindowSize( pRenderDevice->GetWindow(),&width,&height );
	CreateTexture( width,height );
	m_pTexture->pixelData.resize( static_cast< size_t >( width ) * height );

	SDL_GPUTextureCreateInfo textureInfo{};
	textureInfo.type = SDL_GPU_TEXTURETYPE_2D;
	textureInfo.format = SDL_GPU_TEXTUREFORMAT_R8_UNORM;
	textureInfo.width = width;
	textureInfo.height = height;
	textureInfo.layer_count_or_depth = 1;
	textureInfo.num_levels = 1;
	textureInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;

	m_pTexture->texture = SDL_CreateGPUTexture( pRenderDevice->GetGPUDevice(),&textureInfo );
	if( m_pTexture->texture == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUTexture: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	SDL_GPUSamplerCreateInfo samplerInfo{};
	samplerInfo.min_filter = SDL_GPU_FILTER_NEAREST;
	samplerInfo.mag_filter = SDL_GPU_FILTER_NEAREST;
	samplerInfo.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
	samplerInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	samplerInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;

	m_pTexture->sampler = SDL_CreateGPUSampler( pRenderDevice->GetGPUDevice(),&samplerInfo );
	if( m_pTexture->sampler == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUSampler: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	/*-------------------------------------------------------DATA-------------------------------------------------------*/
		// create a transfer buffer to upload to the vertex buffer
	SDL_GPUTransferBufferCreateInfo transferInfo{};
	transferInfo.size = sizeof( vertices ) + sizeof( indices );
	transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
	transferBuffer = SDL_CreateGPUTransferBuffer( pRenderDevice->GetGPUDevice(),&transferInfo );

	if( transferBuffer == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUTransferBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	// map the transfer buffer to a pointer
	Vertex* data = ( Vertex* )SDL_MapGPUTransferBuffer( pRenderDevice->GetGPUDevice(),transferBuffer,false );
	if( data == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_MapGPUTransferBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}
	SDL_memcpy( data,( void* )vertices,sizeof( vertices ) );
	SDL_memcpy( data + std::size( vertices ),( void* )indices,sizeof( indices ) );

	SDL_UnmapGPUTransferBuffer( pRenderDevice->GetGPUDevice(),transferBuffer );
	/*-------------------------------------------------------/DATA-------------------------------------------------------*/

	// start a copy pass
	SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer( pRenderDevice->GetGPUDevice() );
	if( commandBuffer == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_AcquireGPUCommandBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}
	SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass( commandBuffer );
	if( copyPass == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_BeginGPUCopyPass: %s",SDL_GetError() );
		SDL_CancelGPUCommandBuffer( commandBuffer );
		return SDL_APP_FAILURE;
	}

	/*-------------------------------------------------------VERTEX-------------------------------------------------------*/
		// where is the data
	SDL_GPUTransferBufferLocation locationV{};
	locationV.transfer_buffer = transferBuffer;
	locationV.offset = 0; // start from the beginning

	// where to upload the data
	SDL_GPUBufferRegion regionVertices{};
	regionVertices.buffer = vertexBuffer;
	regionVertices.size = sizeof( vertices ); // size of the data in bytes
	regionVertices.offset = 0; // begin writing from the first vertex

	SDL_UploadToGPUBuffer( copyPass,&locationV,&regionVertices,false );
	/*-------------------------------------------------------/VERTEX-------------------------------------------------------*/

	/*-------------------------------------------------------INDICES-------------------------------------------------------*/
	SDL_GPUTransferBufferLocation locationI{};
	locationI.transfer_buffer = transferBuffer;
	locationI.offset = sizeof( vertices );

	SDL_GPUBufferRegion regionIndices{};
	regionIndices.buffer = indexBuffer;
	regionIndices.size = sizeof( indices );
	regionIndices.offset = 0;
	SDL_UploadToGPUBuffer( copyPass,&locationI,&regionIndices,false );
	/*-------------------------------------------------------/INDICES-------------------------------------------------------*/

		// end the copy pass
	SDL_EndGPUCopyPass( copyPass );
	if( !SDL_SubmitGPUCommandBuffer( commandBuffer ) )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_SubmitGPUCommandBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	return SDL_APP_CONTINUE;
}

void Pipeline::UpdateFrame()
{
	// acquire the command buffer
	SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer( m_pDevice );

	// get the swapchain texture
	SDL_GPUTexture* swapchainTexture;
	Uint32 width,height;
	SDL_WaitAndAcquireGPUSwapchainTexture( commandBuffer,m_pWindow,&swapchainTexture,&width,&height );

	// end the frame early if a swapchain texture is not available
	if( swapchainTexture == nullptr )
	{
		// you must always submit the command buffer
		SDL_SubmitGPUCommandBuffer( commandBuffer );
		return;
	}

	// create the color target
	SDL_GPUColorTargetInfo colorTargetInfo{};
	colorTargetInfo.clear_color = { 240 / 255.0f, 240 / 255.0f, 240 / 255.0f, 255 / 255.0f };
	colorTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
	colorTargetInfo.store_op = SDL_GPU_STOREOP_STORE;
	colorTargetInfo.texture = swapchainTexture;

	// begin a render pass
	SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass( commandBuffer,&colorTargetInfo,1,NULL );

	// bind the pipeline
	SDL_BindGPUGraphicsPipeline( renderPass,graphicsPipeline );

	// bind the vertex buffer
	SDL_GPUBufferBinding bufferBindings[ 1 ];
	bufferBindings[ 0 ].buffer = vertexBuffer;
	bufferBindings[ 0 ].offset = 0;

	SDL_BindGPUVertexBuffers( renderPass,0,bufferBindings,1 );

	SDL_GPUBufferBinding bufferBindingsIndices[ 1 ];
	bufferBindingsIndices[ 0 ].buffer = indexBuffer;
	bufferBindingsIndices[ 0 ].offset = 0;

	SDL_BindGPUIndexBuffer( renderPass,bufferBindingsIndices,SDL_GPU_INDEXELEMENTSIZE_32BIT );

	SDL_GPUTextureSamplerBinding samplerBindig[ 1 ];
	samplerBindig[ 0 ].texture = m_pTexture->texture;
	samplerBindig[ 0 ].sampler = m_pTexture->sampler;
	SDL_BindGPUFragmentSamplers( renderPass,0,samplerBindig,1 );

	SDL_DrawGPUIndexedPrimitives( renderPass,6,1,0,0,0 );
	SDL_EndGPURenderPass( renderPass );

	SDL_SubmitGPUCommandBuffer( commandBuffer );
}

void Pipeline::UpdateTexture()
{
	// start a copy pass
	SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer( m_pDevice );
	if( commandBuffer == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_AcquireGPUCommandBuffer: %s",SDL_GetError() );
		return;
	}
	SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass( commandBuffer );
	if( copyPass == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_BeginGPUCopyPass: %s",SDL_GetError() );
		SDL_CancelGPUCommandBuffer( commandBuffer );
		return;
	}

	// Set up texture data
	const Uint32 imageSizeInBytes = m_pTexture->width * m_pTexture->height * sizeof( uint8_t );

	if( m_pTexture->texturetransferBuffer == nullptr )
	{
		SDL_GPUTransferBufferCreateInfo textureTransferInfo{};
		textureTransferInfo.size = imageSizeInBytes * 2;
		textureTransferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
		m_pTexture->texturetransferBuffer = SDL_CreateGPUTransferBuffer( m_pDevice,&textureTransferInfo );

		if( m_pTexture->texturetransferBuffer == nullptr )
		{
			SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUTransferBuffer: %s",SDL_GetError() );
			return;
		}
	}

	Vertex* dataTexture = ( Vertex* )SDL_MapGPUTransferBuffer( m_pDevice,m_pTexture->texturetransferBuffer,false );
	if( dataTexture == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_MapGPUTransferBuffer: %s",SDL_GetError() );
		return;
	}
	SDL_memcpy( dataTexture,m_pTexture->pixelData.data(),imageSizeInBytes );
	SDL_UnmapGPUTransferBuffer( m_pDevice,m_pTexture->texturetransferBuffer );

	SDL_GPUTextureTransferInfo locationT{};
	locationT.transfer_buffer = m_pTexture->texturetransferBuffer;
	locationT.offset = 0;

	SDL_GPUTextureRegion regionTexture{};
	regionTexture.texture = m_pTexture->texture;
	regionTexture.w = m_pTexture->width;
	regionTexture.h = m_pTexture->height;
	regionTexture.d = 1;
	SDL_UploadToGPUTexture( copyPass,&locationT,&regionTexture,false );

	SDL_EndGPUCopyPass( copyPass );
	if( !SDL_SubmitGPUCommandBuffer( commandBuffer ) )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_SubmitGPUCommandBuffer: %s",SDL_GetError() );
		return;
	}
}

void Pipeline::CreateTexture( const int iWidth, const int iHeight )
{
	if ( m_pDevice == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"Try to create a texture without a proper SDL_GPUDevice" );
		return;
	}
	if ( m_pTexture != nullptr )
		m_pTexture.reset();

	m_pTexture = std::make_unique<Texture>( m_pDevice );
	m_pTexture->width = iWidth;
	m_pTexture->height = iHeight;
}

ITexture* Pipeline::GetTexture() const
{
	return m_pTexture.get();
}
