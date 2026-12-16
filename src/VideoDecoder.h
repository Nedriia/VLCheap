#ifndef VLCHEAP_VIDEODECODER_H
#define VLCHEAP_VIDEODECODER_H

struct IPipeline;
class VideoDecoder
{
	public:
		VideoDecoder() = default;
		void DecodeFrames( IPipeline* pGraphicPipeline, const char* sFileName = nullptr );
};


#endif //VLCHEAP_VIDEODECODER_H
