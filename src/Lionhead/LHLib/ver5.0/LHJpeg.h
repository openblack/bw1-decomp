#ifndef BW1_DECOMP_LH_JPEG_INCLUDED_H
#define BW1_DECOMP_LH_JPEG_INCLUDED_H

#include <stdio.h> /* For FILE */

#ifdef _BASETSD_H_
#define XMD_H
#endif

extern "C"
{
#include <jpeg/jpeglib.h>
}

#define LH_JPEG_OK    0
#define LH_JPEG_ERROR (-1)

#define LH_JPEG_BYTES_PER_PIXEL 3

class LHJpeg
{
public:
	// BW1W120 00898450 BW1M119 011724e0 (LHCombined Release)
	LHJpeg();
	// BW1W120 008984a0 BW1M119 01172450 (LHCombined Release)
	virtual ~LHJpeg();

	// BW1W120 008984b0 BW1M119 01172390 (LHCombined Release)
	char SetFilename(char* filename);
	// BW1W120 00898500 BW1M119 01172350 (LHCombined Release)
	char SetImageHeader(unsigned long width, unsigned long height);
	// BW1W120 00898530 BW1M119 01172190 (LHCombined Release)
	char Compress();
	// BW1W120 008985b0 BW1M119 01172150 (LHCombined Release)
	char SetSourceBuffer(char* buffer);

	jpeg_compress_struct CompressInfo;
	jpeg_error_mgr       ErrorManager;
	char*                SourceBuffer;
	FILE*                OutputFile;
};

#endif /* BW1_DECOMP_LH_JPEG_INCLUDED_H */
