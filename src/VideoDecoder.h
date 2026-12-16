#ifndef VLCHEAP_VIDEODECODER_H
#define VLCHEAP_VIDEODECODER_H

struct ITexture;
class VideoDecoder
{
	public:
		VideoDecoder() = default;
		void DecodeFrames( const ITexture* pTexture, const char* sFileName = nullptr );
};


#endif //VLCHEAP_VIDEODECODER_H
