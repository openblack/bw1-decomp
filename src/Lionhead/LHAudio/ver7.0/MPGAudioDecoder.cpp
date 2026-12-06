#include <math.h> /* For cos, pow, sin, sqrt, tan */

#include "MPGAudioDecoder.h"

#include <mpg123/tables.h>
#include <mpg123/huffman.h>

// BW1W120 1000ca50 BW1M119 011203b0 (LHCombined Release)
static void dct36(real* in, real* o1, real* o2, real* wintab, real* tsbuf);
// BW1W120 1000d020 BW1M119 0111ff60 (LHCombined Release)
static void dct12(real* in, real* rawout1, real* rawout2, register real* wi, register real* ts);

int tabsel_123[2][3][16] = {{{0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448},
                             {0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384},
                             {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320}},
                            {{0, 32, 48, 56, 64, 80, 96, 112, 128, 144, 160, 176, 192, 224, 256},
                             {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160},
                             {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160}}};

long freqs[MPG_SAMPLE_RATE_COUNT] = {44100, 48000, 32000, 22050, 24000, 16000, 11025};

void MPGAudioDecoder::get_II_stuff(frame* frameInfo)
{
	static int translate[3][2][16] = {
		{{0, 2, 2, 2, 2, 2, 2, 0, 0, 0, 1, 1, 1, 1, 1, 0}, {0, 2, 2, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0}},
		{{0, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
		{{0, 3, 3, 3, 3, 3, 3, 0, 0, 0, 1, 1, 1, 1, 1, 0}, {0, 3, 3, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0}}};

	int                     allocationTableIndex, subbandLimit;
	static struct al_table* tables[5] = {alloc_0, alloc_1, alloc_2, alloc_3, alloc_4};
	static int              sblims[5] = {27, 30, 8, 12, 30};

	if (frameInfo->lsf)
	{
		allocationTableIndex = 4;
	}
	else
	{
		allocationTableIndex =
			translate[frameInfo->sampling_frequency][2 - frameInfo->stereo][frameInfo->bitrate_index];
	}
	subbandLimit = sblims[allocationTableIndex];

	frameInfo->alloc = tables[allocationTableIndex];
	frameInfo->II_sblimit = subbandLimit;
}

void MPGAudioDecoder::read_frame_init()
{
	oldhead = 0;
	firsthead = 0;
}

bool32_t MPGAudioDecoder::read_frame(frame* frameInfo)
{
	unsigned long header;
	unsigned char headerBytes[4];
	int           frameSize = framesize;

	memcpy(headerBytes, inputpointer, sizeof(headerBytes));
	inputpointer += sizeof(headerBytes);
	header = headerBytes[0];
	header <<= 8;
	header |= headerBytes[1];
	header <<= 8;
	header |= headerBytes[2];
	header <<= 8;
	header |= headerBytes[3];

	if (oldhead != header || !oldhead)
	{
		frameInfo->header_change = true;

		if ((header & MPG_HEADER_SYNC_MASK) != MPG_HEADER_SYNC_MASK)
		{
			return false;
		}

		if (!firsthead)
		{
			firsthead = header;
		}

		if (header & MPG_HEADER_MPEG1)
		{
			frameInfo->lsf = (header & MPG_HEADER_LSF) ? 0 : 1;
			frameInfo->mpeg25 = false;
		}
		else
		{
			frameInfo->lsf = 1;
			frameInfo->mpeg25 = true;
		}

		if (!oldhead)
		{
			frameInfo->lay = MPG_LAYER_COUNT - MPG_HEADER_LAYER(header);
			frameInfo->bitrate_index = MPG_HEADER_BITRATE_INDEX(header);
			if (MPG_HEADER_SAMPLING(header) == MPG_SAMPLING_RESERVED)
			{
				return false;
			}
			if (frameInfo->mpeg25)
			{
				frameInfo->sampling_frequency = MPG_SAMPLE_RATE_MPEG25;
			}
			else
			{
				frameInfo->sampling_frequency =
					MPG_HEADER_SAMPLING(header) + (frameInfo->lsf * MPG_SAMPLE_RATES_PER_LSF);
			}
			frameInfo->error_protection = MPG_HEADER_NO_PROTECTION(header) ^ true;
		}

		frameInfo->padding = MPG_HEADER_PADDING(header);
		frameInfo->extension = MPG_HEADER_EXTENSION(header);
		frameInfo->mode = (MPG_MODE)MPG_HEADER_MODE(header);
		frameInfo->mode_ext = MPG_HEADER_MODE_EXT(header);
		frameInfo->copyright = MPG_HEADER_COPYRIGHT(header);
		frameInfo->original = MPG_HEADER_ORIGINAL(header);
		frameInfo->emphasis = MPG_HEADER_EMPHASIS(header);

		frameInfo->stereo = (frameInfo->mode == MPG_MODE_MONO) ? 1 : 2;

		oldhead = header;

		if (!frameInfo->bitrate_index)
		{
			return false;
		}

		switch (frameInfo->lay)
		{
		case 1:
			frameInfo->jsbound = (frameInfo->mode == MPG_MODE_JOINT_STEREO) ? (frameInfo->mode_ext << 2) + 4 : 32;
			frameSize = (long)tabsel_123[frameInfo->lsf][0][frameInfo->bitrate_index] * MPG_LAYER_I_FRAME_FACTOR;
			frameSize /= freqs[frameInfo->sampling_frequency];
			frameSize = ((frameSize + frameInfo->padding) << 2) - 4;
			break;
		case 2:
			get_II_stuff(frameInfo);
			frameInfo->jsbound =
				(frameInfo->mode == MPG_MODE_JOINT_STEREO) ? (frameInfo->mode_ext << 2) + 4 : frameInfo->II_sblimit;
			frameSize = (long)tabsel_123[frameInfo->lsf][1][frameInfo->bitrate_index] * MPG_LAYER_II_FRAME_FACTOR;
			frameSize /= freqs[frameInfo->sampling_frequency];
			frameSize += frameInfo->padding - 4;
			break;
		case 3:
			if (frameInfo->lsf)
			{
				ssize = (frameInfo->stereo == 1) ? 9 : 17;
			}
			else
			{
				ssize = (frameInfo->stereo == 1) ? 17 : 32;
			}
			if (frameInfo->error_protection)
			{
				ssize += 2;
			}
			frameSize = (long)tabsel_123[frameInfo->lsf][2][frameInfo->bitrate_index] * MPG_LAYER_II_FRAME_FACTOR;
			frameSize /= freqs[frameInfo->sampling_frequency] << (frameInfo->lsf);
			frameSize = frameSize + frameInfo->padding - 4;
			break;
		default:
			return false;
		}
	}
	else
	{
		frameInfo->header_change = false;
	}

	fsizeold = framesize;
	bsbufold = bsbuf;
	bsbuf = bsspace[bsnum] + MPG_BUFFER_BACKSTEP;
	bsnum = (bsnum + 1) & 1;
	framesize = frameSize;

	memcpy(bsbuf, inputpointer, framesize);
	inputpointer += framesize;

	bitindex = 0;
	wordpointer = bsbuf;

	if (frameInfo->error_protection)
	{
		getbits(MPG_CRC_BITS);
	}

	return true;
}

real        decwin[MPG_DECWIN_SIZE];
static real cos64[16], cos32[8], cos16[4], cos8[2], cos4[1];
real*       pnts[] = {cos64, cos32, cos16, cos8, cos4};

static unsigned char conv16to8_buf[MPG_CONV16TO8_SIZE];
unsigned char*       conv16to8 = conv16to8_buf + MPG_CONV16TO8_SIZE / 2;

static long intwinbase[] = {
	0,     -1,    -1,    -1,    -1,    -1,    -1,    -2,    -2,    -2,    -2,    -3,    -3,    -4,    -4,    -5,
	-5,    -6,    -7,    -7,    -8,    -9,    -10,   -11,   -13,   -14,   -16,   -17,   -19,   -21,   -24,   -26,
	-29,   -31,   -35,   -38,   -41,   -45,   -49,   -53,   -58,   -63,   -68,   -73,   -79,   -85,   -91,   -97,
	-104,  -111,  -117,  -125,  -132,  -139,  -147,  -154,  -161,  -169,  -176,  -183,  -190,  -196,  -202,  -208,
	-213,  -218,  -222,  -225,  -227,  -228,  -228,  -227,  -224,  -221,  -215,  -208,  -200,  -189,  -177,  -163,
	-146,  -127,  -106,  -83,   -57,   -29,   2,     36,    72,    111,   153,   197,   244,   294,   347,   401,
	459,   519,   581,   645,   711,   779,   848,   919,   991,   1064,  1137,  1210,  1283,  1356,  1428,  1498,
	1567,  1634,  1698,  1759,  1817,  1870,  1919,  1962,  2001,  2032,  2057,  2075,  2085,  2087,  2080,  2063,
	2037,  2000,  1952,  1893,  1822,  1739,  1644,  1535,  1414,  1280,  1131,  970,   794,   605,   402,   185,
	-45,   -288,  -545,  -814,  -1095, -1388, -1692, -2006, -2330, -2663, -3004, -3351, -3705, -4063, -4425, -4788,
	-5153, -5517, -5879, -6237, -6589, -6935, -7271, -7597, -7910, -8209, -8491, -8755, -8998, -9219, -9416, -9585,
	-9727, -9838, -9916, -9959, -9966, -9935, -9863, -9750, -9592, -9389, -9139, -8840, -8492, -8092, -7640, -7134,
	-6574, -5959, -5288, -4561, -3776, -2935, -2037, -1082, -70,   998,   2122,  3300,  4533,  5818,  7154,  8540,
	9975,  11455, 12980, 14548, 16155, 17799, 19478, 21189, 22929, 24694, 26482, 28289, 30112, 31947, 33791, 35640,
	37489, 39336, 41176, 43006, 44821, 46617, 48390, 50137, 51853, 53534, 55178, 56778, 58333, 59838, 61289, 62684,
	64019, 65290, 66494, 67629, 68692, 69679, 70590, 71420, 72169, 72835, 73415, 73908, 74313, 74630, 74856, 74992,
	75038,
};

void make_decode_tables(long scaleval)
{
	int   i, j, k, kr, divv;
	real *table, *costab;

	for (i = 0; i < 5; i++)
	{
		kr = 0x10 >> i;
		divv = 0x40 >> i;
		costab = pnts[i];
		for (k = 0; k < kr; k++)
		{
			costab[k] = 1.0 / (2.0 * cos(MPG_PI * ((double)k * 2.0 + 1.0) / (double)divv));
		}
	}

	table = decwin;
	scaleval = -scaleval;
	for (i = 0, j = 0; i < 256; i++, j++, table += 32)
	{
		if (table < decwin + 512 + 16)
		{
			table[16] = table[0] = intwinbase[j] / MPG_DECWIN_SCALE * scaleval;
		}
		if (i % 32 == 31)
		{
			table -= 1023;
		}
		if (i % 64 == 63)
		{
			scaleval = -scaleval;
		}
	}

	for (int coefficientIndex = j; i < 512; i++, coefficientIndex--, table += 32)
	{
		if (table < decwin + 512 + 16)
		{
			table[16] = table[0] = intwinbase[coefficientIndex] / MPG_DECWIN_SCALE * scaleval;
		}
		if (i % 32 == 31)
		{
			table -= 1023;
		}
		if (i % 64 == 63)
		{
			scaleval = -scaleval;
		}
	}
}

static union {
	float f;
	long  i;
} sample_conv;

#define WRITE_CLIPPED_PCM_SAMPLE(samples, sum)                                                                         \
	sample_conv.f = (sum) + MPG_SAMPLE_MAGIC;                                                                          \
	sample_conv.i = (sample_conv.i & MPG_SAMPLE_MASK) - MPG_SAMPLE_OFFSET;                                             \
	*(samples) = (sample_conv.i < MPG_SAMPLE_MIN)   ? MPG_SAMPLE_MIN                                                   \
	             : (sample_conv.i > MPG_SAMPLE_MAX) ? MPG_SAMPLE_MAX                                                   \
	                                                : sample_conv.i

int MPGAudioDecoder::synth_1to1_mono(real* subbandSamples, unsigned char* outputSamples)
{
	return synth_1to1(subbandSamples, 0, outputSamples, 1);
}

#define ACCUMULATE_FORWARD_SYNTHESIS(filteredSample, window, filterHistory)                                            \
	{                                                                                                                  \
		(filteredSample) = (window)[0x0] * (filterHistory)[0x0];                                                       \
		(filteredSample) -= (window)[0x1] * (filterHistory)[0x1];                                                      \
		(filteredSample) += (window)[0x2] * (filterHistory)[0x2];                                                      \
		(filteredSample) -= (window)[0x3] * (filterHistory)[0x3];                                                      \
		(filteredSample) += (window)[0x4] * (filterHistory)[0x4];                                                      \
		(filteredSample) -= (window)[0x5] * (filterHistory)[0x5];                                                      \
		(filteredSample) += (window)[0x6] * (filterHistory)[0x6];                                                      \
		(filteredSample) -= (window)[0x7] * (filterHistory)[0x7];                                                      \
		(filteredSample) += (window)[0x8] * (filterHistory)[0x8];                                                      \
		(filteredSample) -= (window)[0x9] * (filterHistory)[0x9];                                                      \
		(filteredSample) += (window)[0xA] * (filterHistory)[0xA];                                                      \
		(filteredSample) -= (window)[0xB] * (filterHistory)[0xB];                                                      \
		(filteredSample) += (window)[0xC] * (filterHistory)[0xC];                                                      \
		(filteredSample) -= (window)[0xD] * (filterHistory)[0xD];                                                      \
		(filteredSample) += (window)[0xE] * (filterHistory)[0xE];                                                      \
		(filteredSample) -= (window)[0xF] * (filterHistory)[0xF];                                                      \
	}

#define ACCUMULATE_REVERSE_SYNTHESIS(filteredSample, window, filterHistory)                                            \
	{                                                                                                                  \
		(filteredSample) = -(window)[0xF] * (filterHistory)[0x0];                                                      \
		(filteredSample) -= (window)[0xE] * (filterHistory)[0x1];                                                      \
		(filteredSample) -= (window)[0xD] * (filterHistory)[0x2];                                                      \
		(filteredSample) -= (window)[0xC] * (filterHistory)[0x3];                                                      \
		(filteredSample) -= (window)[0xB] * (filterHistory)[0x4];                                                      \
		(filteredSample) -= (window)[0xA] * (filterHistory)[0x5];                                                      \
		(filteredSample) -= (window)[0x9] * (filterHistory)[0x6];                                                      \
		(filteredSample) -= (window)[0x8] * (filterHistory)[0x7];                                                      \
		(filteredSample) -= (window)[0x7] * (filterHistory)[0x8];                                                      \
		(filteredSample) -= (window)[0x6] * (filterHistory)[0x9];                                                      \
		(filteredSample) -= (window)[0x5] * (filterHistory)[0xA];                                                      \
		(filteredSample) -= (window)[0x4] * (filterHistory)[0xB];                                                      \
		(filteredSample) -= (window)[0x3] * (filterHistory)[0xC];                                                      \
		(filteredSample) -= (window)[0x2] * (filterHistory)[0xD];                                                      \
		(filteredSample) -= (window)[0x1] * (filterHistory)[0xE];                                                      \
		(filteredSample) -= (window)[0x0] * (filterHistory)[0xF];                                                      \
	}

int MPGAudioDecoder::synth_1to1(real* subbandSamples, int channel, unsigned char* pcmOutput, int outputStride)
{
	short* outputSamples = reinterpret_cast<short*>(pcmOutput);

	real* filterHistory;
	real(*channelBuffers)[MPG_SYNTH_BUFFER_SIZE];
	int windowPhase;

	if (!channel)
	{
		bo--;
		bo &= 0xf;
		channelBuffers = buffs[0];
	}
	else
	{
		outputSamples++;
		channelBuffers = buffs[1];
	}

	if (bo & 0x1)
	{
		filterHistory = channelBuffers[0];
		windowPhase = bo;
		dct64(channelBuffers[1] + ((bo + 1) & 0xf), channelBuffers[0] + bo, subbandSamples);
	}
	else
	{
		filterHistory = channelBuffers[1];
		windowPhase = bo + 1;
		dct64(channelBuffers[0] + bo, channelBuffers[1] + bo + 1, subbandSamples);
	}

	{
		register int samplePairsRemaining;
		real*        window = decwin + 16 - windowPhase;
		real         filteredSample;

		for (samplePairsRemaining = 8; samplePairsRemaining; samplePairsRemaining--)
		{
			ACCUMULATE_FORWARD_SYNTHESIS(filteredSample, window, filterHistory);
			WRITE_CLIPPED_PCM_SAMPLE(outputSamples, filteredSample);
			window += 0x20;
			filterHistory += 0x10;
			outputSamples += outputStride;
			ACCUMULATE_FORWARD_SYNTHESIS(filteredSample, window, filterHistory);
			WRITE_CLIPPED_PCM_SAMPLE(outputSamples, filteredSample);
			window += 0x20;
			filterHistory += 0x10;
			outputSamples += outputStride;
		}

		filteredSample = window[0x0] * filterHistory[0x0];
		filteredSample += window[0x2] * filterHistory[0x2];
		filteredSample += window[0x4] * filterHistory[0x4];
		filteredSample += window[0x6] * filterHistory[0x6];
		filteredSample += window[0x8] * filterHistory[0x8];
		filteredSample += window[0xA] * filterHistory[0xA];
		filteredSample += window[0xC] * filterHistory[0xC];
		filteredSample += window[0xE] * filterHistory[0xE];
		WRITE_CLIPPED_PCM_SAMPLE(outputSamples, filteredSample);
		filterHistory -= 0x10;
		window -= 0x20;
		outputSamples += outputStride;
		window += (windowPhase << 1) - 0x10;

		for (samplePairsRemaining = 7; samplePairsRemaining; samplePairsRemaining--)
		{
			ACCUMULATE_REVERSE_SYNTHESIS(filteredSample, window, filterHistory);
			WRITE_CLIPPED_PCM_SAMPLE(outputSamples, filteredSample);
			filterHistory -= 0x10;
			window -= 0x20;
			outputSamples += outputStride;
			ACCUMULATE_REVERSE_SYNTHESIS(filteredSample, window, filterHistory);
			WRITE_CLIPPED_PCM_SAMPLE(outputSamples, filteredSample);
			filterHistory -= 0x10;
			window -= 0x20;
			outputSamples += outputStride;
		}
		filteredSample =
			-window[0xF] * filterHistory[0x0] - window[0xE] * filterHistory[0x1] - window[0xD] * filterHistory[0x2] -
			window[0xC] * filterHistory[0x3] - window[0xB] * filterHistory[0x4] - window[0xA] * filterHistory[0x5] -
			window[0x9] * filterHistory[0x6] - window[0x8] * filterHistory[0x7] - window[0x7] * filterHistory[0x8] -
			window[0x6] * filterHistory[0x9] - window[0x5] * filterHistory[0xA] - window[0x4] * filterHistory[0xB] -
			window[0x3] * filterHistory[0xC] - window[0x2] * filterHistory[0xD] - window[0x1] * filterHistory[0xE] -
			window[0x0] * filterHistory[0xF];
		WRITE_CLIPPED_PCM_SAMPLE(outputSamples, filteredSample);
	}

	return 0;
}

#undef ACCUMULATE_FORWARD_SYNTHESIS
#undef ACCUMULATE_REVERSE_SYNTHESIS

void dct64_1(real* out0, real* out1, real* b1, real* b2, real* samples)
{
	{
		register real* costab = pnts[0];

		b1[0x00] = samples[0x00] + samples[0x1F];
		b1[0x1F] = (samples[0x00] - samples[0x1F]) * costab[0x0];

		b1[0x01] = samples[0x01] + samples[0x1E];
		b1[0x1E] = (samples[0x01] - samples[0x1E]) * costab[0x1];

		b1[0x02] = samples[0x02] + samples[0x1D];
		b1[0x1D] = (samples[0x02] - samples[0x1D]) * costab[0x2];

		b1[0x03] = samples[0x03] + samples[0x1C];
		b1[0x1C] = (samples[0x03] - samples[0x1C]) * costab[0x3];

		b1[0x04] = samples[0x04] + samples[0x1B];
		b1[0x1B] = (samples[0x04] - samples[0x1B]) * costab[0x4];

		b1[0x05] = samples[0x05] + samples[0x1A];
		b1[0x1A] = (samples[0x05] - samples[0x1A]) * costab[0x5];

		b1[0x06] = samples[0x06] + samples[0x19];
		b1[0x19] = (samples[0x06] - samples[0x19]) * costab[0x6];

		b1[0x07] = samples[0x07] + samples[0x18];
		b1[0x18] = (samples[0x07] - samples[0x18]) * costab[0x7];

		b1[0x08] = samples[0x08] + samples[0x17];
		b1[0x17] = (samples[0x08] - samples[0x17]) * costab[0x8];

		b1[0x09] = samples[0x09] + samples[0x16];
		b1[0x16] = (samples[0x09] - samples[0x16]) * costab[0x9];

		b1[0x0A] = samples[0x0A] + samples[0x15];
		b1[0x15] = (samples[0x0A] - samples[0x15]) * costab[0xA];

		b1[0x0B] = samples[0x0B] + samples[0x14];
		b1[0x14] = (samples[0x0B] - samples[0x14]) * costab[0xB];

		b1[0x0C] = samples[0x0C] + samples[0x13];
		b1[0x13] = (samples[0x0C] - samples[0x13]) * costab[0xC];

		b1[0x0D] = samples[0x0D] + samples[0x12];
		b1[0x12] = (samples[0x0D] - samples[0x12]) * costab[0xD];

		b1[0x0E] = samples[0x0E] + samples[0x11];
		b1[0x11] = (samples[0x0E] - samples[0x11]) * costab[0xE];

		b1[0x0F] = samples[0x0F] + samples[0x10];
		b1[0x10] = (samples[0x0F] - samples[0x10]) * costab[0xF];
	}

	{
		register real* costab = pnts[1];

		b2[0x00] = b1[0x00] + b1[0x0F];
		b2[0x0F] = (b1[0x00] - b1[0x0F]) * costab[0];
		b2[0x01] = b1[0x01] + b1[0x0E];
		b2[0x0E] = (b1[0x01] - b1[0x0E]) * costab[1];
		b2[0x02] = b1[0x02] + b1[0x0D];
		b2[0x0D] = (b1[0x02] - b1[0x0D]) * costab[2];
		b2[0x03] = b1[0x03] + b1[0x0C];
		b2[0x0C] = (b1[0x03] - b1[0x0C]) * costab[3];
		b2[0x04] = b1[0x04] + b1[0x0B];
		b2[0x0B] = (b1[0x04] - b1[0x0B]) * costab[4];
		b2[0x05] = b1[0x05] + b1[0x0A];
		b2[0x0A] = (b1[0x05] - b1[0x0A]) * costab[5];
		b2[0x06] = b1[0x06] + b1[0x09];
		b2[0x09] = (b1[0x06] - b1[0x09]) * costab[6];
		b2[0x07] = b1[0x07] + b1[0x08];
		b2[0x08] = (b1[0x07] - b1[0x08]) * costab[7];

		b2[0x10] = b1[0x10] + b1[0x1F];
		b2[0x1F] = (b1[0x1F] - b1[0x10]) * costab[0];
		b2[0x11] = b1[0x11] + b1[0x1E];
		b2[0x1E] = (b1[0x1E] - b1[0x11]) * costab[1];
		b2[0x12] = b1[0x12] + b1[0x1D];
		b2[0x1D] = (b1[0x1D] - b1[0x12]) * costab[2];
		b2[0x13] = b1[0x13] + b1[0x1C];
		b2[0x1C] = (b1[0x1C] - b1[0x13]) * costab[3];
		b2[0x14] = b1[0x14] + b1[0x1B];
		b2[0x1B] = (b1[0x1B] - b1[0x14]) * costab[4];
		b2[0x15] = b1[0x15] + b1[0x1A];
		b2[0x1A] = (b1[0x1A] - b1[0x15]) * costab[5];
		b2[0x16] = b1[0x16] + b1[0x19];
		b2[0x19] = (b1[0x19] - b1[0x16]) * costab[6];
		b2[0x17] = b1[0x17] + b1[0x18];
		b2[0x18] = (b1[0x18] - b1[0x17]) * costab[7];
	}

	{
		register real* costab = pnts[2];

		b1[0x00] = b2[0x00] + b2[0x07];
		b1[0x07] = (b2[0x00] - b2[0x07]) * costab[0];
		b1[0x01] = b2[0x01] + b2[0x06];
		b1[0x06] = (b2[0x01] - b2[0x06]) * costab[1];
		b1[0x02] = b2[0x02] + b2[0x05];
		b1[0x05] = (b2[0x02] - b2[0x05]) * costab[2];
		b1[0x03] = b2[0x03] + b2[0x04];
		b1[0x04] = (b2[0x03] - b2[0x04]) * costab[3];

		b1[0x08] = b2[0x08] + b2[0x0F];
		b1[0x0F] = (b2[0x0F] - b2[0x08]) * costab[0];
		b1[0x09] = b2[0x09] + b2[0x0E];
		b1[0x0E] = (b2[0x0E] - b2[0x09]) * costab[1];
		b1[0x0A] = b2[0x0A] + b2[0x0D];
		b1[0x0D] = (b2[0x0D] - b2[0x0A]) * costab[2];
		b1[0x0B] = b2[0x0B] + b2[0x0C];
		b1[0x0C] = (b2[0x0C] - b2[0x0B]) * costab[3];

		b1[0x10] = b2[0x10] + b2[0x17];
		b1[0x17] = (b2[0x10] - b2[0x17]) * costab[0];
		b1[0x11] = b2[0x11] + b2[0x16];
		b1[0x16] = (b2[0x11] - b2[0x16]) * costab[1];
		b1[0x12] = b2[0x12] + b2[0x15];
		b1[0x15] = (b2[0x12] - b2[0x15]) * costab[2];
		b1[0x13] = b2[0x13] + b2[0x14];
		b1[0x14] = (b2[0x13] - b2[0x14]) * costab[3];

		b1[0x18] = b2[0x18] + b2[0x1F];
		b1[0x1F] = (b2[0x1F] - b2[0x18]) * costab[0];
		b1[0x19] = b2[0x19] + b2[0x1E];
		b1[0x1E] = (b2[0x1E] - b2[0x19]) * costab[1];
		b1[0x1A] = b2[0x1A] + b2[0x1D];
		b1[0x1D] = (b2[0x1D] - b2[0x1A]) * costab[2];
		b1[0x1B] = b2[0x1B] + b2[0x1C];
		b1[0x1C] = (b2[0x1C] - b2[0x1B]) * costab[3];
	}

	{
		register real const cos0 = pnts[3][0];
		register real const cos1 = pnts[3][1];

		b2[0x00] = b1[0x00] + b1[0x03];
		b2[0x03] = (b1[0x00] - b1[0x03]) * cos0;
		b2[0x01] = b1[0x01] + b1[0x02];
		b2[0x02] = (b1[0x01] - b1[0x02]) * cos1;

		b2[0x04] = b1[0x04] + b1[0x07];
		b2[0x07] = (b1[0x07] - b1[0x04]) * cos0;
		b2[0x05] = b1[0x05] + b1[0x06];
		b2[0x06] = (b1[0x06] - b1[0x05]) * cos1;

		b2[0x08] = b1[0x08] + b1[0x0B];
		b2[0x0B] = (b1[0x08] - b1[0x0B]) * cos0;
		b2[0x09] = b1[0x09] + b1[0x0A];
		b2[0x0A] = (b1[0x09] - b1[0x0A]) * cos1;

		b2[0x0C] = b1[0x0C] + b1[0x0F];
		b2[0x0F] = (b1[0x0F] - b1[0x0C]) * cos0;
		b2[0x0D] = b1[0x0D] + b1[0x0E];
		b2[0x0E] = (b1[0x0E] - b1[0x0D]) * cos1;

		b2[0x10] = b1[0x10] + b1[0x13];
		b2[0x13] = (b1[0x10] - b1[0x13]) * cos0;
		b2[0x11] = b1[0x11] + b1[0x12];
		b2[0x12] = (b1[0x11] - b1[0x12]) * cos1;

		b2[0x14] = b1[0x14] + b1[0x17];
		b2[0x17] = (b1[0x17] - b1[0x14]) * cos0;
		b2[0x15] = b1[0x15] + b1[0x16];
		b2[0x16] = (b1[0x16] - b1[0x15]) * cos1;

		b2[0x18] = b1[0x18] + b1[0x1B];
		b2[0x1B] = (b1[0x18] - b1[0x1B]) * cos0;
		b2[0x19] = b1[0x19] + b1[0x1A];
		b2[0x1A] = (b1[0x19] - b1[0x1A]) * cos1;

		b2[0x1C] = b1[0x1C] + b1[0x1F];
		b2[0x1F] = (b1[0x1F] - b1[0x1C]) * cos0;
		b2[0x1D] = b1[0x1D] + b1[0x1E];
		b2[0x1E] = (b1[0x1E] - b1[0x1D]) * cos1;
	}

	{
		register real const cos0 = pnts[4][0];

		b1[0x00] = b2[0x00] + b2[0x01];
		b1[0x01] = (b2[0x00] - b2[0x01]) * cos0;
		b1[0x02] = b2[0x02] + b2[0x03];
		b1[0x03] = (b2[0x03] - b2[0x02]) * cos0;
		b1[0x02] += b1[0x03];

		b1[0x04] = b2[0x04] + b2[0x05];
		b1[0x05] = (b2[0x04] - b2[0x05]) * cos0;
		b1[0x06] = b2[0x06] + b2[0x07];
		b1[0x07] = (b2[0x07] - b2[0x06]) * cos0;
		b1[0x06] += b1[0x07];
		b1[0x04] += b1[0x06];
		b1[0x06] += b1[0x05];
		b1[0x05] += b1[0x07];

		b1[0x08] = b2[0x08] + b2[0x09];
		b1[0x09] = (b2[0x08] - b2[0x09]) * cos0;
		b1[0x0A] = b2[0x0A] + b2[0x0B];
		b1[0x0B] = (b2[0x0B] - b2[0x0A]) * cos0;
		b1[0x0A] += b1[0x0B];

		b1[0x0C] = b2[0x0C] + b2[0x0D];
		b1[0x0D] = (b2[0x0C] - b2[0x0D]) * cos0;
		b1[0x0E] = b2[0x0E] + b2[0x0F];
		b1[0x0F] = (b2[0x0F] - b2[0x0E]) * cos0;
		b1[0x0E] += b1[0x0F];
		b1[0x0C] += b1[0x0E];
		b1[0x0E] += b1[0x0D];
		b1[0x0D] += b1[0x0F];

		b1[0x10] = b2[0x10] + b2[0x11];
		b1[0x11] = (b2[0x10] - b2[0x11]) * cos0;
		b1[0x12] = b2[0x12] + b2[0x13];
		b1[0x13] = (b2[0x13] - b2[0x12]) * cos0;
		b1[0x12] += b1[0x13];

		b1[0x14] = b2[0x14] + b2[0x15];
		b1[0x15] = (b2[0x14] - b2[0x15]) * cos0;
		b1[0x16] = b2[0x16] + b2[0x17];
		b1[0x17] = (b2[0x17] - b2[0x16]) * cos0;
		b1[0x16] += b1[0x17];
		b1[0x14] += b1[0x16];
		b1[0x16] += b1[0x15];
		b1[0x15] += b1[0x17];

		b1[0x18] = b2[0x18] + b2[0x19];
		b1[0x19] = (b2[0x18] - b2[0x19]) * cos0;
		b1[0x1A] = b2[0x1A] + b2[0x1B];
		b1[0x1B] = (b2[0x1B] - b2[0x1A]) * cos0;
		b1[0x1A] += b1[0x1B];

		b1[0x1C] = b2[0x1C] + b2[0x1D];
		b1[0x1D] = (b2[0x1C] - b2[0x1D]) * cos0;
		b1[0x1E] = b2[0x1E] + b2[0x1F];
		b1[0x1F] = (b2[0x1F] - b2[0x1E]) * cos0;
		b1[0x1E] += b1[0x1F];
		b1[0x1C] += b1[0x1E];
		b1[0x1E] += b1[0x1D];
		b1[0x1D] += b1[0x1F];
	}

	out0[0x10 * 16] = b1[0x00];
	out0[0x10 * 12] = b1[0x04];
	out0[0x10 * 8] = b1[0x02];
	out0[0x10 * 4] = b1[0x06];
	out0[0x10 * 0] = b1[0x01];
	out1[0x10 * 0] = b1[0x01];
	out1[0x10 * 4] = b1[0x05];
	out1[0x10 * 8] = b1[0x03];
	out1[0x10 * 12] = b1[0x07];

	b1[0x08] += b1[0x0C];
	out0[0x10 * 14] = b1[0x08];
	b1[0x0C] += b1[0x0a];
	out0[0x10 * 10] = b1[0x0C];
	b1[0x0A] += b1[0x0E];
	out0[0x10 * 6] = b1[0x0A];
	b1[0x0E] += b1[0x09];
	out0[0x10 * 2] = b1[0x0E];
	b1[0x09] += b1[0x0D];
	out1[0x10 * 2] = b1[0x09];
	b1[0x0D] += b1[0x0B];
	out1[0x10 * 6] = b1[0x0D];
	b1[0x0B] += b1[0x0F];
	out1[0x10 * 10] = b1[0x0B];
	out1[0x10 * 14] = b1[0x0F];

	b1[0x18] += b1[0x1C];
	out0[0x10 * 15] = b1[0x10] + b1[0x18];
	out0[0x10 * 13] = b1[0x18] + b1[0x14];
	b1[0x1C] += b1[0x1a];
	out0[0x10 * 11] = b1[0x14] + b1[0x1C];
	out0[0x10 * 9] = b1[0x1C] + b1[0x12];
	b1[0x1A] += b1[0x1E];
	out0[0x10 * 7] = b1[0x12] + b1[0x1A];
	out0[0x10 * 5] = b1[0x1A] + b1[0x16];
	b1[0x1E] += b1[0x19];
	out0[0x10 * 3] = b1[0x16] + b1[0x1E];
	out0[0x10 * 1] = b1[0x1E] + b1[0x11];
	b1[0x19] += b1[0x1D];
	out1[0x10 * 1] = b1[0x11] + b1[0x19];
	out1[0x10 * 3] = b1[0x19] + b1[0x15];
	b1[0x1D] += b1[0x1B];
	out1[0x10 * 5] = b1[0x15] + b1[0x1D];
	out1[0x10 * 7] = b1[0x1D] + b1[0x13];
	b1[0x1B] += b1[0x1F];
	out1[0x10 * 9] = b1[0x13] + b1[0x1B];
	out1[0x10 * 11] = b1[0x1B] + b1[0x17];
	out1[0x10 * 13] = b1[0x17] + b1[0x1F];
	out1[0x10 * 15] = b1[0x1F];
}

void dct64(real* a, real* b, real* c)
{
	real bufs[0x40];
	dct64_1(a, b, bufs, bufs + 0x20, c);
}

real muls[MPG_MULS_COUNT][MPG_SCALE_COUNT];

void MPGAudioDecoder::I_step_one(unsigned int* bitAllocation, unsigned int scaleFactorIndices[2][SBLIMIT],
                                 frame* frameInfo)
{
	unsigned int* allocationCursor = bitAllocation;
	unsigned int* scaleFactorCursor = (unsigned int*)scaleFactorIndices;

	if (frameInfo->stereo)
	{
		int subband;
		int jointStereoBound = frameInfo->jsbound;
		for (subband = 0; subband < jointStereoBound; subband++)
		{
			*allocationCursor++ = getbits(4);
			*allocationCursor++ = getbits(4);
		}
		for (subband = jointStereoBound; subband < SBLIMIT; subband++)
		{
			*allocationCursor++ = getbits(4);
		}

		allocationCursor = bitAllocation;

		for (subband = 0; subband < jointStereoBound; subband++)
		{
			if ((*allocationCursor++))
			{
				*scaleFactorCursor++ = getbits(6);
			}
			if ((*allocationCursor++))
			{
				*scaleFactorCursor++ = getbits(6);
			}
		}
		for (subband = jointStereoBound; subband < SBLIMIT; subband++)
		{
			if ((*allocationCursor++))
			{
				*scaleFactorCursor++ = getbits(6);
				*scaleFactorCursor++ = getbits(6);
			}
		}
	}
	else
	{
		int subband;
		for (subband = 0; subband < SBLIMIT; subband++)
		{
			*allocationCursor++ = getbits(4);
		}
		allocationCursor = bitAllocation;
		for (subband = 0; subband < SBLIMIT; subband++)
		{
			if ((*allocationCursor++))
			{
				*scaleFactorCursor++ = getbits(6);
			}
		}
	}
}

void MPGAudioDecoder::I_step_two(real subbandSamples[2][SBLIMIT], unsigned int* bitAllocation,
                                 unsigned int scaleFactorIndices[2][SBLIMIT], frame* frameInfo)
{
	int                    subband, sampleAllocation;
	int                    encodedSamples[2 * SBLIMIT];
	int*                   sampleCursor;
	register unsigned int* allocationCursor;
	register unsigned int* scaleFactorCursor = (unsigned int*)scaleFactorIndices;

	if (frameInfo->stereo)
	{
		int            jointStereoBound = frameInfo->jsbound;
		register real* leftOutput = subbandSamples[0];
		register real* rightOutput = subbandSamples[1];
		allocationCursor = bitAllocation;
		for (sampleCursor = encodedSamples, subband = 0; subband < jointStereoBound; subband++)
		{
			if ((sampleAllocation = *allocationCursor++))
			{
				*sampleCursor++ = getbits(sampleAllocation + 1);
			}
			if ((sampleAllocation = *allocationCursor++))
			{
				*sampleCursor++ = getbits(sampleAllocation + 1);
			}
		}
		for (subband = jointStereoBound; subband < SBLIMIT; subband++)
		{
			if ((sampleAllocation = *allocationCursor++))
			{
				*sampleCursor++ = getbits(sampleAllocation + 1);
			}
		}

		allocationCursor = bitAllocation;
		for (sampleCursor = encodedSamples, subband = 0; subband < jointStereoBound; subband++)
		{
			if ((sampleAllocation = *allocationCursor++))
			{
				*leftOutput++ = (real)(((-1) << sampleAllocation) + (*sampleCursor++) + 1) *
				                muls[sampleAllocation + 1][*scaleFactorCursor++];
			}
			else
			{
				*leftOutput++ = 0.0;
			}
			if ((sampleAllocation = *allocationCursor++))
			{
				*rightOutput++ = (real)(((-1) << sampleAllocation) + (*sampleCursor++) + 1) *
				                 muls[sampleAllocation + 1][*scaleFactorCursor++];
			}
			else
			{
				*rightOutput++ = 0.0;
			}
		}
		for (sampleCursor = encodedSamples, subband = jointStereoBound; subband < SBLIMIT; subband++)
		{
			if ((sampleAllocation = *allocationCursor++))
			{
				real sampleValue = (real)((-1) << sampleAllocation) + (*sampleCursor++) + 1;
				*leftOutput++ = sampleValue * muls[sampleAllocation + 1][*scaleFactorCursor++];
				*rightOutput++ = sampleValue * muls[sampleAllocation + 1][*scaleFactorCursor++];
			}
			else
			{
				*leftOutput++ = *rightOutput++ = 0.0;
			}
		}
		for (subband = SBLIMIT >> frameInfo->down_sample; subband < 32; subband++)
		{
			subbandSamples[0][subband] = subbandSamples[1][subband] = 0.0;
		}
	}
	else
	{
		register real* leftOutput = subbandSamples[0];
		allocationCursor = bitAllocation;
		for (sampleCursor = encodedSamples, subband = 0; subband < SBLIMIT; subband++)
		{
			if ((sampleAllocation = *allocationCursor++))
			{
				*sampleCursor++ = getbits(sampleAllocation + 1);
			}
		}
		allocationCursor = bitAllocation;
		for (sampleCursor = encodedSamples, subband = 0; subband < SBLIMIT; subband++)
		{
			if ((sampleAllocation = *allocationCursor++))
			{
				*leftOutput++ = (real)(((-1) << sampleAllocation) + (*sampleCursor++) + 1) *
				                muls[sampleAllocation + 1][*scaleFactorCursor++];
			}
			else
			{
				*leftOutput++ = 0.0;
			}
		}
		for (subband = SBLIMIT >> frameInfo->down_sample; subband < 32; subband++)
		{
			subbandSamples[0][subband] = 0.0;
		}
	}
}

int MPGAudioDecoder::do_layer1(frame* frameInfo)
{
	int          clippedSamples = 0;
	int          sampleBlock, stereo = frameInfo->stereo;
	unsigned int bitAllocation[2 * SBLIMIT];
	unsigned int scaleFactors[2][SBLIMIT];
	real         subbandSamples[2][SBLIMIT];
	int          outputMode = frameInfo->single;

	if (stereo == 1 || outputMode == MPG_OUTPUT_DOWNMIX)
	{
		outputMode = MPG_OUTPUT_LEFT;
	}

	I_step_one(bitAllocation, scaleFactors, frameInfo);

	for (sampleBlock = 0; sampleBlock < SCALE_BLOCK; sampleBlock++)
	{
		I_step_two(subbandSamples, bitAllocation, scaleFactors, frameInfo);

		if (outputMode >= MPG_OUTPUT_LEFT)
		{
			clippedSamples += synth_1to1_mono(subbandSamples[outputMode], pcm_sample + pcm_point);
		}
		else
		{
			clippedSamples += synth_1to1(subbandSamples[0], 0, pcm_sample + pcm_point, 2);
			clippedSamples += synth_1to1(subbandSamples[1], 1, pcm_sample + pcm_point, 2);
		}
		pcm_point += frameInfo->block_size;
	}

	return clippedSamples;
}

static int grp_3tab[32 * 3] = {0};
static int grp_5tab[128 * 3] = {0};
static int grp_9tab[1024 * 3] = {0};

void MPGAudioDecoder::init_layer2()
{
	static double mulmul[MPG_MULS_COUNT] = {
		0.0,           -2.0 / 3.0,    2.0 / 3.0,     2.0 / 7.0,    2.0 / 15.0,   2.0 / 31.0,   2.0 / 63.0,
		2.0 / 127.0,   2.0 / 255.0,   2.0 / 511.0,   2.0 / 1023.0, 2.0 / 2047.0, 2.0 / 4095.0, 2.0 / 8191.0,
		2.0 / 16383.0, 2.0 / 32767.0, 2.0 / 65535.0, -4.0 / 5.0,   -2.0 / 5.0,   2.0 / 5.0,    4.0 / 5.0,
		-8.0 / 9.0,    -4.0 / 9.0,    -2.0 / 9.0,    2.0 / 9.0,    4.0 / 9.0,    8.0 / 9.0};
	static int  base[3][9] = {{1, 0, 2}, {17, 18, 0, 19, 20}, {21, 1, 22, 23, 0, 24, 25, 2, 26}};
	int         i, j, k, l, len;
	real*       table;
	static int  tablen[3] = {3, 5, 9};
	static int *itable, *tables[3] = {grp_3tab, grp_5tab, grp_9tab};

	for (i = 0; i < 3; i++)
	{
		itable = tables[i];
		len = tablen[i];
		for (j = 0; j < len; j++)
		{
			for (k = 0; k < len; k++)
			{
				for (l = 0; l < len; l++)
				{
					*itable++ = base[i][l];
					*itable++ = base[i][k];
					*itable++ = base[i][j];
				}
			}
		}
	}

	for (k = 0; k < MPG_MULS_COUNT; k++)
	{
		double m = mulmul[k];
		table = muls[k];
		for (j = 3, i = 0; i < 63; i++, j--)
		{
			*table++ = m * (pow(2.0, (double)j / 3.0));
		}
		*table++ = 0.0;
	}
}

void MPGAudioDecoder::II_step_one(unsigned int* bitAllocation, int* scaleFactors, frame* frameInfo)
{
	int              stereoShift = frameInfo->stereo - 1;
	int              subbandLimit = frameInfo->II_sblimit;
	int              jointStereoBound = frameInfo->jsbound;
	int              channelSubbandCount = frameInfo->II_sblimit << stereoShift;
	struct al_table* allocationTable = frameInfo->alloc;
	int              entriesRemaining;
	unsigned int *   scaleSelectionCursor, *allocationCursor;
	int              reusedScaleFactor, allocationBitCount;

	allocationCursor = bitAllocation;
	if (stereoShift)
	{
		for (entriesRemaining = jointStereoBound; entriesRemaining;
		     entriesRemaining--, allocationTable += (1 << allocationBitCount))
		{
			*allocationCursor++ = (char)getbits(allocationBitCount = allocationTable->bits);
			*allocationCursor++ = (char)getbits(allocationBitCount);
		}
		for (entriesRemaining = subbandLimit - jointStereoBound; entriesRemaining;
		     entriesRemaining--, allocationTable += (1 << allocationBitCount))
		{
			allocationCursor[0] = (char)getbits(allocationBitCount = allocationTable->bits);
			allocationCursor[1] = allocationCursor[0];
			allocationCursor += 2;
		}
		allocationCursor = bitAllocation;
		scaleSelectionCursor = scfsi_buf;
		for (entriesRemaining = channelSubbandCount; entriesRemaining; entriesRemaining--)
		{
			if (*allocationCursor++)
			{
				*scaleSelectionCursor++ = (char)getbits_fast(2);
			}
		}
	}
	else
	{
		for (entriesRemaining = subbandLimit; entriesRemaining;
		     entriesRemaining--, allocationTable += (1 << allocationBitCount))
		{
			*allocationCursor++ = (char)getbits(allocationBitCount = allocationTable->bits);
		}
		allocationCursor = bitAllocation;
		scaleSelectionCursor = scfsi_buf;
		for (entriesRemaining = subbandLimit; entriesRemaining; entriesRemaining--)
		{
			if (*allocationCursor++)
			{
				*scaleSelectionCursor++ = (char)getbits_fast(2);
			}
		}
	}

	allocationCursor = bitAllocation;
	scaleSelectionCursor = scfsi_buf;
	for (entriesRemaining = channelSubbandCount; entriesRemaining; entriesRemaining--)
	{
		if (*allocationCursor++)
		{
			switch (*scaleSelectionCursor++)
			{
			case 0:
				*scaleFactors++ = getbits_fast(6);
				*scaleFactors++ = getbits_fast(6);
				*scaleFactors++ = getbits_fast(6);
				break;
			case 1:
				*scaleFactors++ = reusedScaleFactor = getbits_fast(6);
				*scaleFactors++ = reusedScaleFactor;
				*scaleFactors++ = getbits_fast(6);
				break;
			case 2:
				*scaleFactors++ = reusedScaleFactor = getbits_fast(6);
				*scaleFactors++ = reusedScaleFactor;
				*scaleFactors++ = reusedScaleFactor;
				break;
			default:
				*scaleFactors++ = getbits_fast(6);
				*scaleFactors++ = reusedScaleFactor = getbits_fast(6);
				*scaleFactors++ = reusedScaleFactor;
				break;
			}
		}
	}
}

void MPGAudioDecoder::II_step_two(unsigned int* bitAllocation, real subbandSamples[2][4][SBLIMIT], int* scaleFactors,
                                  frame* frameInfo, int scaleFactorGroup)
{
	unsigned int     subband;
	int              channel, sampleBits, allocationCode;
	int              channelCount = frameInfo->stereo;
	int              subbandLimit = frameInfo->II_sblimit;
	int              jointStereoBound = frameInfo->jsbound;
	struct al_table *allocationEntry, *allocationTable = frameInfo->alloc;
	unsigned int*    allocationCursor = bitAllocation;
	int              quantizationCode, allocationBitCount;

	for (subband = 0; (int)subband < jointStereoBound; subband++, allocationTable += (1 << allocationBitCount))
	{
		allocationBitCount = allocationTable->bits;
		for (channel = 0; channel < channelCount; channel++)
		{
			if ((allocationCode = *allocationCursor++))
			{
				sampleBits = (allocationEntry = allocationTable + allocationCode)->bits;
				if ((quantizationCode = allocationEntry->d) < 0)
				{
					real sampleScale = muls[sampleBits][scaleFactors[scaleFactorGroup]];
					subbandSamples[channel][0][subband] =
						((real)((int)getbits(sampleBits) + quantizationCode)) * sampleScale;
					subbandSamples[channel][1][subband] =
						((real)((int)getbits(sampleBits) + quantizationCode)) * sampleScale;
					subbandSamples[channel][2][subband] =
						((real)((int)getbits(sampleBits) + quantizationCode)) * sampleScale;
				}
				else
				{
					static int*  table[] = {0, 0, 0, grp_3tab, 0, grp_5tab, 0, 0, 0, grp_9tab};
					unsigned int groupCode, *groupValues, scaleIndex = scaleFactors[scaleFactorGroup];
					groupCode = (unsigned int)getbits(sampleBits);
					groupValues = (unsigned int*)(table[quantizationCode] + groupCode + groupCode + groupCode);
					subbandSamples[channel][0][subband] = muls[*groupValues++][scaleIndex];
					subbandSamples[channel][1][subband] = muls[*groupValues++][scaleIndex];
					subbandSamples[channel][2][subband] = muls[*groupValues][scaleIndex];
				}
				scaleFactors += 3;
			}
			else
			{
				subbandSamples[channel][0][subband] = subbandSamples[channel][1][subband] =
					subbandSamples[channel][2][subband] = 0.0;
			}
		}
	}

	for (subband = jointStereoBound; (int)subband < subbandLimit;
	     subband++, allocationTable += (1 << allocationBitCount))
	{
		allocationBitCount = allocationTable->bits;
		allocationCursor++;
		if ((allocationCode = *allocationCursor++))
		{
			sampleBits = (allocationEntry = allocationTable + allocationCode)->bits;
			if ((quantizationCode = allocationEntry->d) < 0)
			{
				real sampleScale;
				sampleScale = muls[sampleBits][scaleFactors[scaleFactorGroup + 3]];
				subbandSamples[1][0][subband] =
					(subbandSamples[0][0][subband] = (real)((int)getbits(sampleBits) + quantizationCode)) * sampleScale;
				subbandSamples[1][1][subband] =
					(subbandSamples[0][1][subband] = (real)((int)getbits(sampleBits) + quantizationCode)) * sampleScale;
				subbandSamples[1][2][subband] =
					(subbandSamples[0][2][subband] = (real)((int)getbits(sampleBits) + quantizationCode)) * sampleScale;
				sampleScale = muls[sampleBits][scaleFactors[scaleFactorGroup]];
				subbandSamples[0][0][subband] *= sampleScale;
				subbandSamples[0][1][subband] *= sampleScale;
				subbandSamples[0][2][subband] *= sampleScale;
			}
			else
			{
				static int*  table[] = {0, 0, 0, grp_3tab, 0, grp_5tab, 0, 0, 0, grp_9tab};
				unsigned int groupCode, *groupValues, leftScaleIndex, rightScaleIndex;
				leftScaleIndex = scaleFactors[scaleFactorGroup];
				rightScaleIndex = scaleFactors[scaleFactorGroup + 3];
				groupCode = (unsigned int)getbits(sampleBits);
				groupValues = (unsigned int*)(table[quantizationCode] + groupCode + groupCode + groupCode);
				subbandSamples[0][0][subband] = muls[*groupValues][leftScaleIndex];
				subbandSamples[1][0][subband] = muls[*groupValues++][rightScaleIndex];
				subbandSamples[0][1][subband] = muls[*groupValues][leftScaleIndex];
				subbandSamples[1][1][subband] = muls[*groupValues++][rightScaleIndex];
				subbandSamples[0][2][subband] = muls[*groupValues][leftScaleIndex];
				subbandSamples[1][2][subband] = muls[*groupValues][rightScaleIndex];
			}
			scaleFactors += 6;
		}
		else
		{
			subbandSamples[0][0][subband] = subbandSamples[0][1][subband] = subbandSamples[0][2][subband] =
				subbandSamples[1][0][subband] = subbandSamples[1][1][subband] = subbandSamples[1][2][subband] = 0.0;
		}
	}

	if (subbandLimit > (SBLIMIT >> frameInfo->down_sample))
	{
		subbandLimit = SBLIMIT >> frameInfo->down_sample;
	}

	for (subband = subbandLimit; (int)subband < SBLIMIT; subband++)
	{
		for (channel = 0; channel < channelCount; channel++)
		{
			subbandSamples[channel][0][subband] = subbandSamples[channel][1][subband] =
				subbandSamples[channel][2][subband] = 0.0;
		}
	}
}

int MPGAudioDecoder::do_layer2(frame* frameInfo)
{
	int          clippedSamples = 0;
	int          sampleBlock, sampleInGroup;
	int          channelCount = frameInfo->stereo;
	real         subbandSamples[2][4][SBLIMIT];
	unsigned int bitAllocation[64];
	int          scaleFactors[192];
	int          outputMode = frameInfo->single;

	if (channelCount == 1 || outputMode == MPG_OUTPUT_DOWNMIX)
	{
		outputMode = MPG_OUTPUT_LEFT;
	}

	II_step_one(bitAllocation, scaleFactors, frameInfo);

	for (sampleBlock = 0; sampleBlock < SCALE_BLOCK; sampleBlock++)
	{
		II_step_two(bitAllocation, subbandSamples, scaleFactors, frameInfo, sampleBlock >> 2);
		for (sampleInGroup = 0; sampleInGroup < 3; sampleInGroup++)
		{
			if (outputMode >= MPG_OUTPUT_LEFT)
			{
				clippedSamples += synth_1to1_mono(subbandSamples[outputMode][sampleInGroup], pcm_sample + pcm_point);
			}
			else
			{
				clippedSamples += synth_1to1(subbandSamples[0][sampleInGroup], 0, pcm_sample + pcm_point, 2);
				clippedSamples += synth_1to1(subbandSamples[1][sampleInGroup], 1, pcm_sample + pcm_point, 2);
			}
			pcm_point += frameInfo->block_size;
		}
	}

	return clippedSamples;
}

static real ispow[8207];
static real aa_ca[8], aa_cs[8];
static real COS1[12][6];
static real win[MPG_BLOCK_TYPE_COUNT][36];
static real win1[MPG_BLOCK_TYPE_COUNT][36];
static real gainpow2[256 + 118 + 4];
static real COS9[9];
static real COS6_1, COS6_2;
static real tfcos36[9];
static real tfcos12[3];
static real cos9[3], cos18[3];

struct bandInfoStruct
{
	int longIdx[23];
	int longDiff[22];
	int shortIdx[14];
	int shortDiff[13];
};

int longLimit[MPG_SAMPLE_RATE_COUNT][23];
int shortLimit[MPG_SAMPLE_RATE_COUNT][14];

struct bandInfoStruct bandInfo[MPG_SAMPLE_RATE_COUNT] = {
	{{0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 52, 62, 74, 90, 110, 134, 162, 196, 238, 288, 342, 418, 576},
     {4, 4, 4, 4, 4, 4, 6, 6, 8, 8, 10, 12, 16, 20, 24, 28, 34, 42, 50, 54, 76, 158},
     {0, 12, 24, 36, 48, 66, 90, 120, 156, 198, 252, 318, 408, 576},
     {4, 4, 4, 4, 6, 8, 10, 12, 14, 18, 22, 30, 56}},
	{{0, 4, 8, 12, 16, 20, 24, 30, 36, 42, 50, 60, 72, 88, 106, 128, 156, 190, 230, 276, 330, 384, 576},
     {4, 4, 4, 4, 4, 4, 6, 6, 6, 8, 10, 12, 16, 18, 22, 28, 34, 40, 46, 54, 54, 192},
     {0, 12, 24, 36, 48, 66, 84, 114, 150, 192, 240, 300, 378, 576},
     {4, 4, 4, 4, 6, 6, 10, 12, 14, 16, 20, 26, 66}},
	{{0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 54, 66, 82, 102, 126, 156, 194, 240, 296, 364, 448, 550, 576},
     {4, 4, 4, 4, 4, 4, 6, 6, 8, 10, 12, 16, 20, 24, 30, 38, 46, 56, 68, 84, 102, 26},
     {0, 12, 24, 36, 48, 66, 90, 126, 174, 234, 312, 414, 540, 576},
     {4, 4, 4, 4, 6, 8, 12, 16, 20, 26, 34, 42, 12}},
	{{0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576},
     {6, 6, 6, 6, 6, 6, 8, 10, 12, 14, 16, 20, 24, 28, 32, 38, 46, 52, 60, 68, 58, 54},
     {0, 12, 24, 36, 54, 72, 96, 126, 168, 222, 300, 396, 522, 576},
     {4, 4, 4, 6, 6, 8, 10, 14, 18, 26, 32, 42, 18}},
	{{0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 114, 136, 162, 194, 232, 278, 330, 394, 464, 540, 576},
     {6, 6, 6, 6, 6, 6, 8, 10, 12, 14, 16, 18, 22, 26, 32, 38, 46, 52, 64, 70, 76, 36},
     {0, 12, 24, 36, 54, 78, 108, 144, 186, 240, 312, 408, 540, 576},
     {4, 4, 4, 6, 8, 10, 12, 14, 18, 24, 32, 44, 12}},
	{{0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576},
     {6, 6, 6, 6, 6, 6, 8, 10, 12, 14, 16, 20, 24, 28, 32, 38, 46, 52, 60, 68, 58, 54},
     {0, 12, 24, 36, 54, 78, 108, 144, 186, 240, 312, 402, 522, 576},
     {4, 4, 4, 6, 8, 10, 12, 14, 18, 24, 30, 40, 18}},
	{{0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576},
     {6, 6, 6, 6, 6, 6, 8, 10, 12, 14, 16, 20, 24, 28, 32, 38, 46, 52, 60, 68, 58, 54},
     {0, 12, 24, 36, 54, 72, 96, 126, 168, 222, 300, 396, 522, 576},
     {4, 4, 4, 6, 6, 8, 10, 14, 18, 26, 32, 42, 18}},
};

static int  mapbuf0[MPG_SAMPLE_RATE_COUNT][152];
static int  mapbuf1[MPG_SAMPLE_RATE_COUNT][156];
static int  mapbuf2[MPG_SAMPLE_RATE_COUNT][44];
static int* map[MPG_SAMPLE_RATE_COUNT][3];
static int* mapend[MPG_SAMPLE_RATE_COUNT][3];

static unsigned int n_slen2[512];
static unsigned int i_slen2[256];

static real tan1_1[16], tan2_1[16], tan1_2[16], tan2_2[16];
static real pow1_1[2][16], pow2_1[2][16], pow1_2[2][16], pow2_2[2][16];

void init_layer3(int down_sample)
{
	int i, j, k, l;

	for (i = -256; i < 118 + 4; i++)
	{
		gainpow2[i + 256] = pow((double)2.0, -0.25 * (double)(i + 210));
	}

	for (i = 0; i < 8207; i++)
	{
		ispow[i] = pow((double)i, (double)4.0 / 3.0);
	}

	for (i = 0; i < 8; i++)
	{
		static double Ci[8] = {-0.6, -0.535, -0.33, -0.185, -0.095, -0.041, -0.0142, -0.0037};
		double        sq = sqrt(1.0 + Ci[i] * Ci[i]);
		aa_cs[i] = 1.0 / sq;
		aa_ca[i] = Ci[i] / sq;
	}

	for (i = 0; i < 18; i++)
	{
		win[MPG_BLOCK_TYPE_NORMAL][i] = win[MPG_BLOCK_TYPE_START][i] =
			0.5 * sin(MPG_PI / 72.0 * (double)(2 * (i + 0) + 1)) / cos(MPG_PI * (double)(2 * (i + 0) + 19) / 72.0);
		win[MPG_BLOCK_TYPE_NORMAL][i + 18] = win[MPG_BLOCK_TYPE_STOP][i + 18] =
			0.5 * sin(MPG_PI / 72.0 * (double)(2 * (i + 18) + 1)) / cos(MPG_PI * (double)(2 * (i + 18) + 19) / 72.0);
	}
	for (i = 0; i < 6; i++)
	{
		win[MPG_BLOCK_TYPE_START][i + 18] = 0.5 / cos(MPG_PI * (double)(2 * (i + 18) + 19) / 72.0);
		win[MPG_BLOCK_TYPE_STOP][i + 12] = 0.5 / cos(MPG_PI * (double)(2 * (i + 12) + 19) / 72.0);
		win[MPG_BLOCK_TYPE_START][i + 24] =
			0.5 * sin(MPG_PI / 24.0 * (double)(2 * i + 13)) / cos(MPG_PI * (double)(2 * (i + 24) + 19) / 72.0);
		win[MPG_BLOCK_TYPE_START][i + 30] = win[MPG_BLOCK_TYPE_STOP][i] = 0.0;
		win[MPG_BLOCK_TYPE_STOP][i + 6] =
			0.5 * sin(MPG_PI / 24.0 * (double)(2 * i + 1)) / cos(MPG_PI * (double)(2 * (i + 6) + 19) / 72.0);
	}

	for (i = 0; i < 9; i++)
	{
		COS9[i] = cos(MPG_PI / 18.0 * (double)i);
	}

	for (i = 0; i < 9; i++)
	{
		tfcos36[i] = 0.5 / cos(MPG_PI * (double)(i * 2 + 1) / 36.0);
	}
	for (i = 0; i < 3; i++)
	{
		tfcos12[i] = 0.5 / cos(MPG_PI * (double)(i * 2 + 1) / 12.0);
	}

	COS6_1 = cos(MPG_PI / 6.0 * (double)1);
	COS6_2 = cos(MPG_PI / 6.0 * (double)2);

	cos9[0] = cos(1.0 * MPG_PI / 9.0);
	cos9[1] = cos(5.0 * MPG_PI / 9.0);
	cos9[2] = cos(7.0 * MPG_PI / 9.0);
	cos18[0] = cos(1.0 * MPG_PI / 18.0);
	cos18[1] = cos(11.0 * MPG_PI / 18.0);
	cos18[2] = cos(13.0 * MPG_PI / 18.0);

	for (i = 0; i < 12; i++)
	{
		win[MPG_BLOCK_TYPE_SHORT][i] =
			0.5 * sin(MPG_PI / 24.0 * (double)(2 * i + 1)) / cos(MPG_PI * (double)(2 * i + 7) / 24.0);
		for (j = 0; j < 6; j++)
		{
			COS1[i][j] = cos(MPG_PI / 24.0 * (double)((2 * i + 7) * (2 * j + 1)));
		}
	}

	for (j = 0; j < MPG_BLOCK_TYPE_COUNT; j++)
	{
		static int len[MPG_BLOCK_TYPE_COUNT] = {36, 36, 12, 36};
		for (i = 0; i < len[j]; i += 2)
		{
			win1[j][i] = +win[j][i];
		}
		for (i = 1; i < len[j]; i += 2)
		{
			win1[j][i] = -win[j][i];
		}
	}

	for (i = 0; i < 16; i++)
	{
		double t = tan((double)i * MPG_PI / 12.0);
		tan1_1[i] = t / (1.0 + t);
		tan2_1[i] = 1.0 / (1.0 + t);
		tan1_2[i] = MPG_SQRT2 * t / (1.0 + t);
		tan2_2[i] = MPG_SQRT2 / (1.0 + t);

		for (j = 0; j < 2; j++)
		{
			double base = pow(2.0, -0.25 * (j + 1.0));
			double p1 = 1.0, p2 = 1.0;
			if (i > 0)
			{
				if (i & 1)
				{
					p1 = pow(base, (i + 1.0) * 0.5);
				}
				else
				{
					p2 = pow(base, i * 0.5);
				}
			}
			pow1_1[j][i] = p1;
			pow2_1[j][i] = p2;
			pow1_2[j][i] = (MPG_SQRT2 * p1);
			pow2_2[j][i] = (MPG_SQRT2 * p2);
		}
	}

	for (j = 0; j < MPG_SAMPLE_RATE_COUNT; j++)
	{
		struct bandInfoStruct* bi = &bandInfo[j];
		int*                   mp;
		int                    cb, lwin;
		int*                   bdf;

		mp = map[j][0] = mapbuf0[j];
		bdf = bi->longDiff;
		for (i = 0, cb = 0; cb < 8; cb++, i += *bdf++)
		{
			*mp++ = (*bdf) >> 1;
			*mp++ = i;
			*mp++ = 3;
			*mp++ = cb;
		}
		bdf = bi->shortDiff + 3;
		for (cb = 3; cb < 13; cb++)
		{
			int l = (*bdf++) >> 1;
			for (lwin = 0; lwin < 3; lwin++)
			{
				*mp++ = l;
				*mp++ = i + lwin;
				*mp++ = lwin;
				*mp++ = cb;
			}
			i += 6 * l;
		}
		mapend[j][0] = mp;

		mp = map[j][1] = mapbuf1[j];
		bdf = bi->shortDiff + 0;
		for (i = 0, cb = 0; cb < 13; cb++)
		{
			int l = (*bdf++) >> 1;
			for (lwin = 0; lwin < 3; lwin++)
			{
				*mp++ = l;
				*mp++ = i + lwin;
				*mp++ = lwin;
				*mp++ = cb;
			}
			i += 6 * l;
		}
		mapend[j][1] = mp;

		mp = map[j][2] = mapbuf2[j];
		bdf = bi->longDiff;
		for (cb = 0; cb < 22; cb++)
		{
			*mp++ = (*bdf++) >> 1;
			*mp++ = cb;
		}
		mapend[j][2] = mp;
	}

	for (j = 0; j < MPG_SAMPLE_RATE_COUNT; j++)
	{
		for (i = 0; i < 23; i++)
		{
			longLimit[j][i] = (bandInfo[j].longIdx[i] - 1 + 8) / 18 + 1;
			if (longLimit[j][i] > (SBLIMIT >> down_sample))
			{
				longLimit[j][i] = SBLIMIT >> down_sample;
			}
		}
		for (i = 0; i < 14; i++)
		{
			shortLimit[j][i] = (bandInfo[j].shortIdx[i] - 1) / 18 + 1;
			if (shortLimit[j][i] > (SBLIMIT >> down_sample))
			{
				shortLimit[j][i] = SBLIMIT >> down_sample;
			}
		}
	}

	for (i = 0; i < 5; i++)
	{
		for (j = 0; j < 6; j++)
		{
			for (k = 0; k < 6; k++)
			{
				int n = k + j * 6 + i * 36;
				i_slen2[n] = i | (j << 3) | (k << 6) | (3 << 12);
			}
		}
	}
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 4; j++)
		{
			for (k = 0; k < 4; k++)
			{
				int n = k + j * 4 + i * 16;
				i_slen2[n + 180] = i | (j << 3) | (k << 6) | (4 << 12);
			}
		}
	}
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 3; j++)
		{
			int n = j + i * 3;
			i_slen2[n + 244] = i | (j << 3) | (5 << 12);
			n_slen2[n + 500] = i | (j << 3) | (2 << 12) | (1 << 15);
		}
	}

	for (i = 0; i < 5; i++)
	{
		for (j = 0; j < 5; j++)
		{
			for (k = 0; k < 4; k++)
			{
				for (l = 0; l < 4; l++)
				{
					int n = l + k * 4 + j * 16 + i * 80;
					n_slen2[n] = i | (j << 3) | (k << 6) | (l << 9) | (0 << 12);
				}
			}
		}
	}
	for (i = 0; i < 5; i++)
	{
		for (j = 0; j < 5; j++)
		{
			for (k = 0; k < 4; k++)
			{
				int n = k + j * 4 + i * 20;
				n_slen2[n + 400] = i | (j << 3) | (k << 6) | (1 << 12);
			}
		}
	}
}

void MPGAudioDecoder::III_get_side_info_1(III_sideinfo* sideInfo, int channelCount, bool32_t midSideStereo,
                                          long sampleRateIndex, int outputMode)
{
	int channel, granule;
	int gainAdjustment = (outputMode == MPG_OUTPUT_DOWNMIX) ? 4 : 0;

	sideInfo->main_data_begin = getbits(9);
	if (channelCount == 1)
	{
		sideInfo->private_bits = getbits_fast(5);
	}
	else
	{
		sideInfo->private_bits = getbits_fast(3);
	}

	for (channel = 0; channel < channelCount; channel++)
	{
		sideInfo->ch[channel].gr[0].scfsi = -1;
		sideInfo->ch[channel].gr[1].scfsi = getbits_fast(4);
	}

	for (granule = 0; granule < 2; granule++)
	{
		for (channel = 0; channel < channelCount; channel++)
		{
			register struct gr_info_s* granuleInfo = &(sideInfo->ch[channel].gr[granule]);

			granuleInfo->part2_3_length = getbits(12);
			granuleInfo->big_values = getbits_fast(9);
			if (granuleInfo->big_values > MPG_BIG_VALUES_MAX)
			{
			}
			granuleInfo->pow2gain = gainpow2 + 256 - getbits_fast(8) + gainAdjustment;
			if (midSideStereo)
			{
				granuleInfo->pow2gain += 2;
			}
			granuleInfo->scalefac_compress = getbits_fast(4);
			if (get1bit())
			{
				int i;
				granuleInfo->block_type = static_cast<MPG_BLOCK_TYPE>(getbits_fast(2));
				granuleInfo->mixed_block_flag = get1bit();
				granuleInfo->table_select[0] = getbits_fast(5);
				granuleInfo->table_select[1] = getbits_fast(5);
				granuleInfo->table_select[2] = 0;
				for (i = 0; i < 3; i++)
				{
					granuleInfo->full_gain[i] = granuleInfo->pow2gain + (getbits_fast(3) << 3);
				}

				granuleInfo->region1start = 36 >> 1;
				granuleInfo->region2start = MPG_BIG_VALUES_MAX;
			}
			else
			{
				int i, region0Count, region1Count;
				for (i = 0; i < 3; i++)
				{
					granuleInfo->table_select[i] = getbits_fast(5);
				}
				region0Count = getbits_fast(4);
				region1Count = getbits_fast(3);
				granuleInfo->region1start = bandInfo[sampleRateIndex].longIdx[region0Count + 1] >> 1;
				granuleInfo->region2start = bandInfo[sampleRateIndex].longIdx[region0Count + 1 + region1Count + 1] >> 1;
				granuleInfo->block_type = MPG_BLOCK_TYPE_NORMAL;
				granuleInfo->mixed_block_flag = 0;
			}
			granuleInfo->preflag = get1bit();
			granuleInfo->scalefac_scale = get1bit();
			granuleInfo->count1table_select = get1bit();
		}
	}
}

void MPGAudioDecoder::III_get_side_info_2(III_sideinfo* sideInfo, int channelCount, bool32_t midSideStereo,
                                          long sampleRateIndex, int outputMode)
{
	int channel;
	int gainAdjustment = (outputMode == MPG_OUTPUT_DOWNMIX) ? 4 : 0;

	sideInfo->main_data_begin = getbits(8);
	if (channelCount == 1)
	{
		sideInfo->private_bits = get1bit();
	}
	else
	{
		sideInfo->private_bits = getbits_fast(2);
	}

	for (channel = 0; channel < channelCount; channel++)
	{
		register struct gr_info_s* granuleInfo = &(sideInfo->ch[channel].gr[0]);

		granuleInfo->part2_3_length = getbits(12);
		granuleInfo->big_values = getbits_fast(9);
		if (granuleInfo->big_values > MPG_BIG_VALUES_MAX)
		{
		}
		granuleInfo->pow2gain = gainpow2 + 256 - getbits_fast(8) + gainAdjustment;
		if (midSideStereo)
		{
			granuleInfo->pow2gain += 2;
		}
		granuleInfo->scalefac_compress = getbits(9);
		if (get1bit())
		{
			int i;
			granuleInfo->block_type = static_cast<MPG_BLOCK_TYPE>(getbits_fast(2));
			granuleInfo->mixed_block_flag = get1bit();
			granuleInfo->table_select[0] = getbits_fast(5);
			granuleInfo->table_select[1] = getbits_fast(5);
			granuleInfo->table_select[2] = 0;
			for (i = 0; i < 3; i++)
			{
				granuleInfo->full_gain[i] = granuleInfo->pow2gain + (getbits_fast(3) << 3);
			}

			if (granuleInfo->block_type == MPG_BLOCK_TYPE_NORMAL)
			{
				return;
			}
			if (granuleInfo->block_type == MPG_BLOCK_TYPE_SHORT)
			{
				granuleInfo->region1start = 36 >> 1;
			}
			else
			{
				granuleInfo->region1start = 54 >> 1;
			}
			granuleInfo->region2start = MPG_BIG_VALUES_MAX;
		}
		else
		{
			int i, region0Count, region1Count;
			for (i = 0; i < 3; i++)
			{
				granuleInfo->table_select[i] = getbits_fast(5);
			}
			region0Count = getbits_fast(4);
			region1Count = getbits_fast(3);
			granuleInfo->region1start = bandInfo[sampleRateIndex].longIdx[region0Count + 1] >> 1;
			granuleInfo->region2start = bandInfo[sampleRateIndex].longIdx[region0Count + 1 + region1Count + 1] >> 1;
			granuleInfo->block_type = MPG_BLOCK_TYPE_NORMAL;
			granuleInfo->mixed_block_flag = 0;
		}
		granuleInfo->scalefac_scale = get1bit();
		granuleInfo->count1table_select = get1bit();
	}
}

int MPGAudioDecoder::III_get_scale_factors_1(int* scf, gr_info_s* gr_info)
{
	static unsigned char slen[2][16] = {{0, 0, 0, 0, 3, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4},
	                                    {0, 1, 2, 3, 0, 1, 2, 3, 1, 2, 3, 1, 2, 3, 2, 3}};
	int                  numbits;
	int                  num0 = slen[0][gr_info->scalefac_compress];
	int                  num1 = slen[1][gr_info->scalefac_compress];

	if (gr_info->block_type == MPG_BLOCK_TYPE_SHORT)
	{
		int i = 18;
		numbits = (num0 + num1) * 18;

		if (gr_info->mixed_block_flag)
		{
			for (i = 8; i; i--)
			{
				*scf++ = getbits_fast(num0);
			}
			i = 9;
			numbits -= num0;
		}

		for (; i; i--)
		{
			*scf++ = getbits_fast(num0);
		}
		for (i = 18; i; i--)
		{
			*scf++ = getbits_fast(num1);
		}
		*scf++ = 0;
		*scf++ = 0;
		*scf++ = 0;
	}
	else
	{
		int i;
		int scfsi = gr_info->scfsi;

		if (scfsi < 0)
		{
			for (i = 11; i; i--)
			{
				*scf++ = getbits_fast(num0);
			}
			for (i = 10; i; i--)
			{
				*scf++ = getbits_fast(num1);
			}
			numbits = (num0 + num1) * 10 + num0;
		}
		else
		{
			numbits = 0;
			if (!(scfsi & 0x8))
			{
				for (i = 6; i; i--)
				{
					*scf++ = getbits_fast(num0);
				}
				numbits += num0 * 6;
			}
			else
			{
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
			}

			if (!(scfsi & 0x4))
			{
				for (i = 5; i; i--)
				{
					*scf++ = getbits_fast(num0);
				}
				numbits += num0 * 5;
			}
			else
			{
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
			}

			if (!(scfsi & 0x2))
			{
				for (i = 5; i; i--)
				{
					*scf++ = getbits_fast(num1);
				}
				numbits += num1 * 5;
			}
			else
			{
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
			}

			if (!(scfsi & 0x1))
			{
				for (i = 5; i; i--)
				{
					*scf++ = getbits_fast(num1);
				}
				numbits += num1 * 5;
			}
			else
			{
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
				*scf++ = 0;
			}
		}

		*scf++ = 0;
	}
	return numbits;
}

int MPGAudioDecoder::III_get_scale_factors_2(int* scf, gr_info_s* gr_info, bool32_t i_stereo)
{
	unsigned char* pnt;
	int            i, j;
	unsigned int   slen;
	int            n = 0;
	int            numbits = 0;

	static unsigned char stab[3][6][4] = {
		{{6, 5, 5, 5}, {6, 5, 7, 3}, {11, 10, 0, 0}, {7, 7, 7, 0}, {6, 6, 6, 3}, {8, 8, 5, 0}},
		{{9, 9, 9, 9}, {9, 9, 12, 6}, {18, 18, 0, 0}, {12, 12, 12, 0}, {12, 9, 9, 6}, {15, 12, 9, 0}},
		{{6, 9, 9, 9}, {6, 9, 12, 6}, {15, 18, 0, 0}, {6, 15, 12, 0}, {6, 12, 9, 6}, {6, 18, 9, 0}}};

	if (i_stereo)
	{
		slen = i_slen2[gr_info->scalefac_compress >> 1];
	}
	else
	{
		slen = n_slen2[gr_info->scalefac_compress];
	}

	gr_info->preflag = (slen >> 15) & 0x1;

	n = 0;
	if (gr_info->block_type == MPG_BLOCK_TYPE_SHORT)
	{
		n++;
		if (gr_info->mixed_block_flag)
		{
			n++;
		}
	}

	pnt = stab[n][(slen >> 12) & 0x7];

	for (i = 0; i < 4; i++)
	{
		int num = slen & 0x7;
		slen >>= 3;
		if (num)
		{
			for (j = 0; j < (int)(pnt[i]); j++)
			{
				*scf++ = getbits(num);
			}
			numbits += pnt[i] * num;
		}
		else
		{
			for (j = 0; j < (int)(pnt[i]); j++)
			{
				*scf++ = 0;
			}
		}
	}

	n = (n << 1) + 1;
	for (i = 0; i < n; i++)
	{
		*scf++ = 0;
	}

	return numbits;
}

static int pretab1[22] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 3, 2, 0};
static int pretab2[22] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

#define READ_HUFFMAN_PAIR(tree, firstValue, secondValue, bitsRemaining)                                                \
	{                                                                                                                  \
		register short* huffmanCursor = (tree)->table;                                                                 \
		while (((secondValue) = *huffmanCursor++) < 0)                                                                 \
		{                                                                                                              \
			if (get1bit())                                                                                             \
			{                                                                                                          \
				huffmanCursor -= (secondValue);                                                                        \
			}                                                                                                          \
			(bitsRemaining)--;                                                                                         \
		}                                                                                                              \
		(firstValue) = (secondValue) >> 4;                                                                             \
		(secondValue) &= 0xf;                                                                                          \
	}

#define READ_HUFFMAN_COUNT1(tree, count1Mask, bitsRemaining)                                                           \
	{                                                                                                                  \
		register short* huffmanCursor = (tree)->table;                                                                 \
		while (((count1Mask) = *huffmanCursor++) < 0)                                                                  \
		{                                                                                                              \
			(bitsRemaining)--;                                                                                         \
			if ((bitsRemaining) < 0)                                                                                   \
			{                                                                                                          \
				(bitsRemaining)++;                                                                                     \
				(count1Mask) = 0;                                                                                      \
				break;                                                                                                 \
			}                                                                                                          \
			if (get1bit())                                                                                             \
			{                                                                                                          \
				huffmanCursor -= (count1Mask);                                                                         \
			}                                                                                                          \
		}                                                                                                              \
	}

bool32_t MPGAudioDecoder::III_dequantize_sample(real xr[SBLIMIT][SSLIMIT], int* scaleFactors, gr_info_s* gr_info,
                                                int sampleRateIndex, int scaleFactorBits)
{
	int   gainIndexShift = 1 + gr_info->scalefac_scale;
	real* spectralOutput = &xr[0][0];
	int   regionPairCounts[3], count1Groups;
	int   huffmanBitsRemaining = gr_info->part2_3_length - scaleFactorBits;
	int*  bandMapEnd;

	{
		int bigValuePairs = gr_info->big_values;
		int region1End = gr_info->region1start;
		int region2End = gr_info->region2start;

		count1Groups = (MPG_BIG_VALUES_MAX - bigValuePairs) >> 1;
		if (bigValuePairs <= region1End)
		{
			regionPairCounts[0] = bigValuePairs;
			regionPairCounts[1] = 0;
			regionPairCounts[2] = 0;
		}
		else
		{
			regionPairCounts[0] = region1End;
			if (bigValuePairs <= region2End)
			{
				regionPairCounts[1] = bigValuePairs - regionPairCounts[0];
				regionPairCounts[2] = 0;
			}
			else
			{
				regionPairCounts[1] = region2End - regionPairCounts[0];
				regionPairCounts[2] = bigValuePairs - region2End;
			}
		}
	}

	if (gr_info->block_type == MPG_BLOCK_TYPE_SHORT)
	{
		int           i, lastNonzeroBand[4];
		int           spectralStride = 0, windowIndex = 0, scaleFactorBand = 0;
		register real spectralGain = 0.0;
		register int *bandMapCursor, bandPairsRemaining;

		if (gr_info->mixed_block_flag)
		{
			lastNonzeroBand[3] = -1;
			lastNonzeroBand[0] = lastNonzeroBand[1] = lastNonzeroBand[2] = 2;
			bandMapCursor = map[sampleRateIndex][0];
			bandMapEnd = mapend[sampleRateIndex][0];
		}
		else
		{
			lastNonzeroBand[0] = lastNonzeroBand[1] = lastNonzeroBand[2] = lastNonzeroBand[3] = -1;
			bandMapCursor = map[sampleRateIndex][1];
			bandMapEnd = mapend[sampleRateIndex][1];
		}

		bandPairsRemaining = 0;
		for (i = 0; i < 2; i++)
		{
			int             pairsRemaining = regionPairCounts[i];
			struct newhuff* huffmanTable = ht + gr_info->table_select[i];
			for (; pairsRemaining; pairsRemaining--, bandPairsRemaining--)
			{
				register int x, y;
				if ((!bandPairsRemaining))
				{
					bandPairsRemaining = *bandMapCursor++;
					spectralOutput = &xr[0][0] + (*bandMapCursor++);
					windowIndex = *bandMapCursor++;
					scaleFactorBand = *bandMapCursor++;
					if (windowIndex == 3)
					{
						spectralGain = gr_info->pow2gain[(*scaleFactors++) << gainIndexShift];
						spectralStride = 1;
					}
					else
					{
						spectralGain = gr_info->full_gain[windowIndex][(*scaleFactors++) << gainIndexShift];
						spectralStride = 3;
					}
				}
				READ_HUFFMAN_PAIR(huffmanTable, x, y, huffmanBitsRemaining);
				if (x == 15)
				{
					lastNonzeroBand[windowIndex] = scaleFactorBand;
					huffmanBitsRemaining -= huffmanTable->linbits + 1;
					x += getbits(huffmanTable->linbits);
					if (get1bit())
					{
						*spectralOutput = -ispow[x] * spectralGain;
					}
					else
					{
						*spectralOutput = ispow[x] * spectralGain;
					}
				}
				else if (x)
				{
					lastNonzeroBand[windowIndex] = scaleFactorBand;
					if (get1bit())
					{
						*spectralOutput = -ispow[x] * spectralGain;
					}
					else
					{
						*spectralOutput = ispow[x] * spectralGain;
					}
					huffmanBitsRemaining--;
				}
				else
				{
					*spectralOutput = 0.0;
				}
				spectralOutput += spectralStride;
				if (y == 15)
				{
					lastNonzeroBand[windowIndex] = scaleFactorBand;
					huffmanBitsRemaining -= huffmanTable->linbits + 1;
					y += getbits(huffmanTable->linbits);
					if (get1bit())
					{
						*spectralOutput = -ispow[y] * spectralGain;
					}
					else
					{
						*spectralOutput = ispow[y] * spectralGain;
					}
				}
				else if (y)
				{
					lastNonzeroBand[windowIndex] = scaleFactorBand;
					if (get1bit())
					{
						*spectralOutput = -ispow[y] * spectralGain;
					}
					else
					{
						*spectralOutput = ispow[y] * spectralGain;
					}
					huffmanBitsRemaining--;
				}
				else
				{
					*spectralOutput = 0.0;
				}
				spectralOutput += spectralStride;
			}
		}
		for (; count1Groups && (huffmanBitsRemaining > 0); count1Groups--)
		{
			struct newhuff* huffmanTable = htc + gr_info->count1table_select;
			register short  count1Mask;
			READ_HUFFMAN_COUNT1(huffmanTable, count1Mask, huffmanBitsRemaining);

			for (i = 0; i < 4; i++)
			{
				if (!(i & 1))
				{
					if (!bandPairsRemaining)
					{
						bandPairsRemaining = *bandMapCursor++;
						spectralOutput = &xr[0][0] + (*bandMapCursor++);
						windowIndex = *bandMapCursor++;
						scaleFactorBand = *bandMapCursor++;
						if (windowIndex == 3)
						{
							spectralGain = gr_info->pow2gain[(*scaleFactors++) << gainIndexShift];
							spectralStride = 1;
						}
						else
						{
							spectralGain = gr_info->full_gain[windowIndex][(*scaleFactors++) << gainIndexShift];
							spectralStride = 3;
						}
					}
					bandPairsRemaining--;
				}
				if (count1Mask & (0x8 >> i))
				{
					lastNonzeroBand[windowIndex] = scaleFactorBand;
					huffmanBitsRemaining--;
					if (huffmanBitsRemaining < 0)
					{
						huffmanBitsRemaining++;
						break;
					}
					if (get1bit())
					{
						*spectralOutput = -spectralGain;
					}
					else
					{
						*spectralOutput = spectralGain;
					}
				}
				else
				{
					*spectralOutput = 0.0;
				}
				spectralOutput += spectralStride;
			}
		}

		while (bandMapCursor < bandMapEnd)
		{
			if (!bandPairsRemaining)
			{
				bandPairsRemaining = *bandMapCursor++;
				spectralOutput = &xr[0][0] + *bandMapCursor++;
				if ((*bandMapCursor++) == 3)
				{
					spectralStride = 1;
				}
				else
				{
					spectralStride = 3;
				}
				bandMapCursor++;
			}
			bandPairsRemaining--;
			*spectralOutput = 0.0;
			spectralOutput += spectralStride;
			*spectralOutput = 0.0;
			spectralOutput += spectralStride;
		}

		gr_info->maxband[0] = lastNonzeroBand[0] + 1;
		gr_info->maxband[1] = lastNonzeroBand[1] + 1;
		gr_info->maxband[2] = lastNonzeroBand[2] + 1;
		gr_info->maxbandl = lastNonzeroBand[3] + 1;

		{
			int shortBandCount = lastNonzeroBand[0] > lastNonzeroBand[1] ? lastNonzeroBand[0] : lastNonzeroBand[1];
			shortBandCount = (shortBandCount > lastNonzeroBand[2] ? shortBandCount : lastNonzeroBand[2]) + 1;
			gr_info->maxb = shortBandCount ? shortLimit[sampleRateIndex][shortBandCount]
			                               : longLimit[sampleRateIndex][lastNonzeroBand[3] + 1];
		}
	}
	else
	{
		int*          pretab = gr_info->preflag ? pretab1 : pretab2;
		int           i, lastNonzeroBand = -1;
		int           scaleFactorBand = 0;
		register int* bandMapCursor = map[sampleRateIndex][2];
		register real spectralGain = 0.0;
		register int  bandPairsRemaining = 0;

		for (i = 0; i < 3; i++)
		{
			int             pairsRemaining = regionPairCounts[i];
			struct newhuff* huffmanTable = ht + gr_info->table_select[i];

			for (; pairsRemaining; pairsRemaining--, bandPairsRemaining--)
			{
				int x, y;

				if (!bandPairsRemaining)
				{
					bandPairsRemaining = *bandMapCursor++;
					spectralGain = gr_info->pow2gain[((*scaleFactors++) + (*pretab++)) << gainIndexShift];
					scaleFactorBand = *bandMapCursor++;
				}
				READ_HUFFMAN_PAIR(huffmanTable, x, y, huffmanBitsRemaining);
				if (x == 15)
				{
					lastNonzeroBand = scaleFactorBand;
					huffmanBitsRemaining -= huffmanTable->linbits + 1;
					x += getbits(huffmanTable->linbits);
					if (get1bit())
					{
						*spectralOutput++ = -ispow[x] * spectralGain;
					}
					else
					{
						*spectralOutput++ = ispow[x] * spectralGain;
					}
				}
				else if (x)
				{
					lastNonzeroBand = scaleFactorBand;
					if (get1bit())
					{
						*spectralOutput++ = -ispow[x] * spectralGain;
					}
					else
					{
						*spectralOutput++ = ispow[x] * spectralGain;
					}
					huffmanBitsRemaining--;
				}
				else
				{
					*spectralOutput++ = 0.0;
				}

				if (y == 15)
				{
					lastNonzeroBand = scaleFactorBand;
					huffmanBitsRemaining -= huffmanTable->linbits + 1;
					y += getbits(huffmanTable->linbits);
					if (get1bit())
					{
						*spectralOutput++ = -ispow[y] * spectralGain;
					}
					else
					{
						*spectralOutput++ = ispow[y] * spectralGain;
					}
				}
				else if (y)
				{
					lastNonzeroBand = scaleFactorBand;
					if (get1bit())
					{
						*spectralOutput++ = -ispow[y] * spectralGain;
					}
					else
					{
						*spectralOutput++ = ispow[y] * spectralGain;
					}
					huffmanBitsRemaining--;
				}
				else
				{
					*spectralOutput++ = 0.0;
				}
			}
		}

		for (; count1Groups && (huffmanBitsRemaining > 0); count1Groups--)
		{
			struct newhuff* huffmanTable = htc + gr_info->count1table_select;
			register short  count1Mask;
			READ_HUFFMAN_COUNT1(huffmanTable, count1Mask, huffmanBitsRemaining);

			for (i = 0; i < 4; i++)
			{
				if (!(i & 1))
				{
					if (!bandPairsRemaining)
					{
						bandPairsRemaining = *bandMapCursor++;
						scaleFactorBand = *bandMapCursor++;
						spectralGain = gr_info->pow2gain[((*scaleFactors++) + (*pretab++)) << gainIndexShift];
					}
					bandPairsRemaining--;
				}
				if (count1Mask & (0x8 >> i))
				{
					lastNonzeroBand = scaleFactorBand;
					huffmanBitsRemaining--;
					if (huffmanBitsRemaining < 0)
					{
						huffmanBitsRemaining++;
						break;
					}
					if (get1bit())
					{
						*spectralOutput++ = -spectralGain;
					}
					else
					{
						*spectralOutput++ = spectralGain;
					}
				}
				else
				{
					*spectralOutput++ = 0.0;
				}
			}
		}

		for (i = (&xr[SBLIMIT][SSLIMIT] - spectralOutput) >> 1; i; i--)
		{
			*spectralOutput++ = 0.0;
			*spectralOutput++ = 0.0;
		}

		gr_info->maxbandl = lastNonzeroBand + 1;
		gr_info->maxb = longLimit[sampleRateIndex][gr_info->maxbandl];
	}

	while (huffmanBitsRemaining > 16)
	{
		getbits(16);
		huffmanBitsRemaining -= 16;
	}
	if (huffmanBitsRemaining > 0)
	{
		getbits(huffmanBitsRemaining);
	}
	else if (huffmanBitsRemaining < 0)
	{
		return true;
	}
	return false;
}

bool32_t MPGAudioDecoder::III_dequantize_sample_ms(real xr[2][SBLIMIT][SSLIMIT], int* scaleFactors, gr_info_s* gr_info,
                                                   int sampleRateIndex, int scaleFactorBits)
{
	int   gainIndexShift = 1 + gr_info->scalefac_scale;
	real* rightSpectrum = &xr[1][0][0];
	real* leftSpectrum = &xr[0][0][0];
	int   regionPairCounts[3], count1Groups;
	int   huffmanBitsRemaining = gr_info->part2_3_length - scaleFactorBits;
	int*  bandMapEnd;

	{
		int bigValuePairs = gr_info->big_values;
		int region1End = gr_info->region1start;
		int region2End = gr_info->region2start;

		count1Groups = (MPG_BIG_VALUES_MAX - bigValuePairs) >> 1;
		if (bigValuePairs <= region1End)
		{
			regionPairCounts[0] = bigValuePairs;
			regionPairCounts[1] = 0;
			regionPairCounts[2] = 0;
		}
		else
		{
			regionPairCounts[0] = region1End;
			if (bigValuePairs <= region2End)
			{
				regionPairCounts[1] = bigValuePairs - regionPairCounts[0];
				regionPairCounts[2] = 0;
			}
			else
			{
				regionPairCounts[1] = region2End - regionPairCounts[0];
				regionPairCounts[2] = bigValuePairs - region2End;
			}
		}
	}

	if (gr_info->block_type == MPG_BLOCK_TYPE_SHORT)
	{
		int           i, lastNonzeroBand[4];
		int           spectralStride = 0, windowIndex = 0, scaleFactorBand = 0;
		register real spectralGain = 0.0;
		register int *bandMapCursor, bandPairsRemaining = 0;

		if (gr_info->mixed_block_flag)
		{
			lastNonzeroBand[3] = -1;
			lastNonzeroBand[0] = lastNonzeroBand[1] = lastNonzeroBand[2] = 2;
			bandMapCursor = map[sampleRateIndex][0];
			bandMapEnd = mapend[sampleRateIndex][0];
		}
		else
		{
			lastNonzeroBand[0] = lastNonzeroBand[1] = lastNonzeroBand[2] = lastNonzeroBand[3] = -1;
			bandMapCursor = map[sampleRateIndex][1];
			bandMapEnd = mapend[sampleRateIndex][1];
		}

		for (i = 0; i < 2; i++)
		{
			int             pairsRemaining = regionPairCounts[i];
			struct newhuff* huffmanTable = ht + gr_info->table_select[i];
			for (; pairsRemaining; pairsRemaining--, bandPairsRemaining--)
			{
				int x, y;

				if (!bandPairsRemaining)
				{
					bandPairsRemaining = *bandMapCursor++;
					rightSpectrum = &xr[1][0][0] + *bandMapCursor;
					leftSpectrum = &xr[0][0][0] + *bandMapCursor++;
					windowIndex = *bandMapCursor++;
					scaleFactorBand = *bandMapCursor++;
					if (windowIndex == 3)
					{
						spectralGain = gr_info->pow2gain[(*scaleFactors++) << gainIndexShift];
						spectralStride = 1;
					}
					else
					{
						spectralGain = gr_info->full_gain[windowIndex][(*scaleFactors++) << gainIndexShift];
						spectralStride = 3;
					}
				}
				READ_HUFFMAN_PAIR(huffmanTable, x, y, huffmanBitsRemaining);
				if (x == 15)
				{
					lastNonzeroBand[windowIndex] = scaleFactorBand;
					huffmanBitsRemaining -= huffmanTable->linbits + 1;
					x += getbits(huffmanTable->linbits);
					if (get1bit())
					{
						real a = ispow[x] * spectralGain;
						*rightSpectrum = *leftSpectrum + a;
						*leftSpectrum -= a;
					}
					else
					{
						real a = ispow[x] * spectralGain;
						*rightSpectrum = *leftSpectrum - a;
						*leftSpectrum += a;
					}
				}
				else if (x)
				{
					lastNonzeroBand[windowIndex] = scaleFactorBand;
					if (get1bit())
					{
						real a = ispow[x] * spectralGain;
						*rightSpectrum = *leftSpectrum + a;
						*leftSpectrum -= a;
					}
					else
					{
						real a = ispow[x] * spectralGain;
						*rightSpectrum = *leftSpectrum - a;
						*leftSpectrum += a;
					}
					huffmanBitsRemaining--;
				}
				else
				{
					*rightSpectrum = *leftSpectrum;
				}
				rightSpectrum += spectralStride;
				leftSpectrum += spectralStride;

				if (y == 15)
				{
					lastNonzeroBand[windowIndex] = scaleFactorBand;
					huffmanBitsRemaining -= huffmanTable->linbits + 1;
					y += getbits(huffmanTable->linbits);
					if (get1bit())
					{
						real a = ispow[y] * spectralGain;
						*rightSpectrum = *leftSpectrum + a;
						*leftSpectrum -= a;
					}
					else
					{
						real a = ispow[y] * spectralGain;
						*rightSpectrum = *leftSpectrum - a;
						*leftSpectrum += a;
					}
				}
				else if (y)
				{
					lastNonzeroBand[windowIndex] = scaleFactorBand;
					if (get1bit())
					{
						real a = ispow[y] * spectralGain;
						*rightSpectrum = *leftSpectrum + a;
						*leftSpectrum -= a;
					}
					else
					{
						real a = ispow[y] * spectralGain;
						*rightSpectrum = *leftSpectrum - a;
						*leftSpectrum += a;
					}
					huffmanBitsRemaining--;
				}
				else
				{
					*rightSpectrum = *leftSpectrum;
				}
				rightSpectrum += spectralStride;
				leftSpectrum += spectralStride;
			}
		}

		for (; count1Groups && (huffmanBitsRemaining > 0); count1Groups--)
		{
			struct newhuff* huffmanTable = htc + gr_info->count1table_select;
			register short  count1Mask;
			READ_HUFFMAN_COUNT1(huffmanTable, count1Mask, huffmanBitsRemaining);

			for (i = 0; i < 4; i++)
			{
				if (!(i & 1))
				{
					if (!bandPairsRemaining)
					{
						bandPairsRemaining = *bandMapCursor++;
						rightSpectrum = &xr[1][0][0] + *bandMapCursor;
						leftSpectrum = &xr[0][0][0] + *bandMapCursor++;
						windowIndex = *bandMapCursor++;
						scaleFactorBand = *bandMapCursor++;
						if (windowIndex == 3)
						{
							spectralGain = gr_info->pow2gain[(*scaleFactors++) << gainIndexShift];
							spectralStride = 1;
						}
						else
						{
							spectralGain = gr_info->full_gain[windowIndex][(*scaleFactors++) << gainIndexShift];
							spectralStride = 3;
						}
					}
					bandPairsRemaining--;
				}
				if (count1Mask & (0x8 >> i))
				{
					lastNonzeroBand[windowIndex] = scaleFactorBand;
					huffmanBitsRemaining--;
					if (huffmanBitsRemaining < 0)
					{
						huffmanBitsRemaining++;
						break;
					}
					if (get1bit())
					{
						*rightSpectrum = *leftSpectrum + spectralGain;
						*leftSpectrum -= spectralGain;
					}
					else
					{
						*rightSpectrum = *leftSpectrum - spectralGain;
						*leftSpectrum += spectralGain;
					}
				}
				else
				{
					*rightSpectrum = *leftSpectrum;
				}
				rightSpectrum += spectralStride;
				leftSpectrum += spectralStride;
			}
		}

		while (bandMapCursor < bandMapEnd)
		{
			if (!bandPairsRemaining)
			{
				bandPairsRemaining = *bandMapCursor++;
				rightSpectrum = &xr[0][0][0] + *bandMapCursor;
				leftSpectrum = &xr[0][0][0] + *bandMapCursor++;
				if (*bandMapCursor++ == 3)
				{
					spectralStride = 1;
				}
				else
				{
					spectralStride = 3;
				}
				bandMapCursor++;
			}
			bandPairsRemaining--;
			*rightSpectrum = *leftSpectrum;
			rightSpectrum += spectralStride;
			leftSpectrum += spectralStride;
			*rightSpectrum = *leftSpectrum;
			rightSpectrum += spectralStride;
			leftSpectrum += spectralStride;
		}

		gr_info->maxband[0] = lastNonzeroBand[0] + 1;
		gr_info->maxband[1] = lastNonzeroBand[1] + 1;
		gr_info->maxband[2] = lastNonzeroBand[2] + 1;
		gr_info->maxbandl = lastNonzeroBand[3] + 1;

		{
			int shortBandCount = lastNonzeroBand[0] > lastNonzeroBand[1] ? lastNonzeroBand[0] : lastNonzeroBand[1];
			shortBandCount = (shortBandCount > lastNonzeroBand[2] ? shortBandCount : lastNonzeroBand[2]) + 1;
			gr_info->maxb = shortBandCount ? shortLimit[sampleRateIndex][shortBandCount]
			                               : longLimit[sampleRateIndex][lastNonzeroBand[3] + 1];
		}
	}
	else
	{
		int*          pretab = gr_info->preflag ? pretab1 : pretab2;
		int           i, lastNonzeroBand = -1;
		int           scaleFactorBand = 0;
		register int  bandPairsRemaining = 0, *bandMapCursor = map[sampleRateIndex][2];
		register real spectralGain = 0.0;

		for (i = 0; i < 3; i++)
		{
			int             pairsRemaining = regionPairCounts[i];
			struct newhuff* huffmanTable = ht + gr_info->table_select[i];

			for (; pairsRemaining; pairsRemaining--, bandPairsRemaining--)
			{
				int x, y;
				if (!bandPairsRemaining)
				{
					bandPairsRemaining = *bandMapCursor++;
					scaleFactorBand = *bandMapCursor++;
					spectralGain = gr_info->pow2gain[((*scaleFactors++) + (*pretab++)) << gainIndexShift];
				}
				READ_HUFFMAN_PAIR(huffmanTable, x, y, huffmanBitsRemaining);
				if (x == 15)
				{
					lastNonzeroBand = scaleFactorBand;
					huffmanBitsRemaining -= huffmanTable->linbits + 1;
					x += getbits(huffmanTable->linbits);
					if (get1bit())
					{
						real a = ispow[x] * spectralGain;
						*rightSpectrum++ = *leftSpectrum + a;
						*leftSpectrum++ -= a;
					}
					else
					{
						real a = ispow[x] * spectralGain;
						*rightSpectrum++ = *leftSpectrum - a;
						*leftSpectrum++ += a;
					}
				}
				else if (x)
				{
					lastNonzeroBand = scaleFactorBand;
					if (get1bit())
					{
						real a = ispow[x] * spectralGain;
						*rightSpectrum++ = *leftSpectrum + a;
						*leftSpectrum++ -= a;
					}
					else
					{
						real a = ispow[x] * spectralGain;
						*rightSpectrum++ = *leftSpectrum - a;
						*leftSpectrum++ += a;
					}
					huffmanBitsRemaining--;
				}
				else
				{
					*rightSpectrum++ = *leftSpectrum++;
				}

				if (y == 15)
				{
					lastNonzeroBand = scaleFactorBand;
					huffmanBitsRemaining -= huffmanTable->linbits + 1;
					y += getbits(huffmanTable->linbits);
					if (get1bit())
					{
						real a = ispow[y] * spectralGain;
						*rightSpectrum++ = *leftSpectrum + a;
						*leftSpectrum++ -= a;
					}
					else
					{
						real a = ispow[y] * spectralGain;
						*rightSpectrum++ = *leftSpectrum - a;
						*leftSpectrum++ += a;
					}
				}
				else if (y)
				{
					lastNonzeroBand = scaleFactorBand;
					if (get1bit())
					{
						real a = ispow[y] * spectralGain;
						*rightSpectrum++ = *leftSpectrum + a;
						*leftSpectrum++ -= a;
					}
					else
					{
						real a = ispow[y] * spectralGain;
						*rightSpectrum++ = *leftSpectrum - a;
						*leftSpectrum++ += a;
					}
					huffmanBitsRemaining--;
				}
				else
				{
					*rightSpectrum++ = *leftSpectrum++;
				}
			}
		}

		for (; count1Groups && (huffmanBitsRemaining > 0); count1Groups--)
		{
			struct newhuff* huffmanTable = htc + gr_info->count1table_select;
			register short  count1Mask;
			READ_HUFFMAN_COUNT1(huffmanTable, count1Mask, huffmanBitsRemaining);

			for (i = 0; i < 4; i++)
			{
				if (!(i & 1))
				{
					if (!bandPairsRemaining)
					{
						bandPairsRemaining = *bandMapCursor++;
						scaleFactorBand = *bandMapCursor++;
						spectralGain = gr_info->pow2gain[((*scaleFactors++) + (*pretab++)) << gainIndexShift];
					}
					bandPairsRemaining--;
				}
				if (count1Mask & (0x8 >> i))
				{
					lastNonzeroBand = scaleFactorBand;
					huffmanBitsRemaining--;
					if (huffmanBitsRemaining <= 0)
					{
						huffmanBitsRemaining++;
						break;
					}
					if (get1bit())
					{
						*rightSpectrum++ = *leftSpectrum + spectralGain;
						*leftSpectrum++ -= spectralGain;
					}
					else
					{
						*rightSpectrum++ = *leftSpectrum - spectralGain;
						*leftSpectrum++ += spectralGain;
					}
				}
				else
				{
					*rightSpectrum++ = *leftSpectrum++;
				}
			}
		}
		for (i = (&xr[1][SBLIMIT][SSLIMIT] - rightSpectrum) >> 1; i; i--)
		{
			*rightSpectrum++ = *leftSpectrum++;
			*rightSpectrum++ = *leftSpectrum++;
		}

		gr_info->maxbandl = lastNonzeroBand + 1;
		gr_info->maxb = longLimit[sampleRateIndex][gr_info->maxbandl];
	}

	if (huffmanBitsRemaining > 0)
	{
		getbits(huffmanBitsRemaining);
	}
	return false;
}

#undef READ_HUFFMAN_PAIR
#undef READ_HUFFMAN_COUNT1

void MPGAudioDecoder::III_i_stereo(real xr_buf[2][SBLIMIT][SSLIMIT], int* scaleFactors, gr_info_s* granuleInfo,
                                   int sampleRateIndex, bool32_t midSideStereo, bool32_t lowSamplingFrequency)
{
	real(*xr)[SBLIMIT * SSLIMIT] = (real(*)[SBLIMIT * SSLIMIT]) xr_buf;
	struct bandInfoStruct* bi = &bandInfo[sampleRateIndex];
	real *                 leftRatios, *rightRatios;

	if (lowSamplingFrequency)
	{
		int p = granuleInfo->scalefac_compress & 0x1;
		if (midSideStereo)
		{
			leftRatios = pow1_2[p];
			rightRatios = pow2_2[p];
		}
		else
		{
			leftRatios = pow1_1[p];
			rightRatios = pow2_1[p];
		}
	}
	else
	{
		if (midSideStereo)
		{
			leftRatios = tan1_2;
			rightRatios = tan2_2;
		}
		else
		{
			leftRatios = tan1_1;
			rightRatios = tan2_1;
		}
	}

	if (granuleInfo->block_type == MPG_BLOCK_TYPE_SHORT)
	{
		int windowIndex, processLongBands = 0;
		if (granuleInfo->mixed_block_flag)
		{
			processLongBands = 1;
		}

		for (windowIndex = 0; windowIndex < 3; windowIndex++)
		{
			int intensityPosition, valuesRemaining, spectralIndex, scaleFactorBand = granuleInfo->maxband[windowIndex];
			if (scaleFactorBand > 3)
			{
				processLongBands = 0;
			}

			for (; scaleFactorBand < 12; scaleFactorBand++)
			{
				intensityPosition = scaleFactors[scaleFactorBand * 3 + windowIndex - granuleInfo->mixed_block_flag];
				if (intensityPosition != 7)
				{
					real leftGain, rightGain;
					valuesRemaining = bi->shortDiff[scaleFactorBand];
					spectralIndex = bi->shortIdx[scaleFactorBand] + windowIndex;
					leftGain = leftRatios[intensityPosition];
					rightGain = rightRatios[intensityPosition];
					for (; valuesRemaining > 0; valuesRemaining--, spectralIndex += 3)
					{
						real spectralSample = xr[0][spectralIndex];
						xr[0][spectralIndex] = spectralSample * leftGain;
						xr[1][spectralIndex] = spectralSample * rightGain;
					}
				}
			}

			intensityPosition = scaleFactors[11 * 3 + windowIndex - granuleInfo->mixed_block_flag];
			valuesRemaining = bi->shortDiff[12];
			spectralIndex = bi->shortIdx[12] + windowIndex;
			if (intensityPosition != 7)
			{
				real leftGain, rightGain;
				leftGain = leftRatios[intensityPosition];
				rightGain = rightRatios[intensityPosition];
				for (; valuesRemaining > 0; valuesRemaining--, spectralIndex += 3)
				{
					real spectralSample = xr[0][spectralIndex];
					xr[0][spectralIndex] = spectralSample * leftGain;
					xr[1][spectralIndex] = spectralSample * rightGain;
				}
			}
		}

		if (processLongBands)
		{
			int scaleFactorBand = granuleInfo->maxbandl;
			int spectralIndex = bi->longIdx[scaleFactorBand];

			for (; scaleFactorBand < 8; scaleFactorBand++)
			{
				int valuesRemaining = bi->longDiff[scaleFactorBand];
				int intensityPosition = scaleFactors[scaleFactorBand];
				if (intensityPosition != 7)
				{
					real leftGain, rightGain;
					leftGain = leftRatios[intensityPosition];
					rightGain = rightRatios[intensityPosition];
					for (; valuesRemaining > 0; valuesRemaining--, spectralIndex++)
					{
						real spectralSample = xr[0][spectralIndex];
						xr[0][spectralIndex] = spectralSample * leftGain;
						xr[1][spectralIndex] = spectralSample * rightGain;
					}
				}
				else
				{
					spectralIndex += valuesRemaining;
				}
			}
		}
	}
	else
	{
		int scaleFactorBand = granuleInfo->maxbandl;
		int intensityPosition, spectralIndex = bi->longIdx[scaleFactorBand];
		for (; scaleFactorBand < 21; scaleFactorBand++)
		{
			int valuesRemaining = bi->longDiff[scaleFactorBand];
			intensityPosition = scaleFactors[scaleFactorBand];
			if (intensityPosition != 7)
			{
				real leftGain, rightGain;
				leftGain = leftRatios[intensityPosition];
				rightGain = rightRatios[intensityPosition];
				for (; valuesRemaining > 0; valuesRemaining--, spectralIndex++)
				{
					real spectralSample = xr[0][spectralIndex];
					xr[0][spectralIndex] = spectralSample * leftGain;
					xr[1][spectralIndex] = spectralSample * rightGain;
				}
			}
			else
			{
				spectralIndex += valuesRemaining;
			}
		}

		intensityPosition = scaleFactors[20];
		if (intensityPosition != 7)
		{
			int  valuesRemaining;
			real leftGain = leftRatios[intensityPosition], rightGain = rightRatios[intensityPosition];

			for (valuesRemaining = bi->longDiff[21]; valuesRemaining > 0; valuesRemaining--, spectralIndex++)
			{
				real spectralSample = xr[0][spectralIndex];
				xr[0][spectralIndex] = spectralSample * leftGain;
				xr[1][spectralIndex] = spectralSample * rightGain;
			}
		}
	}
}

void MPGAudioDecoder::III_antialias(real xr[SBLIMIT][SSLIMIT], gr_info_s* granuleInfo)
{
	int subbandBoundaries;

	if (granuleInfo->block_type == MPG_BLOCK_TYPE_SHORT)
	{
		if (!granuleInfo->mixed_block_flag)
		{
			return;
		}
		subbandBoundaries = 1;
	}
	else
	{
		subbandBoundaries = granuleInfo->maxb - 1;
	}

	{
		int   boundariesRemaining;
		real* upperEdge = xr[1];

		for (boundariesRemaining = subbandBoundaries; boundariesRemaining; boundariesRemaining--, upperEdge += 10)
		{
			int   butterfly;
			real *cosineWeights = aa_cs, *aliasWeights = aa_ca;
			real* lowerEdge = upperEdge;

			for (butterfly = 7; butterfly >= 0; butterfly--)
			{
				register real lowerSample = *--lowerEdge, upperSample = *upperEdge;
				*lowerEdge = (lowerSample * (*cosineWeights)) - (upperSample * (*aliasWeights));
				*upperEdge++ = (upperSample * (*cosineWeights++)) + (lowerSample * (*aliasWeights++));
			}
		}
	}
}

static void dct36(real* inbuf, real* o1, real* o2, real* wintab, real* tsbuf)
{
	real tmp[18];

	{
		inbuf[17] += inbuf[16];

		real* const in = inbuf;
		in[16] = static_cast<double>(in[16]) + in[15];
		in[15] = static_cast<double>(in[15]) + in[14];
		in[14] = static_cast<double>(in[14]) + in[13];
		in[13] = static_cast<double>(in[13]) + in[12];
		in[12] = static_cast<double>(in[12]) + in[11];
		in[11] = static_cast<double>(in[11]) + in[10];
		in[10] = static_cast<double>(in[10]) + in[9];
		in[9] = static_cast<double>(in[9]) + in[8];
		in[8] = static_cast<double>(in[8]) + in[7];
		in[7] = static_cast<double>(in[7]) + in[6];
		in[6] = static_cast<double>(in[6]) + in[5];
		in[5] = static_cast<double>(in[5]) + in[4];
		in[4] = static_cast<double>(in[4]) + in[3];
		in[3] = static_cast<double>(in[3]) + in[2];
		in[2] = static_cast<double>(in[2]) + in[1];
		in[1] = static_cast<double>(in[1]) + in[0];

		in[17] += in[15];
		in[15] += in[13];
		in[13] += in[11];
		in[11] += in[9];
		in[9] += in[7];
		in[7] += in[5];
		in[5] += in[3];
		in[3] += in[1];

		{
			real t0, t1, t2, t3, t4, t5, t6, t7;

			t1 = COS6_2 * in[12];
			t2 = COS6_2 * (in[8] + in[16] - in[4]);

			t3 = in[0] + t1;
			t4 = in[0] - t1 - t1;
			t5 = t4 - t2;

			t0 = cos9[0] * (in[4] + in[8]);
			t1 = cos9[1] * (in[8] - in[16]);

			tmp[4] = t4 + t2 + t2;
			t2 = cos9[2] * (in[4] + in[16]);

			t6 = t3 - t0 - t2;
			t0 += t3 + t1;
			t3 += t2 - t1;

			t2 = cos18[0] * (in[2] + in[10]);
			t4 = cos18[1] * (in[10] - in[14]);
			t7 = COS6_1 * in[6];

			t1 = t2 + t4 + t7;
			tmp[0] = t0 + t1;
			tmp[8] = t0 - t1;
			t1 = cos18[2] * (in[2] + in[14]);
			t2 += t1 - t7;

			tmp[3] = t3 + t2;
			t0 = COS6_1 * (in[10] + in[14] - in[2]);
			tmp[5] = t3 - t2;

			t4 -= t1 + t7;

			tmp[1] = t5 - t0;
			tmp[7] = t5 + t0;
			tmp[2] = t6 + t4;
			tmp[6] = t6 - t4;
		}

		{
			real t0, t1, t2, t3, t4, t5, t6, t7;

			t1 = COS6_2 * in[13];
			t2 = COS6_2 * (in[9] + in[17] - in[5]);

			t3 = in[1] + t1;
			t4 = in[1] - t1 - t1;
			t5 = t4 - t2;

			t0 = cos9[0] * (in[5] + in[9]);
			t1 = cos9[1] * (in[9] - in[17]);

			tmp[13] = (t4 + t2 + t2) * tfcos36[17 - 13];
			t2 = cos9[2] * (in[5] + in[17]);

			t6 = t3 - t0 - t2;
			t0 += t3 + t1;
			t3 += t2 - t1;

			t2 = cos18[0] * (in[3] + in[11]);
			t4 = cos18[1] * (in[11] - in[15]);
			t7 = COS6_1 * in[7];

			t1 = t2 + t4 + t7;
			tmp[17] = (t0 + t1) * tfcos36[17 - 17];
			tmp[9] = (t0 - t1) * tfcos36[17 - 9];
			t1 = cos18[2] * (in[3] + in[15]);
			t2 += t1 - t7;

			tmp[14] = (t3 + t2) * tfcos36[17 - 14];
			t0 = COS6_1 * (in[11] + in[15] - in[3]);
			tmp[12] = (t3 - t2) * tfcos36[17 - 12];

			t4 -= t1 + t7;

			tmp[16] = (t5 - t0) * tfcos36[17 - 16];
			tmp[10] = (t5 + t0) * tfcos36[17 - 10];
			tmp[15] = (t6 + t4) * tfcos36[17 - 15];
			tmp[11] = (t6 - t4) * tfcos36[17 - 11];
		}

#define DCT36_MACRO(v)                                                                                                 \
	{                                                                                                                  \
		real tmpval;                                                                                                   \
		tmpval = tmp[(v)] + tmp[17 - (v)];                                                                             \
		out2[9 + (v)] = tmpval * w[27 + (v)];                                                                          \
		out2[8 - (v)] = tmpval * w[26 - (v)];                                                                          \
		tmpval = tmp[(v)] - tmp[17 - (v)];                                                                             \
		ts[SBLIMIT * (8 - (v))] = out1[8 - (v)] + tmpval * w[8 - (v)];                                                 \
		ts[SBLIMIT * (9 + (v))] = out1[9 + (v)] + tmpval * w[9 + (v)];                                                 \
	}

		{
			register real* out2 = o2;
			register real* w = wintab;
			register real* out1 = o1;
			register real* ts = tsbuf;

			DCT36_MACRO(0);
			DCT36_MACRO(1);
			DCT36_MACRO(2);
			DCT36_MACRO(3);
			DCT36_MACRO(4);
			DCT36_MACRO(5);
			DCT36_MACRO(6);
			DCT36_MACRO(7);
			DCT36_MACRO(8);
		}
	}
}

static void dct12(real* in, real* rawout1, real* rawout2, register real* wi, register real* ts)
{
#define DCT12_PART1                                                                                                    \
	in5 = in[5 * 3];                                                                                                   \
	in5 += (in4 = in[4 * 3]);                                                                                          \
	in4 += (in3 = in[3 * 3]);                                                                                          \
	in3 += (in2 = in[2 * 3]);                                                                                          \
	in2 += (in1 = in[1 * 3]);                                                                                          \
	in1 += (in0 = in[0 * 3]);                                                                                          \
                                                                                                                       \
	in5 += in3;                                                                                                        \
	in3 += in1;                                                                                                        \
                                                                                                                       \
	in2 *= COS6_1;                                                                                                     \
	in3 *= COS6_1;

#define DCT12_PART2                                                                                                    \
	in0 += in4 * COS6_2;                                                                                               \
                                                                                                                       \
	in4 = in0 + in2;                                                                                                   \
	in0 -= in2;                                                                                                        \
                                                                                                                       \
	in1 += in5 * COS6_2;                                                                                               \
                                                                                                                       \
	in5 = (in1 + in3) * tfcos12[0];                                                                                    \
	in1 = (in1 - in3) * tfcos12[2];                                                                                    \
                                                                                                                       \
	in3 = in4 + in5;                                                                                                   \
	in4 -= in5;                                                                                                        \
                                                                                                                       \
	in2 = in0 + in1;                                                                                                   \
	in0 -= in1;

	{
		real           in0, in1, in2, in3, in4, in5;
		register real* out1 = rawout1;
		ts[SBLIMIT * 0] = out1[0];
		ts[SBLIMIT * 1] = out1[1];
		ts[SBLIMIT * 2] = out1[2];
		ts[SBLIMIT * 3] = out1[3];
		ts[SBLIMIT * 4] = out1[4];
		ts[SBLIMIT * 5] = out1[5];

		DCT12_PART1

		{
			real tmp0, tmp1 = (in0 - in4);
			{
				real tmp2 = (in1 - in5) * tfcos12[1];
				tmp0 = tmp1 + tmp2;
				tmp1 -= tmp2;
			}
			ts[(17 - 1) * SBLIMIT] = out1[17 - 1] + tmp0 * wi[11 - 1];
			ts[(12 + 1) * SBLIMIT] = out1[12 + 1] + tmp0 * wi[6 + 1];
			ts[(6 + 1) * SBLIMIT] = out1[6 + 1] + tmp1 * wi[1];
			ts[(11 - 1) * SBLIMIT] = out1[11 - 1] + tmp1 * wi[5 - 1];
		}

		DCT12_PART2

		ts[(17 - 0) * SBLIMIT] = out1[17 - 0] + in2 * wi[11 - 0];
		ts[(12 + 0) * SBLIMIT] = out1[12 + 0] + in2 * wi[6 + 0];
		ts[(12 + 2) * SBLIMIT] = out1[12 + 2] + in3 * wi[6 + 2];
		ts[(17 - 2) * SBLIMIT] = out1[17 - 2] + in3 * wi[11 - 2];

		ts[(6 + 0) * SBLIMIT] = out1[6 + 0] + in0 * wi[0];
		ts[(11 - 0) * SBLIMIT] = out1[11 - 0] + in0 * wi[5 - 0];
		ts[(6 + 2) * SBLIMIT] = out1[6 + 2] + in4 * wi[2];
		ts[(11 - 2) * SBLIMIT] = out1[11 - 2] + in4 * wi[5 - 2];
	}

	in++;

	{
		real           in0, in1, in2, in3, in4, in5;
		register real* out2 = rawout2;

		DCT12_PART1

		{
			real tmp0, tmp1 = (in0 - in4);
			{
				real tmp2 = (in1 - in5) * tfcos12[1];
				tmp0 = tmp1 + tmp2;
				tmp1 -= tmp2;
			}
			out2[5 - 1] = tmp0 * wi[11 - 1];
			out2[0 + 1] = tmp0 * wi[6 + 1];
			ts[(12 + 1) * SBLIMIT] += tmp1 * wi[1];
			ts[(17 - 1) * SBLIMIT] += tmp1 * wi[5 - 1];
		}

		DCT12_PART2

		out2[5 - 0] = in2 * wi[11 - 0];
		out2[0 + 0] = in2 * wi[6 + 0];
		out2[0 + 2] = in3 * wi[6 + 2];
		out2[5 - 2] = in3 * wi[11 - 2];

		ts[(12 + 0) * SBLIMIT] += in0 * wi[0];
		ts[(17 - 0) * SBLIMIT] += in0 * wi[5 - 0];
		ts[(12 + 2) * SBLIMIT] += in4 * wi[2];
		ts[(17 - 2) * SBLIMIT] += in4 * wi[5 - 2];
	}

	in++;

	{
		real           in0, in1, in2, in3, in4, in5;
		register real* out2 = rawout2;
		out2[12] = out2[13] = out2[14] = out2[15] = out2[16] = out2[17] = 0.0;

		DCT12_PART1

		{
			real tmp0, tmp1 = (in0 - in4);
			{
				real tmp2 = (in1 - in5) * tfcos12[1];
				tmp0 = tmp1 + tmp2;
				tmp1 -= tmp2;
			}
			out2[11 - 1] = tmp0 * wi[11 - 1];
			out2[6 + 1] = tmp0 * wi[6 + 1];
			out2[0 + 1] += tmp1 * wi[1];
			out2[5 - 1] += tmp1 * wi[5 - 1];
		}

		DCT12_PART2

		out2[11 - 0] = in2 * wi[11 - 0];
		out2[6 + 0] = in2 * wi[6 + 0];
		out2[6 + 2] = in3 * wi[6 + 2];
		out2[11 - 2] = in3 * wi[11 - 2];

		out2[0 + 0] += in0 * wi[0];
		out2[5 - 0] += in0 * wi[5 - 0];
		out2[0 + 2] += in4 * wi[2];
		out2[5 - 2] += in4 * wi[5 - 2];
	}
}

void MPGAudioDecoder::III_hybrid(real spectralSamples[SBLIMIT][SSLIMIT], real timeSamples[SSLIMIT][SBLIMIT],
                                 int channel, gr_info_s* granuleInfo)
{
	real*          timeOutput = &timeSamples[0][0];
	real *         previousOverlap, *nextOverlap;
	MPG_BLOCK_TYPE blockType;
	int            subband = 0;

	{
		int b = blc[channel];
		previousOverlap = block[b][channel];
		b = -b + 1;
		nextOverlap = block[b][channel];
		blc[channel] = b;
	}

	if (granuleInfo->mixed_block_flag)
	{
		subband = 2;
		dct36(spectralSamples[0], previousOverlap, nextOverlap, win[MPG_BLOCK_TYPE_NORMAL], timeOutput);
		dct36(spectralSamples[1], previousOverlap + 18, nextOverlap + 18, win1[MPG_BLOCK_TYPE_NORMAL], timeOutput + 1);
		previousOverlap += 36;
		nextOverlap += 36;
		timeOutput += 2;
	}

	blockType = granuleInfo->block_type;
	if (blockType == MPG_BLOCK_TYPE_SHORT)
	{
		for (; subband < granuleInfo->maxb; subband += 2, timeOutput += 2, previousOverlap += 36, nextOverlap += 36)
		{
			dct12(spectralSamples[subband], previousOverlap, nextOverlap, win[MPG_BLOCK_TYPE_SHORT], timeOutput);
			dct12(spectralSamples[subband + 1], previousOverlap + 18, nextOverlap + 18, win1[MPG_BLOCK_TYPE_SHORT],
			      timeOutput + 1);
		}
	}
	else
	{
		for (; subband < granuleInfo->maxb; subband += 2, timeOutput += 2, previousOverlap += 36, nextOverlap += 36)
		{
			dct36(spectralSamples[subband], previousOverlap, nextOverlap, win[blockType], timeOutput);
			dct36(spectralSamples[subband + 1], previousOverlap + 18, nextOverlap + 18, win1[blockType],
			      timeOutput + 1);
		}
	}

	for (; subband < SBLIMIT; subband++, timeOutput++)
	{
		int i;
		for (i = 0; i < SSLIMIT; i++, previousOverlap++, nextOverlap++)
		{
			timeOutput[i * SBLIMIT] = *previousOverlap;
			*nextOverlap = 0.0;
		}
	}
}

int MPGAudioDecoder::do_layer3(frame* frameInfo)
{
	int          granule, channel, timeSlot;
	int          scaleFactors[39];
	III_sideinfo sideInfo;
	int          channelCount = frameInfo->stereo;
	int          outputMode = frameInfo->single;
	bool32_t     midSideStereo, intensityStereo;
	int          sampleRateIndex = frameInfo->sampling_frequency;
	int          outputChannels, granuleCount;

	if (channelCount == 1)
	{
		outputChannels = 1;
		outputMode = MPG_OUTPUT_LEFT;
	}
	else if (outputMode >= MPG_OUTPUT_LEFT)
	{
		outputChannels = 1;
	}
	else
	{
		outputChannels = 2;
	}

	midSideStereo = (frameInfo->mode == MPG_MODE_JOINT_STEREO) && (frameInfo->mode_ext & MPG_JOINT_STEREO_MID_SIDE);
	intensityStereo = (frameInfo->mode == MPG_MODE_JOINT_STEREO) && (frameInfo->mode_ext & MPG_JOINT_STEREO_INTENSITY);

	if (frameInfo->lsf)
	{
		granuleCount = 1;
		III_get_side_info_2(&sideInfo, channelCount, midSideStereo, sampleRateIndex, outputMode);
	}
	else
	{
		granuleCount = 2;
		III_get_side_info_1(&sideInfo, channelCount, midSideStereo, sampleRateIndex, outputMode);
	}

	set_pointer(sideInfo.main_data_begin);

	for (granule = 0; granule < granuleCount; granule++)
	{
		{
			struct gr_info_s* granuleInfo = &(sideInfo.ch[0].gr[granule]);
			long              scaleFactorBits;
			if (frameInfo->lsf)
			{
				scaleFactorBits = III_get_scale_factors_2(scaleFactors, granuleInfo, false);
			}
			else
			{
				scaleFactorBits = III_get_scale_factors_1(scaleFactors, granuleInfo);
			}
			if (III_dequantize_sample(hybridIn[0], scaleFactors, granuleInfo, sampleRateIndex, scaleFactorBits))
			{
				return 0;
			}
		}
		if (channelCount == 2)
		{
			struct gr_info_s* granuleInfo = &(sideInfo.ch[1].gr[granule]);
			long              scaleFactorBits;
			if (frameInfo->lsf)
			{
				scaleFactorBits = III_get_scale_factors_2(scaleFactors, granuleInfo, intensityStereo);
			}
			else
			{
				scaleFactorBits = III_get_scale_factors_1(scaleFactors, granuleInfo);
			}
			if (midSideStereo)
			{
				if (III_dequantize_sample_ms(hybridIn, scaleFactors, granuleInfo, sampleRateIndex, scaleFactorBits))
				{
					return 0;
				}
			}
			else
			{
				if (III_dequantize_sample(hybridIn[1], scaleFactors, granuleInfo, sampleRateIndex, scaleFactorBits))
				{
					return 0;
				}
			}

			if (intensityStereo)
			{
				III_i_stereo(hybridIn, scaleFactors, granuleInfo, sampleRateIndex, midSideStereo, frameInfo->lsf);
			}

			if (midSideStereo || intensityStereo || (outputMode == MPG_OUTPUT_DOWNMIX))
			{
				if (granuleInfo->maxb > sideInfo.ch[0].gr[granule].maxb)
				{
					sideInfo.ch[0].gr[granule].maxb = granuleInfo->maxb;
				}
				else
				{
					granuleInfo->maxb = sideInfo.ch[0].gr[granule].maxb;
				}
			}

			switch (outputMode)
			{
			case MPG_OUTPUT_DOWNMIX: {
				register unsigned int i;
				register real *       leftSamples = &hybridIn[0][0][0], *rightSamples = &hybridIn[1][0][0];
				for (i = 0; i < SSLIMIT * granuleInfo->maxb; i++, leftSamples++)
				{
					*leftSamples = (*leftSamples + *rightSamples++);
				}
			}
			break;
			case MPG_OUTPUT_RIGHT: {
				register unsigned int i;
				register real *       leftSamples = &hybridIn[0][0][0], *rightSamples = &hybridIn[1][0][0];
				for (i = 0; i < SSLIMIT * granuleInfo->maxb; i++)
				{
					*leftSamples++ = *rightSamples++;
				}
			}
			break;
			}
		}

		for (channel = 0; channel < outputChannels; channel++)
		{
			struct gr_info_s* granuleInfo = &(sideInfo.ch[channel].gr[granule]);
			III_antialias(hybridIn[channel], granuleInfo);
			III_hybrid(hybridIn[channel], hybridOut[channel], channel, granuleInfo);
		}

		for (timeSlot = 0; timeSlot < SSLIMIT; timeSlot++)
		{
			if (outputMode >= MPG_OUTPUT_LEFT)
			{
				synth_1to1_mono(hybridOut[0][timeSlot], pcm_sample + pcm_point);
				pcm_point += frameInfo->block_size;
			}
			else
			{
				synth_1to1(hybridOut[0][timeSlot], 0, pcm_sample + pcm_point, 2);
				synth_1to1(hybridOut[1][timeSlot], 1, pcm_sample + pcm_point, 2);
				pcm_point += frameInfo->block_size;
			}
		}
	}

	return 0;
}
