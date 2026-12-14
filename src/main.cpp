#include <iostream>
#include <inttypes.h>

extern "C" {
#include <libavutil/motion_vector.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <string>

static const char* src_filename = nullptr;
static SDL_Window* window = nullptr;
static SDL_Renderer* renderer = nullptr;
static SDL_GPUDevice* device = nullptr;
static SDL_GPUBuffer* vertexBuffer = nullptr;
static SDL_GPUBuffer* indexBuffer = nullptr;
static SDL_GPUTransferBuffer* transferBuffer = nullptr;
static SDL_GPUTransferBuffer* texturetransferBuffer = nullptr;
static SDL_GPUShader* vertexShader = nullptr;
static SDL_GPUShader* fragmentShader = nullptr;
static SDL_GPUGraphicsPipeline* graphicsPipeline = nullptr;
static SDL_GPUTexture* texture = nullptr;
static SDL_GPUSampler* sampler = nullptr;

struct Vertex
{
	float x,y,z;
	float UV_x, UV_y;
};

static Vertex vertices[]
{
	{ -1.0f,  1.0f, 0.0f, 0.00f, 0.00f },// top left
	{  1.0f,  1.0f, 0.0f, 1.00f, 0.00f },// top right
	{ -1.0f, -1.0f, 0.0f, 0.00f, 1.00f },// bottom left
	{  1.0f, -1.0f, 0.0f, 1.00f, 1.00f }// bottom right
};

unsigned int indices[] = {
	0, 1, 2,
	1, 2, 3
};

SDL_Surface* LoadImage( const char* imageFilename,int desiredChannels )
{
	SDL_Surface* result;
	SDL_PixelFormat format;

	result = SDL_LoadBMP( ( std::string( ASSET_PATH ) + imageFilename ).c_str() );
	if( result == NULL )
	{
		SDL_Log( "Failed to load BMP: %s",SDL_GetError() );
		return NULL;
	}

	if( desiredChannels == 4 )
	{
		format = SDL_PIXELFORMAT_ABGR8888;
	}
	else
	{
		SDL_assert( !"Unexpected desiredChannels" );
		SDL_DestroySurface( result );
		return NULL;
	}
	if( result->format != format )
	{
		SDL_Surface* next = SDL_ConvertSurface( result,format );
		SDL_DestroySurface( result );
		result = next;
	}

	return result;
}

int InitSDL()
{
	window = SDL_CreateWindow( "VLCheap",960,540,SDL_WINDOW_RESIZABLE );
	if( window == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateWindow: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	// create the device
	device = SDL_CreateGPUDevice( SDL_GPU_SHADERFORMAT_SPIRV,true,nullptr );
	if( device == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUDevice: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}
	SDL_Log( "Created GPU device: %s",SDL_GetGPUDeviceDriver( device ) );

	if( !SDL_ClaimWindowForGPUDevice( device,window ) )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_ClaimWindowForGPUDevice: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	// load the vertex shader code
	size_t vertexCodeSize;
	void* vertexCode = SDL_LoadFile( ( std::string( SHADERS_PATH ) + "vertexShader.spv" ).c_str(),&vertexCodeSize);

	// create the vertex shader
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
	vertexShader = SDL_CreateGPUShader( device,&vertexInfo );

	// free the file
	SDL_free( vertexCode );

	// create the fragment shader
	size_t fragmentCodeSize;
	void* fragmentCode = SDL_LoadFile( ( std::string( SHADERS_PATH ) + "fragmentShader.spv" ).c_str(),&fragmentCodeSize );

	// create the fragment shader
	SDL_GPUShaderCreateInfo fragmentInfo{};
	fragmentInfo.code = ( Uint8* )fragmentCode;
	fragmentInfo.code_size = fragmentCodeSize;
	fragmentInfo.entrypoint = "main";
	fragmentInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
	fragmentInfo.stage = SDL_GPU_SHADERSTAGE_FRAGMENT; // fragment shader
	fragmentInfo.num_samplers = 1;
	fragmentInfo.num_storage_buffers = 0;
	fragmentInfo.num_storage_textures = 0;
	fragmentInfo.num_uniform_buffers = 0;

	fragmentShader = SDL_CreateGPUShader( device,&fragmentInfo );

	// free the file
	SDL_free( fragmentCode );

	SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{};

	// bind shaders
	pipelineInfo.vertex_shader = vertexShader;
	pipelineInfo.fragment_shader = fragmentShader;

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
	colorTargetDescriptions[ 0 ].format = SDL_GetGPUSwapchainTextureFormat( device,window );

	pipelineInfo.target_info.num_color_targets = 1;
	pipelineInfo.target_info.color_target_descriptions = colorTargetDescriptions;

	// create the pipeline
	graphicsPipeline = SDL_CreateGPUGraphicsPipeline( device,&pipelineInfo );

	// we don't need to store the shaders after creating the pipeline
	SDL_ReleaseGPUShader( device,vertexShader );
	SDL_ReleaseGPUShader( device,fragmentShader );

	SDL_Surface* imageData1 = LoadImage( "1-bmp-sample-2.bmp",4 );
	if( imageData1 == NULL )
	{
		SDL_Log( "Could not load first image data!" );
		return -1;
	}

	// create the vertex buffer
	SDL_GPUBufferCreateInfo bufferInfo{};
	bufferInfo.size = sizeof( vertices );
	bufferInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
	vertexBuffer = SDL_CreateGPUBuffer( device,&bufferInfo );

	if( vertexBuffer == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUVertexBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	// create the index buffer
	SDL_GPUBufferCreateInfo indexInfo{};
	indexInfo.size = sizeof( indices );
	indexInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
	indexBuffer = SDL_CreateGPUBuffer( device,&indexInfo );

	if( indexBuffer == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUIndexBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	SDL_GPUTextureCreateInfo textureInfo{};
	textureInfo.type = SDL_GPU_TEXTURETYPE_2D;
	textureInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
	textureInfo.width = imageData1->w;
	textureInfo.height = imageData1->h;
	textureInfo.layer_count_or_depth = 1;
	textureInfo.num_levels = 1;
	textureInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;

	texture = SDL_CreateGPUTexture( device,&textureInfo );
	if( texture == nullptr )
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

	sampler = SDL_CreateGPUSampler( device,&samplerInfo );
	if( texture == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUSampler: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

/*-------------------------------------------------------DATA-------------------------------------------------------*/
	// create a transfer buffer to upload to the vertex buffer
	SDL_GPUTransferBufferCreateInfo transferInfo{};
	transferInfo.size = sizeof( vertices ) + sizeof( indices );
	transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
	transferBuffer = SDL_CreateGPUTransferBuffer( device,&transferInfo );

	if( transferBuffer == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUTransferBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}
	
	// map the transfer buffer to a pointer
	Vertex* data = ( Vertex* )SDL_MapGPUTransferBuffer( device,transferBuffer,false );
	if( data == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_MapGPUTransferBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}
	SDL_memcpy( data,( void* )vertices,sizeof( vertices ) );
	SDL_memcpy( data + _countof( vertices ),( void* )indices,sizeof( indices ) );

	SDL_UnmapGPUTransferBuffer( device,transferBuffer );
/*-------------------------------------------------------/DATA-------------------------------------------------------*/

/*-------------------------------------------------------TEXTURE-------------------------------------------------------*/
	// Set up texture data
	const Uint32 imageSizeInBytes = imageData1->w * imageData1->h * 4;

	SDL_GPUTransferBufferCreateInfo textureTransferInfo{};
	textureTransferInfo.size = imageSizeInBytes * 2;
	textureTransferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
	texturetransferBuffer = SDL_CreateGPUTransferBuffer( device,&textureTransferInfo );

	if( texturetransferBuffer == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_CreateGPUTransferBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	Vertex* dataTexture = ( Vertex* )SDL_MapGPUTransferBuffer( device,texturetransferBuffer,false );
	if( dataTexture == nullptr )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_MapGPUTransferBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}
	SDL_memcpy( dataTexture,( void* )imageData1->pixels,imageSizeInBytes );
	SDL_UnmapGPUTransferBuffer( device,texturetransferBuffer );
/*-------------------------------------------------------/TEXTURE-------------------------------------------------------*/

	// start a copy pass
	SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer( device );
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

/*-------------------------------------------------------TEXTURE-------------------------------------------------------*/
	SDL_GPUTextureTransferInfo locationT{};
	locationT.transfer_buffer = texturetransferBuffer;
	locationT.offset = 0;

	SDL_GPUTextureRegion regionTexture{};
	regionTexture.texture = texture;
	regionTexture.w = imageData1->w;
	regionTexture.h = imageData1->h;
	regionTexture.d = 1;
	SDL_UploadToGPUTexture( copyPass,&locationT,&regionTexture,false );
/*-------------------------------------------------------/TEXTURE-------------------------------------------------------*/

	SDL_DestroySurface( imageData1 );
	// end the copy pass
	SDL_EndGPUCopyPass( copyPass );
	if( !SDL_SubmitGPUCommandBuffer( commandBuffer ) )
	{
		SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"SDL_SubmitGPUCommandBuffer: %s",SDL_GetError() );
		return SDL_APP_FAILURE;
	}

	return SDL_APP_CONTINUE;
}

void QuitSDL()
{
	SDL_ReleaseGPUTexture( device, texture );
	SDL_ReleaseGPUSampler( device, sampler );

	SDL_ReleaseGPUBuffer( device,vertexBuffer );
	SDL_ReleaseGPUBuffer( device,indexBuffer );

	SDL_ReleaseGPUTransferBuffer( device,transferBuffer );
	SDL_ReleaseGPUTransferBuffer( device,texturetransferBuffer );

	SDL_ReleaseGPUGraphicsPipeline( device,graphicsPipeline );

	// destroy the GPU device
	SDL_DestroyGPUDevice( device );

	// destroy the window
	SDL_DestroyWindow( window );
}

int main( int argc,char* argv[] )
{
	if( argc >= 2 )
	{
		src_filename = argv[ 1 ];
		AVFormatContext* pFormatCtx = avformat_alloc_context();
		if( !pFormatCtx )
		{
			std::cerr << "ERROR : could not allocate memory for format context" << std::endl;
			return -1;
		}

		/* open input file, and allocate format context */
		if( avformat_open_input( &pFormatCtx,src_filename,nullptr,nullptr ) != 0 )
		{
			std::cerr << "Could not open source file %s" << src_filename << std::endl;
			return -1;
		}
		else
		{
			printf( "Format %s, duration %lld us \n",pFormatCtx->iformat->long_name,pFormatCtx->duration );
		}

		/* retrieve stream information */
		if( avformat_find_stream_info( pFormatCtx,nullptr ) < 0 )
		{
			std::cerr << "Could not find stream information" << std::endl;
			return -1;
		}

		const AVCodec* pCodec = nullptr;
		AVCodecParameters* pCodecParameters = nullptr;
		int iIndexStream = -1;

		for( int i = 0; i < pFormatCtx->nb_streams; ++i )
		{
			AVCodecParameters* pLocalCodecParameters = pFormatCtx->streams[ i ]->codecpar;
			printf( "AVStream->time_base before open coded %d/%d \n",pFormatCtx->streams[ i ]->time_base.num,pFormatCtx->streams[ i ]->time_base.den );
			printf( "AVStream->r_frame_rate before open coded %d/%d \n",pFormatCtx->streams[ i ]->r_frame_rate.num,pFormatCtx->streams[ i ]->r_frame_rate.den );
			printf( "AVStream->start_time %" PRId64"\n",pFormatCtx->streams[ i ]->start_time );
			printf( "AVStream->duration %" PRId64"\n",pFormatCtx->streams[ i ]->duration );

			printf( "\nFinding the proper decoder (CODEC) : \n" );

			if( pLocalCodecParameters != nullptr )
			{
				const AVCodec* pLocalCodec = avcodec_find_decoder( pLocalCodecParameters->codec_id );
				if( pLocalCodec == nullptr )
				{
					std::cerr << "ERROR : Unsupported codec " << pLocalCodecParameters->codec_id << std::endl;
					continue;
				}

				// specific for video and audio
				if( pLocalCodecParameters->codec_type == AVMEDIA_TYPE_VIDEO )
				{
					printf( "Video Codec: resolution %d x %d :\n",pLocalCodecParameters->width,pLocalCodecParameters->height );
					if( iIndexStream == -1 )
					{
						pCodec = pLocalCodec;
						pCodecParameters = pLocalCodecParameters;
						iIndexStream = i;
					}
				}
				else if( pLocalCodecParameters->codec_type == AVMEDIA_TYPE_AUDIO )
				{
					printf( "Audio Codec: %d channels, sample rate %d :\n",pLocalCodecParameters->ch_layout.nb_channels,pLocalCodecParameters->sample_rate );
				}
				printf( "\tCodec %s ID %d bit_rate %lld \n",pLocalCodec->long_name,pLocalCodec->id,pLocalCodecParameters->bit_rate );
			}
		}
		std::cout << std::endl;
		//Will hold context for decode process
		AVCodecContext* pCodecContext = avcodec_alloc_context3( pCodec );
		if( pCodecContext == nullptr )
		{
			std::cerr << "ERROR : could not allocate memory for codec context" << std::endl;
			return -1;
		}

		if( avcodec_parameters_to_context( pCodecContext,pCodecParameters ) < 0 )
		{
			std::cerr << "Failed to allocate memory for AVCodecContext" << std::endl;
			return -1;
		}
		if( avcodec_open2( pCodecContext,pCodec,nullptr ) < 0 )
		{
			std::cerr << "Failed to Initialize the AVCodecContext to use the given AVCodec" << std::endl;
			return -1;
		}

		AVPacket* pPacket = av_packet_alloc();
		if( pPacket == nullptr )
		{
			std::cerr << "ERROR : failed to allocate memory for AVPacket" << std::endl;
			return -1;
		}
		AVFrame* pFrame = av_frame_alloc();
		if( pFrame == nullptr )
		{
			std::cerr << "ERROR : failed to allocate memory for AVFrame" << std::endl;
			return -1;
		}

		while( av_read_frame( pFormatCtx,pPacket ) >= 0 )
		{
			if( pPacket->stream_index != iIndexStream )
				continue;

			int iAns = avcodec_send_packet( pCodecContext,pPacket );//send the raw data packet (compressed frame) to the decoder, through the codec context
			if( iAns >= 0 )
			{
				iAns = avcodec_receive_frame( pCodecContext,pFrame ); //receive the raw data frame (uncompressed frame) from the decoder, through the same codec context
				switch( iAns )
				{
				case 0:
				{
					printf( "Frame %" PRId64"( type = %c,size = %" PRId64" bytes,format = %d ) pts %" PRId64" \n",
						pCodecContext->frame_num,
						av_get_picture_type_char( pFrame->pict_type ),
						pFrame->pkt_dts,
						pFrame->format,
						pFrame->pts
					);
					break;
				}
				case AVERROR( EINVAL ):
				{
					std::cerr << "Codec not opened, it is an encoder, or requires flush" << std::endl;
					break;
				}
				case AVERROR( ENOMEM ):
				{
					std::cerr << "Failed to add packet to internal queue, or similar" << std::endl;
					break;
				}
				case AVERROR( AVERROR_EOF ):
				case AVERROR( EAGAIN ):
					break;

				default:
					std::cerr << "Case " << iAns << " in av_read_frame is not handled" << std::endl;
					break;
				}
			}
			av_packet_unref( pPacket );
		}

		avformat_close_input( &pFormatCtx );
		av_packet_free( &pPacket );
		av_frame_free( &pFrame );
		avcodec_free_context( &pCodecContext );
	}

	if( InitSDL() != SDL_APP_CONTINUE )
		return -1;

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

		// acquire the command buffer
		SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer( device );

		// get the swapchain texture
		SDL_GPUTexture* swapchainTexture;
		Uint32 width,height;
		SDL_WaitAndAcquireGPUSwapchainTexture( commandBuffer,window,&swapchainTexture,&width,&height );

		// end the frame early if a swapchain texture is not available
		if( swapchainTexture == nullptr )
		{
			// you must always submit the command buffer
			SDL_SubmitGPUCommandBuffer( commandBuffer );
			continue;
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
		samplerBindig[ 0 ].texture = texture;
		samplerBindig[ 0 ].sampler = sampler;
		SDL_BindGPUFragmentSamplers( renderPass,0,samplerBindig,1 );

		SDL_DrawGPUIndexedPrimitives( renderPass,6,1,0,0,0 );
		SDL_EndGPURenderPass( renderPass );

		SDL_SubmitGPUCommandBuffer( commandBuffer );
	}

	QuitSDL();
	return 0;
}

