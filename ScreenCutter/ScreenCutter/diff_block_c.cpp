#include "diff_block_c.h"

#include <string.h>
//---------------------------------------------------------------------------
uint8_t diffFullBlock_32_C(const uint8_t *image1, const uint8_t *image2)
{
	const unsigned int kBlockSize = 32;
	unsigned int blocksize;

	blocksize = kBlockSize << 2;

	return(memcmp(image1, image2, blocksize) != 0);
}

uint8_t diffFullBlock_16_C(const uint8_t *image1, const uint8_t *image2)
{
	const unsigned int kBlockSize = 16;
	unsigned int blocksize;

	blocksize = kBlockSize << 2;

	return(memcmp(image1, image2, blocksize) != 0);
}

uint8_t diffFullBlock_8_C(const uint8_t *image1, const uint8_t *image2)
{
	const unsigned int kBlockSize = 8;
	unsigned int blocksize;

	blocksize = kBlockSize << 2;

	return(memcmp(image1, image2, blocksize) != 0);
}
//---------------------------------------------------------------------------