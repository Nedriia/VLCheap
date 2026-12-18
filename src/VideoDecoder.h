#ifndef VLCHEAP_VIDEODECODER_H
#define VLCHEAP_VIDEODECODER_H

struct IPipeline;
struct AVFormatContext;
struct AVCodec;
struct AVCodecParameters;
struct AVPacket;
struct AVFrame;
struct AVCodecContext;

class VideoDecoder
{
	public:
		VideoDecoder();
		~VideoDecoder();
		bool CheckFile( const char* sFileName );
		void InitDecoder();
		bool DecodeFrames( IPipeline* pGraphicPipeline );

	private:
		bool RetrieveStreamInformations();
		bool PrepareDecodeContext();

		AVFormatContext*	m_pFormatContext;

		const AVCodec*		m_pCodec;
		AVCodecParameters*	m_pCodecParameters;
		int					m_iIndexStream;
		AVPacket*			m_pPacket;
		AVFrame*			m_pFrame;
		AVCodecContext*		m_pCodecContext;
};


#endif //VLCHEAP_VIDEODECODER_H
