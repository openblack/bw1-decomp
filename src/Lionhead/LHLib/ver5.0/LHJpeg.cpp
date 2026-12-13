#include "LHJpeg.h"

#include <stdlib.h> /* For exit */

LHJpeg::LHJpeg()
{
	CompressInfo.err = jpeg_std_error(&ErrorManager);
	jpeg_create_compress(&CompressInfo);
}

LHJpeg::~LHJpeg() {}

char LHJpeg::SetFilename(char* filename)
{
	if ((OutputFile = fopen(filename, "wb")) == NULL)
	{
#ifdef VERSION_BW1WCI
		return LH_JPEG_ERROR;
#else
		fprintf(stderr, "can't open %s\n", filename);
		exit(1);
#endif
	}
	jpeg_stdio_dest(&CompressInfo, OutputFile);
	return LH_JPEG_OK;
}

char LHJpeg::SetImageHeader(unsigned long width, unsigned long height)
{
	CompressInfo.image_width = width;
	CompressInfo.image_height = height;
	CompressInfo.input_components = LH_JPEG_BYTES_PER_PIXEL;
	CompressInfo.in_color_space = JCS_RGB;
	jpeg_set_defaults(&CompressInfo);
	return LH_JPEG_OK;
}

char LHJpeg::Compress()
{
	JSAMPROW row[1];
	jpeg_start_compress(&CompressInfo, TRUE);
	int rowStride = CompressInfo.image_width * LH_JPEG_BYTES_PER_PIXEL;
	while (CompressInfo.next_scanline < CompressInfo.image_height)
	{
		row[0] = (JSAMPROW)&SourceBuffer[CompressInfo.next_scanline * rowStride];
		jpeg_write_scanlines(&CompressInfo, row, 1);
	}
	jpeg_finish_compress(&CompressInfo);
	jpeg_destroy_compress(&CompressInfo);
	fclose(OutputFile);
	return LH_JPEG_OK;
}

char LHJpeg::SetSourceBuffer(char* buffer)
{
	SourceBuffer = buffer;
	return LH_JPEG_OK;
}
