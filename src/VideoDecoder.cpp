#include "VideoDecoder.h"

extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/frame.h>
#include <libavutil/imgutils.h>
}
#include <iostream>
#include "Pipeline.h"
#include "Texture.h"
#include <SDL3/SDL_render.h >

void VideoDecoder::DecodeFrames( IPipeline* pGraphicPipeline, const char* sFileName )
{
	if ( sFileName == nullptr )
		return;

	AVFormatContext* pFormatCtx = avformat_alloc_context();
	if( !pFormatCtx )
	{
		std::cerr << "ERROR : could not allocate memory for format context" << std::endl;
		return;
	}

	/* open input file, and allocate format context */
	if( avformat_open_input( &pFormatCtx,sFileName,nullptr,nullptr ) != 0 )
	{
		std::cerr << "Could not open source file %s" << sFileName << std::endl;
		return;
	}
	else
	{
		printf( "Format %s, duration %lld us \n",pFormatCtx->iformat->long_name,pFormatCtx->duration );
	}

	/* retrieve stream information */
	if( avformat_find_stream_info( pFormatCtx,nullptr ) < 0 )
	{
		std::cerr << "Could not find stream information" << std::endl;
		return;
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
		return;
	}

	if( avcodec_parameters_to_context( pCodecContext,pCodecParameters ) < 0 )
	{
		std::cerr << "Failed to allocate memory for AVCodecContext" << std::endl;
		return;
	}
	if( avcodec_open2( pCodecContext,pCodec,nullptr ) < 0 )
	{
		std::cerr << "Failed to Initialize the AVCodecContext to use the given AVCodec" << std::endl;
		return;
	}

	AVPacket* pPacket = av_packet_alloc();
	if( pPacket == nullptr )
	{
		std::cerr << "ERROR : failed to allocate memory for AVPacket" << std::endl;
		return;
	}
	AVFrame* pFrame = av_frame_alloc();
	if( pFrame == nullptr )
	{
		std::cerr << "ERROR : failed to allocate memory for AVFrame" << std::endl;
		return;
	}

	int frameDecode = 0;
	while( av_read_frame( pFormatCtx,pPacket ) >= 0 && frameDecode == 0 )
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
						pFrame->pts //presentation timestamp
					);

					//Fill pixel data buffer
					if( pGraphicPipeline && pGraphicPipeline->GetTexture() )
					{
						const int size = av_image_get_buffer_size( static_cast< AVPixelFormat >( pFrame->format ),pFrame->width,pFrame->height,1 );
						if( size > 0 )
						{
							std::vector<uint8_t> data;
							data.resize( size );
							av_image_copy_to_buffer( data.data(),size, pFrame->data,pFrame->linesize, static_cast< AVPixelFormat >( pFrame->format ),pFrame->width,pFrame->height,1 );
							pGraphicPipeline->InitTexture( pFrame->width, pFrame->height );
							pGraphicPipeline->GetTexture()->FillPixelData( data );
							frameDecode++;
						}
					}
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
