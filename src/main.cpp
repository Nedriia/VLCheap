#include <iostream>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
}

int main( int argc, char* argv[] )
{
	if( argc >= 2 )
	{
		AVFormatContext* pFormatCtx = nullptr;
		if( avformat_open_input( &pFormatCtx, argv[1], nullptr, nullptr ) != 0 )
		{
			std::cout << "Couldn't read input file" << std::endl;
			return -1;
		}
	}
	return 0;
}
