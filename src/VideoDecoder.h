#ifndef VLCHEAP_VIDEODECODER_H
#define VLCHEAP_VIDEODECODER_H

class VideoDecoder
{
	public:
		VideoDecoder() = default;
		void DecodeFrames( const char* sFileName = nullptr );
};


#endif //VLCHEAP_VIDEODECODER_H
