#include <iostream>
#include <inttypes.h>

extern "C" {
#include <libavutil/motion_vector.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

static const char* src_filename = nullptr;
static SDL_Window *window = nullptr;
static SDL_Renderer *renderer = nullptr;
static SDL_GPUDevice* device = nullptr;

int InitSDL()
{
	window = SDL_CreateWindow("VLCheap", 960, 540, SDL_WINDOW_RESIZABLE );
	if ( window == nullptr )
		return SDL_APP_FAILURE;

	// create the device
	device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, nullptr );
	if ( device == nullptr )
		return SDL_APP_FAILURE;

	SDL_ClaimWindowForGPUDevice(device, window);

	return SDL_APP_CONTINUE;
}

void QuitSDL()
{
	// destroy the GPU device
	SDL_DestroyGPUDevice(device);

	// destroy the window
	SDL_DestroyWindow(window);
}

int main( int argc,char* argv[] )
{
	if( argc >= 2 )
	{
		src_filename = argv[1];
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

		if ( InitSDL() != SDL_APP_CONTINUE )
			return -1;

		const AVCodec* pCodec = nullptr;
		AVCodecParameters* pCodecParameters = nullptr;
		int iIndexStream = -1;

		for( int i = 0; i < pFormatCtx->nb_streams; ++i )
		{
			AVCodecParameters* pLocalCodecParameters = pFormatCtx->streams[ i ]->codecpar;
			printf( "AVStream->time_base before open coded %d/%d \n",pFormatCtx->streams[ i ]->time_base.num,pFormatCtx->streams[ i ]->time_base.den );
			printf( "AVStream->r_frame_rate before open coded %d/%d \n",pFormatCtx->streams[ i ]->r_frame_rate.num,pFormatCtx->streams[ i ]->r_frame_rate.den );
			printf( "AVStream->start_time %" PRId64"\n",pFormatCtx->streams[ i ]->start_time );
			printf( "AVStream->duration %" PRId64"\n",pFormatCtx->streams[i]->duration);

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
					if ( iIndexStream == -1 )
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
			std::cerr << "Failed to Initialize the AVCodecContext to use the given AVCodec"<< std::endl;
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
			if ( pPacket->stream_index != iIndexStream )
				continue;

			int iAns = avcodec_send_packet( pCodecContext,pPacket );//send the raw data packet (compressed frame) to the decoder, through the codec context
			if ( iAns >= 0 )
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
					if ( event.key.key == SDLK_ESCAPE )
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
	}

	QuitSDL();
	return 0;
}

