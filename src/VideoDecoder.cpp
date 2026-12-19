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

#include <chrono>

std::chrono::steady_clock::time_point start;
std::chrono::steady_clock::time_point startTimer;
std::chrono::steady_clock::time_point EndTimer;

VideoDecoder::VideoDecoder() :
	m_pFormatContext( nullptr ),
	m_pCodec( nullptr ),
	m_pCodecParameters( nullptr ),
	m_iIndexStream( -1 ),
	m_pPacket( nullptr ),
	m_pFrame( nullptr ),
	m_pCodecContext( nullptr ),
	m_pFrameDecoder( nullptr )
{
	m_pFrameDecoder = new FrameDecoder;
}

VideoDecoder::~VideoDecoder()
{
	avformat_close_input( &m_pFormatContext );
	av_packet_free( &m_pPacket );
	av_frame_free( &m_pFrame );
	avcodec_free_context( &m_pCodecContext );

	delete m_pFrameDecoder;
}

bool VideoDecoder::CheckFile( const char* sFileName )
{
	if( sFileName == nullptr )
		return false;

	m_pFormatContext = avformat_alloc_context();
	if( !m_pFormatContext )
	{
		std::cerr << "ERROR : could not allocate memory for format context" << std::endl;
		return false;
	}

	/* open input file, and allocate format context */
	if( avformat_open_input( &m_pFormatContext,sFileName,nullptr,nullptr ) != 0 )
	{
		std::cerr << "Could not open source file %s" << sFileName << std::endl;
		return false;
	}
	else
	{
		printf( "Format %s, duration %lld us \n",m_pFormatContext->iformat->long_name,m_pFormatContext->duration );
	}
	return true;
}

void VideoDecoder::InitDecoder()
{
	if( !RetrieveStreamInformations() ) return;
	if( !PrepareDecodeContext() ) return;
}

bool VideoDecoder::RetrieveStreamInformations()
{
	if( avformat_find_stream_info( m_pFormatContext,nullptr ) < 0 )
	{
		std::cerr << "Could not find stream information" << std::endl;
		return false;
	}

	for( int i = 0; i < m_pFormatContext->nb_streams; ++i )
	{
		AVCodecParameters* pLocalCodecParameters = m_pFormatContext->streams[ i ]->codecpar;
		printf( "AVStream->time_base before open coded %d/%d \n",m_pFormatContext->streams[ i ]->time_base.num,m_pFormatContext->streams[ i ]->time_base.den );
		printf( "AVStream->r_frame_rate before open coded %d/%d \n",m_pFormatContext->streams[ i ]->r_frame_rate.num,m_pFormatContext->streams[ i ]->r_frame_rate.den );
		printf( "AVStream->start_time %" PRId64"\n",m_pFormatContext->streams[ i ]->start_time );
		printf( "AVStream->duration %" PRId64" : %.3f sec \n",m_pFormatContext->streams[ i ]->duration,( m_pFormatContext->streams[ i ]->duration * av_q2d( m_pFormatContext->streams[ i ]->time_base ) ) );
		printf( "AVStream->avg_fps %d/%d \n",m_pFormatContext->streams[ i ]->avg_frame_rate.num,m_pFormatContext->streams[ i ]->avg_frame_rate.den );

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
				if( m_iIndexStream == -1 )
				{
					m_pCodec = pLocalCodec;
					m_pCodecParameters = pLocalCodecParameters;
					m_iIndexStream = i;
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

	return true;
}

bool VideoDecoder::PrepareDecodeContext()
{
	m_pCodecContext = avcodec_alloc_context3( m_pCodec );
	if( m_pCodecContext == nullptr )
	{
		std::cerr << "ERROR : could not allocate memory for codec context" << std::endl;
		return false;
	}

	if( avcodec_parameters_to_context( m_pCodecContext,m_pCodecParameters ) < 0 )
	{
		std::cerr << "Failed to allocate memory for AVCodecContext" << std::endl;
		return false;
	}
	if( avcodec_open2( m_pCodecContext,m_pCodec,nullptr ) < 0 )
	{
		std::cerr << "Failed to Initialize the AVCodecContext to use the given AVCodec" << std::endl;
		return false;
	}

	m_pPacket = av_packet_alloc();
	if( m_pPacket == nullptr )
	{
		std::cerr << "ERROR : failed to allocate memory for AVPacket" << std::endl;
		return false;
	}
	m_pFrame = av_frame_alloc();
	if( m_pFrame == nullptr )
	{
		std::cerr << "ERROR : failed to allocate memory for AVFrame" << std::endl;
		return false;
	}

	return true;
}

bool VideoDecoder::DecodeFrames( IPipeline* pGraphicPipeline )
{
	if( m_pFrameDecoder == nullptr )
		return false;

	if( m_pFrameDecoder->m_pCurrentFrame && m_pFrameDecoder->m_pNextFrame )
	{
		if( std::chrono::duration<double,std::milli>( std::chrono::high_resolution_clock::now() - start ).count() >= m_pFrameDecoder->m_dDelay )
		{
			std::swap( m_pFrameDecoder->m_pCurrentFrame,m_pFrameDecoder->m_pNextFrame );
			av_frame_free( &m_pFrameDecoder->m_pNextFrame );
			m_pFrameDecoder->m_pNextFrame = nullptr;

			printf( "Frame %" PRId64"( type = %c,size = %" PRId64" bytes,format = %d ) pts %" PRId64", pts/sec %f \n",
				m_pCodecContext->frame_num,
				av_get_picture_type_char( m_pFrameDecoder->m_pCurrentFrame->pict_type ),
				m_pFrameDecoder->m_pCurrentFrame->pkt_dts,
				m_pFrameDecoder->m_pCurrentFrame->format,
				m_pFrameDecoder->m_pCurrentFrame->pts, //presentation timestamp
				m_pFrameDecoder->m_pCurrentFrame->pts * av_q2d( m_pFormatContext->streams[ m_iIndexStream ]->time_base )
			);

			const int iSize = av_image_get_buffer_size( static_cast< AVPixelFormat >( m_pFrameDecoder->m_pCurrentFrame->format ),m_pFrameDecoder->m_pCurrentFrame->width,m_pFrame->height,1 );
			std::vector<uint8_t> data;
			data.resize( iSize );
			av_image_copy_to_buffer( data.data(),iSize,m_pFrameDecoder->m_pCurrentFrame->data,m_pFrameDecoder->m_pCurrentFrame->linesize,static_cast< AVPixelFormat >( m_pFrameDecoder->m_pCurrentFrame->format ),m_pFrameDecoder->m_pCurrentFrame->width,m_pFrameDecoder->m_pCurrentFrame->height,1 );
			pGraphicPipeline->GetTexture()->FillPixelData( data );

			start = std::chrono::high_resolution_clock::now();
			if( startTimer == std::chrono::steady_clock::time_point{} )
				startTimer = std::chrono::high_resolution_clock::now();

			return true;
		}
		else
			return false;
	}

	while( av_read_frame( m_pFormatContext,m_pPacket ) >= 0 )
	{
		if( m_pPacket->stream_index != m_iIndexStream )
		{
			av_packet_unref( m_pPacket );
			continue;
		}

		int iAns = avcodec_send_packet( m_pCodecContext,m_pPacket );//send the raw data packet (compressed frame) to the decoder, through the codec context
		if( iAns >= 0 )
		{
			iAns = avcodec_receive_frame( m_pCodecContext,m_pFrame ); //receive the raw data frame (uncompressed frame) from the decoder, through the same codec context
			switch( iAns )
			{
				case 0:
				{
					//Fill pixel data buffer
					if( pGraphicPipeline && pGraphicPipeline->GetTexture() )
					{
						const int iSize = av_image_get_buffer_size( static_cast< AVPixelFormat >( m_pFrame->format ),m_pFrame->width,m_pFrame->height,1 );
						if( iSize > 0 )
						{
							if( !m_pFrameDecoder->m_pCurrentFrame )
							{
								printf( "Frame %" PRId64"( type = %c,size = %" PRId64" bytes,format = %d ) pts %" PRId64", pts/sec %f \n",
									m_pCodecContext->frame_num,
									av_get_picture_type_char( m_pFrame->pict_type ),
									m_pFrame->pkt_dts,
									m_pFrame->format,
									m_pFrame->pts, //presentation timestamp
									m_pFrame->pts * av_q2d( m_pFormatContext->streams[ m_iIndexStream ]->time_base )
								);

								m_pFrameDecoder->m_pCurrentFrame = av_frame_clone( m_pFrame );

								std::vector<uint8_t> data;
								data.resize( iSize );
								av_image_copy_to_buffer( data.data(),iSize,m_pFrame->data,m_pFrame->linesize,static_cast< AVPixelFormat >( m_pFrame->format ),m_pFrame->width,m_pFrame->height,1 );
								pGraphicPipeline->InitTexture( m_pFrame->width,m_pFrame->height );
								pGraphicPipeline->GetTexture()->FillPixelData( data );
								break;
							}
							else
							{
								m_pFrameDecoder->m_pNextFrame = av_frame_clone( m_pFrame );

								m_pFrameDecoder->m_dDelay = ( ( m_pFrameDecoder->m_pNextFrame->pts - m_pFrameDecoder->m_pCurrentFrame->pts ) * av_q2d( m_pFormatContext->streams[ m_iIndexStream ]->time_base ) ) * 1000;
								av_packet_unref( m_pPacket );
								return false;
							}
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
		av_packet_unref( m_pPacket );
	}

	if( EndTimer == std::chrono::steady_clock::time_point{} )
	{
		EndTimer = std::chrono::high_resolution_clock::now();
		printf( "Total time : %f \n",std::chrono::duration<double>( EndTimer - startTimer ).count() );
	}
	return false;
}
