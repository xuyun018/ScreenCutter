#include "differ.h"

#include "diff_block_c.h"

#include <string.h>
//---------------------------------------------------------------------------
const unsigned int kdiff_BytesPerPixel = 4;
const unsigned int kdiff_BlockSize = 8;
const unsigned int kdiff_BytesPerBlockWidth = kdiff_BytesPerPixel * kdiff_BlockSize;
//---------------------------------------------------------------------------
//
// Check for diffs in upper-left portion of the block. The size of the portion
// to check is specified by the |width| and |height| values.
// Note that if we force the capturer to always return images whose width and
// height are multiples of kBlockSize, then this will never be called.
//
uint8_t diff_partial_block(const uint8_t *row1, const uint8_t *row2,
	unsigned int bytes_per_row,
	unsigned int bytes_per_blockwidth,
	unsigned int height)
{
	unsigned int y;

	for (y = 0; y < height && memcmp(row1, row2, bytes_per_blockwidth) == 0; y++)
	{
		row1 += bytes_per_row;
		row2 += bytes_per_row;
	}

	return(y < height);
}
uint8_t diff_partial_block(const uint8_t *row1, const uint8_t *row2, 
	unsigned int bytes_per_row1, unsigned int bytes_per_row2,
	unsigned int bytes_per_blockwidth,
	unsigned int dy, unsigned int height)
{
	unsigned int y;

	for (y = dy; y < height && memcmp(row1, row2, bytes_per_blockwidth) == 0; y++)
	{
		row1 += bytes_per_row1;
		row2 += bytes_per_row2;
	}

	return(y < height);
}
// 纵坐标相反
uint8_t diff_partial_block1(const uint8_t *row1, const uint8_t *row2,
	unsigned int bytes_per_row1, unsigned int bytes_per_row2,
	unsigned int bytes_per_blockwidth,
	unsigned int dy, unsigned int height)
{
	unsigned int y;

	for (y = dy; y < height && memcmp(row1, row2, bytes_per_blockwidth) == 0; y++)
	{
		row1 += bytes_per_row1;
		row2 -= bytes_per_row2;
	}

	return(y < height);
}
// 上面的比较的是一个矩形的数据, 下面的只比较单行
inline 
uint8_t diff_partial_block(const uint8_t *row1, const uint8_t *row2,
	unsigned int bytes_per_blockwidth)
{
	return(memcmp(row1, row2, bytes_per_blockwidth) != 0);
}

void differ_initialize(struct differ *pdiffer)
{
	xypagebuffer_initialize(pdiffer->pb_blocks, NULL, 0, 0x100);

	pdiffer->width = 0;
	pdiffer->height = 0;

	pdiffer->bytes_per_row = 0;
	pdiffer->m = 0;
	pdiffer->n = 0;

	pdiffer->bm = 0;
	pdiffer->bn = 0;

	// Calc size of partial blocks which may be present on right and bottom edge.
	pdiffer->edge_width = 0;
	pdiffer->edge_height = 0;

	// Offset from the start of one block-row to the next.
	pdiffer->block_stride = 0;

	if (kdiff_BlockSize == 8)
	{
		pdiffer->p_diff_block = diffFullBlock_8_C;
	}
	else if (kdiff_BlockSize == 16)
	{
		pdiffer->p_diff_block = diffFullBlock_16_C;
	}
	else if (kdiff_BlockSize == 32)
	{
		pdiffer->p_diff_block = diffFullBlock_32_C;
	}
}
void differ_uninitialize(struct differ *pdiffer)
{
	xypagebuffer_uninitialize(pdiffer->pb_blocks);
}

void differ_clear_mask(struct differ *pdiffer)
{
	struct xypagebuffer *pb_blocks = pdiffer->pb_blocks;

	if (pb_blocks->buffer1)
	{
		memset(pb_blocks->buffer1, 0, pdiffer->m * pdiffer->n);
	}
}

unsigned int differ_blockheight(void)
{
	return(kdiff_BlockSize);
}

unsigned int differ_reset(struct differ *pdiffer,
	struct xypagebuffer *pb_rectangles, 
	unsigned int width, unsigned int height)
{
	struct rectangle16 *pvr;
	struct xypagebuffer *pb_blocks = pdiffer->pb_blocks;
	unsigned int result = 0;
	unsigned int size;

	pdiffer->width = width;
	pdiffer->height = height;

	pdiffer->bytes_per_row = width * kdiff_BytesPerPixel;
	// Offset from the start of one block-row to the next.
	pdiffer->block_stride = pdiffer->bytes_per_row * kdiff_BlockSize;
	pdiffer->m = (width + kdiff_BlockSize - 1) / kdiff_BlockSize;
	pdiffer->n = (height + kdiff_BlockSize - 1) / kdiff_BlockSize;

	pdiffer->bm = width / kdiff_BlockSize;
	pdiffer->bn = height / kdiff_BlockSize;

	size = sizeof(struct rectangle16) * ((pdiffer->m + 1) * pdiffer->n >> 1);
	// 多一行
	size += width << 2;

	// 没有必要设置
	//xypagebuffer_reset_offset(pb_rectangles);
	if (xypagebuffer_write(pb_rectangles, NULL, size) == size)
	{
		pvr = (struct rectangle16 *)pb_rectangles->buffer1;

		pvr->left = 0;
		pvr->top = 0;
		pvr->right = width;
		pvr->bottom = height;

		result++;
	}

	size = pdiffer->m * pdiffer->n;

	// 没有必要设置
	//xypagebuffer_reset_offset(pb_blocks);
	if (xypagebuffer_write(pb_blocks, NULL, size) == size)
	{
		memset(pb_blocks->buffer1, 0, size);
	}

	// Calc size of partial blocks which may be present on right and bottom edge.
	pdiffer->edge_width = width - (pdiffer->bm * kdiff_BlockSize);
	pdiffer->edge_height = height - (pdiffer->bn * kdiff_BlockSize);

	return(result);
}

uint8_t diff_block(struct differ *pdiffer, const uint8_t *p1, const uint8_t *p2, unsigned int rowsize)
{
	unsigned int j;

	for (j = 0; j < kdiff_BlockSize && pdiffer->p_diff_block(p1, p2) == 0; j++)
	{
		p1 += rowsize;
		p2 += rowsize;
	}
	return(j < kdiff_BlockSize);
}
uint8_t diff_block(struct differ *pdiffer, const uint8_t *p1, const uint8_t *p2, unsigned int rowsize1, unsigned int rowsize2, unsigned int dy)
{
	unsigned int j;

	for (j = dy; j < kdiff_BlockSize && pdiffer->p_diff_block(p1, p2) == 0; j++)
	{
		p1 += rowsize1;
		p2 += rowsize2;
	}
	return(j < kdiff_BlockSize);
}
// 纵坐标相反
uint8_t diff_block1(struct differ *pdiffer, const uint8_t *p1, const uint8_t *p2, unsigned int rowsize1, unsigned int rowsize2, unsigned int dy)
{
	unsigned int j;

	for (j = dy; j < kdiff_BlockSize && pdiffer->p_diff_block(p1, p2) == 0; j++)
	{
		p1 += rowsize1;
		p2 -= rowsize2;
	}
	return(j < kdiff_BlockSize);
}
// 上面的比较的是一个矩形的数据, 下面的只比较单行
inline 
uint8_t diff_block(struct differ *pdiffer, const uint8_t *p1, const uint8_t *p2)
{
	return(pdiffer->p_diff_block(p1, p2) != 0);
}

unsigned int differ_mark_dirty(struct differ *pdiffer,
	unsigned int left, unsigned int top, unsigned int right, unsigned int bottom)
{
	uint8_t *pblock;
	// Offset from the start of one diff_info row to the next.
	const unsigned int stride = pdiffer->m;
	unsigned int x1, y1, x2, y2;
	unsigned int x, y;

	// 不用检测提高速度

	//if (left < right && top < bottom)
	{
		// 因为 left < right 且 top < bottom, 所以必然 x1 < x2, y1 < y2
		x1 = left / kdiff_BlockSize;
		y1 = top / kdiff_BlockSize;
		x2 = (right + kdiff_BlockSize - 1) / kdiff_BlockSize;
		y2 = (bottom + kdiff_BlockSize - 1) / kdiff_BlockSize;

		pblock = pdiffer->pb_blocks->buffer1;
		pblock += y1 * stride;

		while (y1 < y2)
		{
			x = x1;
			while (x < x2)
			{
				pblock[x] = 1;

				x++;
			}

			y1++;

			pblock += stride;
		}
	}

	x2 *= kdiff_BlockSize;

	return(x2);
}
//
// Identify all of the blocks that contain changed pixels.
//
// 比较块
void differ_mark_dirty_blocks(struct differ *pdiffer, const uint8_t *psrc, const uint8_t *pdst)
{
	uint8_t *_pblock;
	uint8_t *pblock;
	const uint8_t *_p0 = psrc;
	const uint8_t *p0;
	const uint8_t *_p1 = pdst;
	const uint8_t *p1;
	const unsigned int bytes_per_row = pdiffer->bytes_per_row;
	const unsigned int block_stride = pdiffer->block_stride;
	const unsigned int bytes_per_blockwidth = pdiffer->edge_width * kdiff_BytesPerPixel;
	// Offset from the start of one diff_info row to the next.
	const unsigned int stride = pdiffer->m;
	unsigned int bm, bn;
	unsigned int i, j;

	bm = pdiffer->bm;
	bn = pdiffer->bn;

	_pblock = pdiffer->pb_blocks->buffer1;

	for (j = 0; j < bn; ++j)
	{
		p0 = _p0;
		p1 = _p1;

		pblock = _pblock;

		for (i = 0; i < bm; ++i)
		{
			// Mark this block as being modified so that it gets
			// incorporated into a dirty rect.
			*pblock++ = diff_block(pdiffer, p0, p1, bytes_per_row);

			p0 += kdiff_BytesPerBlockWidth;
			p1 += kdiff_BytesPerBlockWidth;
		}

		// If there is a partial column at the end, handle it.
		// This condition should rarely, if ever, occur.
		if (pdiffer->edge_width)
		{
			*pblock = diff_partial_block(p0, p1,
				bytes_per_row,
				bytes_per_blockwidth,
				kdiff_BlockSize);
		}

		// Update pointers for next row.
		_p0 += block_stride;
		_p1 += block_stride;

		_pblock += stride;
	}

	// If the screen height is not a multiple of the block size, then this
	// handles the last partial row. This situation is far more common than
	// the 'partial column' case.
	if (pdiffer->edge_height)
	{
		p0 = _p0;
		p1 = _p1;

		pblock = _pblock;

		for (i = 0; i < bm; ++i)
		{
			*pblock++ = diff_partial_block(p0, p1,
				bytes_per_row,
				kdiff_BytesPerBlockWidth,
				pdiffer->edge_height);

			p0 += kdiff_BytesPerBlockWidth;
			p1 += kdiff_BytesPerBlockWidth;
		}

		if (pdiffer->edge_width)
		{
			*pblock = diff_partial_block(p0, p1,
				bytes_per_row,
				bytes_per_blockwidth,
				pdiffer->edge_height);
		}
	}
}
// 比较线
void differ_mark_dirty_blocks(struct differ *pdiffer, const uint8_t *psrc, const uint8_t *pdst, unsigned char start)
{
	uint8_t *_pblock;
	uint8_t *pblock;
	const uint8_t *_p0 = psrc;
	const uint8_t *p0;
	const uint8_t *_p1 = pdst;
	const uint8_t *p1;
	const unsigned int bytes_per_row = pdiffer->bytes_per_row;
	const unsigned int block_stride = pdiffer->block_stride;
	const unsigned int bytes_per_blockwidth = pdiffer->edge_width * kdiff_BytesPerPixel;
	// Offset from the start of one diff_info row to the next.
	const unsigned int stride = pdiffer->m;
	unsigned int bm, bn;
	unsigned int i, j;

	if (start)
	{
		i = bytes_per_row * start;
		_p0 += i;
		_p1 += i;
	}

	bm = pdiffer->bm;
	bn = pdiffer->bn;

	_pblock = pdiffer->pb_blocks->buffer1;

	for (j = 0; j < bn; ++j)
	{
		p0 = _p0;
		p1 = _p1;

		pblock = _pblock;

		for (i = 0; i < bm; ++i)
		{
			// Mark this block as being modified so that it gets
			// incorporated into a dirty rect.
			*pblock++ = diff_block(pdiffer, p0, p1);

			p0 += kdiff_BytesPerBlockWidth;
			p1 += kdiff_BytesPerBlockWidth;
		}

		// If there is a partial column at the end, handle it.
		// This condition should rarely, if ever, occur.
		if (pdiffer->edge_width)
		{
			*pblock = diff_partial_block(p0, p1,
				bytes_per_blockwidth);
		}

		// Update pointers for next row.
		_p0 += block_stride;
		_p1 += block_stride;

		_pblock += stride;
	}

	// If the screen height is not a multiple of the block size, then this
	// handles the last partial row. This situation is far more common than
	// the 'partial column' case.
	//if (pdiffer->edge_height && pdiffer->edge_height > start)
	if (pdiffer->edge_height > start)
	{
		p0 = _p0;
		p1 = _p1;

		pblock = _pblock;

		for (i = 0; i < bm; ++i)
		{
			*pblock++ = diff_partial_block(p0, p1,
				kdiff_BytesPerBlockWidth);

			p0 += kdiff_BytesPerBlockWidth;
			p1 += kdiff_BytesPerBlockWidth;
		}

		if (pdiffer->edge_width)
		{
			*pblock = diff_partial_block(p0, p1,
				bytes_per_blockwidth);
		}
	}
}
//
// Identify the blocks that contain changed pixels.
//
// 宽相等, 返回差异块数值
unsigned int differ_mark_dirty_blocks(struct differ *pdiffer, const uint8_t *psrc,
	const unsigned char *pdst, 
	unsigned int y1, unsigned int y2)
{
	// Offset from the start of one diff_info row to the next.
	uint8_t *_pblock;
	uint8_t *pblock;
	const uint8_t *_p0 = psrc;
	const uint8_t *p0;
	const uint8_t *_p1 = pdst;
	const uint8_t *p1;
	const unsigned int bytes_per_row = pdiffer->bytes_per_row;
	const unsigned int block_stride = pdiffer->block_stride;
	// Offset from the start of one diff_info row to the next.
	const unsigned int stride = pdiffer->m;
	unsigned int bm, bn;
	unsigned int m;
	unsigned int i, j;
	unsigned int k;
	unsigned int y;
	unsigned int dy;
	unsigned int h;
	unsigned int ew;
	unsigned int result = 0;

	ew = pdiffer->edge_width;

	bm = pdiffer->bm;
	bn = pdiffer->bn;

	m = pdiffer->m;

	y = y1 / kdiff_BlockSize;
	j = y2 / kdiff_BlockSize;

	bn = j < bn ? j : bn;

	ew *= kdiff_BytesPerPixel;

	dy = 0;
	if ((k = y * kdiff_BlockSize) < y1)
	{
		dy = y1 - k;
	}

	h = 0;
	if ((k = bn * kdiff_BlockSize) < y2)
	{
		h = y2 - k;
	}

	_pblock = pdiffer->pb_blocks->buffer1;
	_pblock += stride * y;
	//_pblock += 0;

	_p0 += bytes_per_row * y1;
	//_p0 += kdiff_BytesPerPixel * 0;

	for (j = y; j < bn; ++j)
	{
		p0 = _p0;
		p1 = _p1;

		pblock = _pblock;

		for (i = 0; i < bm; ++i)
		{
			// Mark this block as being modified so that it gets
			// incorporated into a dirty rect.
			*pblock++ |= diff_block(pdiffer, p0, p1, bytes_per_row, bytes_per_row, dy);

			if (*(pblock - 1))
			{
				result++;
			}

			p0 += kdiff_BytesPerBlockWidth;
			p1 += kdiff_BytesPerBlockWidth;
		}

		if (ew)
		{
			*pblock |= diff_partial_block(p0, p1,
				bytes_per_row, bytes_per_row,
				ew,
				dy, kdiff_BlockSize);

			if (*pblock)
			{
				result++;
			}
		}

		if (dy)
		{
			_p0 -= bytes_per_row * dy;
			_p1 -= bytes_per_row * dy;

			dy = 0;
		}

		// Update pointers for next row.
		_p0 += block_stride;
		_p1 += block_stride;

		_pblock += stride;
	}

	// If the screen height is not a multiple of the block size, then this
	// handles the last partial row. This situation is far more common than
	// the 'partial column' case.
	if (h)
	{
		p0 = _p0;
		p1 = _p1;

		pblock = _pblock;

		for (i = 0; i < bm; ++i)
		{
			*pblock++ |= diff_partial_block(p0, p1,
				bytes_per_row, bytes_per_row,
				kdiff_BytesPerBlockWidth,
				dy, h);

			if (*(pblock - 1))
			{
				result++;
			}

			p0 += kdiff_BytesPerBlockWidth;
			p1 += kdiff_BytesPerBlockWidth;
		}

		if (ew)
		{
			*pblock |= diff_partial_block(p0, p1,
				bytes_per_row, bytes_per_row,
				ew,
				dy, h);

			if (*pblock)
			{
				result++;
			}
		}
	}
	return(result);
}
//
// Identify the blocks that contain changed pixels.
//
void differ_mark_dirty_blocks(struct differ *pdiffer, const uint8_t *psrc, 
	const unsigned char *pdst, unsigned int rowsize,
	const struct rectangle16 *prectangle)
{
	// Offset from the start of one diff_info row to the next.
	uint8_t *_pblock;
	uint8_t *pblock;
	const uint8_t *_p0 = psrc;
	const uint8_t *p0;
	const uint8_t *_p1 = pdst;
	const uint8_t *p1;
	const unsigned int bytes_per_row = pdiffer->bytes_per_row;
	const unsigned int block_stride0 = pdiffer->block_stride;
	const unsigned int block_stride1 = rowsize * kdiff_BlockSize;
	// Offset from the start of one diff_info row to the next.
	const unsigned int stride = pdiffer->m;
	unsigned int bytes_per_blockwidth0;
	unsigned int bytes_per_blockwidth1;
	unsigned int bm, bn;
	unsigned int i, j;
	unsigned int k;
	unsigned int x, y;
	unsigned int dy;
	unsigned int h;

	bm = pdiffer->bm;
	bn = pdiffer->bn;

	x = prectangle->left / kdiff_BlockSize;
	y = prectangle->top / kdiff_BlockSize;
	i = prectangle->right / kdiff_BlockSize;
	j = prectangle->bottom / kdiff_BlockSize;

	bm = i < bm ? i : bm;
	bn = j < bn ? j : bn;

	bytes_per_blockwidth0 = 0;
	if ((k = x * kdiff_BlockSize) < prectangle->left)
	{
		bytes_per_blockwidth0 = kdiff_BlockSize + k - prectangle->left;
		bytes_per_blockwidth0 *= kdiff_BytesPerPixel;
	}
	dy = 0;
	if ((k = y * kdiff_BlockSize) < prectangle->top)
	{
		dy = prectangle->top - k;
	}

	bytes_per_blockwidth1 = 0;
	if ((k = bm * kdiff_BlockSize) < prectangle->right)
	{
		bytes_per_blockwidth1 = prectangle->right - k;
		bytes_per_blockwidth1 *= kdiff_BytesPerPixel;

		// 第二个逻辑也需要, 否则当 bytes_per_blockwidth0 == 0 的时候将得到错误的结果
		if (x == i && bytes_per_blockwidth0 + bytes_per_blockwidth1 > kdiff_BytesPerBlockWidth)
		{
			bytes_per_blockwidth0 = bytes_per_blockwidth0 + bytes_per_blockwidth1 - kdiff_BytesPerBlockWidth;
			bytes_per_blockwidth1 = 0;
		}
	}
	h = 0;
	if ((k = bn * kdiff_BlockSize) < prectangle->bottom)
	{
		h = prectangle->bottom - k;
	}

	_pblock = pdiffer->pb_blocks->buffer1;
	_pblock += stride * y;
	_pblock += x;

	_p0 += bytes_per_row * prectangle->top;
	_p0 += kdiff_BytesPerPixel * prectangle->left;

	for (j = y; j < bn; ++j)
	{
		p0 = _p0;
		p1 = _p1;

		pblock = _pblock;

		if (bytes_per_blockwidth0)
		{
			*pblock++ |= diff_partial_block(p0, p1,
				bytes_per_row, rowsize,
				bytes_per_blockwidth0,
				dy, kdiff_BlockSize);

			p0 += bytes_per_blockwidth0;
			p1 += bytes_per_blockwidth0;
		}

		for (i = x + (bytes_per_blockwidth0 != 0); i < bm; ++i)
		{
			// Mark this block as being modified so that it gets
			// incorporated into a dirty rect.
			*pblock++ |= diff_block(pdiffer, p0, p1, bytes_per_row, rowsize, dy);

			p0 += kdiff_BytesPerBlockWidth;
			p1 += kdiff_BytesPerBlockWidth;
		}

		if (bytes_per_blockwidth1)
		{
			*pblock |= diff_partial_block(p0, p1,
				bytes_per_row, rowsize, 
				bytes_per_blockwidth1,
				dy, kdiff_BlockSize);
		}

		if (dy)
		{
			_p0 -= bytes_per_row * dy;
			_p1 -= rowsize * dy;

			dy = 0;
		}

		// Update pointers for next row.
		_p0 += block_stride0;
		_p1 += block_stride1;

		_pblock += stride;
	}

	// If the screen height is not a multiple of the block size, then this
	// handles the last partial row. This situation is far more common than
	// the 'partial column' case.
	if (h)
	{
		p0 = _p0;
		p1 = _p1;

		pblock = _pblock;

		if (bytes_per_blockwidth0)
		{
			*pblock++ |= diff_partial_block(p0, p1,
				bytes_per_row, rowsize,
				bytes_per_blockwidth0,
				dy, h);

			p0 += bytes_per_blockwidth0;
			p1 += bytes_per_blockwidth0;
		}

		for (i = x + (bytes_per_blockwidth0 != 0); i < bm; ++i)
		{
			*pblock++ |= diff_partial_block(p0, p1,
				bytes_per_row, rowsize,
				kdiff_BytesPerBlockWidth, 
				dy, h);

			p0 += kdiff_BytesPerBlockWidth;
			p1 += kdiff_BytesPerBlockWidth;
		}

		if (bytes_per_blockwidth1)
		{
			*pblock |= diff_partial_block(p0, p1,
				bytes_per_row, rowsize,
				bytes_per_blockwidth1,
				dy, h);
		}
	}
}
//
// Identify the blocks that contain changed pixels.
//
// 纵坐标相反
// 比较块
// 比较线的复杂, 不想写了
void differ_mark_dirty_blocks1(struct differ *pdiffer, const uint8_t *psrc,
	const unsigned char *pdst, unsigned int rowsize,
	const struct rectangle16 *prectangle)
{
	// Offset from the start of one diff_info row to the next.
	uint8_t *_pblock;
	uint8_t *pblock;
	const uint8_t *_p0 = psrc;
	const uint8_t *p0;
	const uint8_t *_p1 = pdst;
	const uint8_t *p1;
	const unsigned int bytes_per_row = pdiffer->bytes_per_row;
	const unsigned int block_stride0 = pdiffer->block_stride;
	const unsigned int block_stride1 = rowsize * kdiff_BlockSize;
	// Offset from the start of one diff_info row to the next.
	const unsigned int stride = pdiffer->m;
	unsigned int bytes_per_blockwidth0;
	unsigned int bytes_per_blockwidth1;
	unsigned int height;
	unsigned int bm, bn;
	unsigned int i, j;
	unsigned int k;
	unsigned int x, y;
	unsigned int dy;

	bm = pdiffer->bm;
	bn = pdiffer->bn;

	x = prectangle->left / kdiff_BlockSize;
	y = prectangle->top / kdiff_BlockSize;
	i = prectangle->right / kdiff_BlockSize;
	j = prectangle->bottom / kdiff_BlockSize;

	bm = i < bm ? i : bm;
	bn = j < bn ? j : bn;

	bytes_per_blockwidth0 = 0;
	if ((k = x * kdiff_BlockSize) < prectangle->left)
	{
		bytes_per_blockwidth0 = kdiff_BlockSize + k - prectangle->left;
		bytes_per_blockwidth0 *= kdiff_BytesPerPixel;
	}
	dy = 0;
	if ((k = y * kdiff_BlockSize) < prectangle->top)
	{
		dy = prectangle->top - k;
	}

	bytes_per_blockwidth1 = 0;
	if ((k = bm * kdiff_BlockSize) < prectangle->right)
	{
		bytes_per_blockwidth1 = prectangle->right - k;
		bytes_per_blockwidth1 *= kdiff_BytesPerPixel;

		// 第二个逻辑也需要, 否则当 bytes_per_blockwidth0 == 0 的时候将得到错误的结果
		if (x == i && bytes_per_blockwidth0 + bytes_per_blockwidth1 > kdiff_BytesPerBlockWidth)
		{
			bytes_per_blockwidth0 = bytes_per_blockwidth0 + bytes_per_blockwidth1 - kdiff_BytesPerBlockWidth;
			bytes_per_blockwidth1 = 0;
		}
	}
	height = 0;
	if ((k = bn * kdiff_BlockSize) < prectangle->bottom)
	{
		height = prectangle->bottom - k;
	}

	_pblock = pdiffer->pb_blocks->buffer1;
	_pblock += stride * y;
	_pblock += x;

	_p0 += bytes_per_row * prectangle->top;
	_p0 += kdiff_BytesPerPixel * prectangle->left;

	_p1 += rowsize * (prectangle->bottom - prectangle->top - 1);

	for (j = y; j < bn; ++j)
	{
		p0 = _p0;
		p1 = _p1;

		pblock = _pblock;

		if (bytes_per_blockwidth0)
		{
			*pblock++ |= diff_partial_block1(p0, p1,
				bytes_per_row, rowsize,
				bytes_per_blockwidth0,
				dy, kdiff_BlockSize);

			p0 += bytes_per_blockwidth0;
			p1 += bytes_per_blockwidth0;
		}

		for (i = x + (bytes_per_blockwidth0 != 0); i < bm; ++i)
		{
			// Mark this block as being modified so that it gets
			// incorporated into a dirty rect.
			*pblock++ |= diff_block1(pdiffer, p0, p1, bytes_per_row, rowsize, dy);

			p0 += kdiff_BytesPerBlockWidth;
			p1 += kdiff_BytesPerBlockWidth;
		}

		if (bytes_per_blockwidth1)
		{
			*pblock |= diff_partial_block1(p0, p1,
				bytes_per_row, rowsize,
				bytes_per_blockwidth1,
				dy, kdiff_BlockSize);
		}

		if (dy)
		{
			_p0 -= bytes_per_row * dy;
			_p1 += rowsize * dy;

			dy = 0;
		}

		// Update pointers for next row.
		_p0 += block_stride0;
		_p1 -= block_stride1;

		_pblock += stride;
	}

	// If the screen height is not a multiple of the block size, then this
	// handles the last partial row. This situation is far more common than
	// the 'partial column' case.
	if (height)
	{
		p0 = _p0;
		p1 = _p1;

		pblock = _pblock;

		if (bytes_per_blockwidth0)
		{
			*pblock++ |= diff_partial_block1(p0, p1,
				bytes_per_row, rowsize,
				bytes_per_blockwidth0,
				dy, height);

			p0 += bytes_per_blockwidth0;
			p1 += bytes_per_blockwidth0;
		}

		for (i = x + (bytes_per_blockwidth0 != 0); i < bm; ++i)
		{
			*pblock++ |= diff_partial_block1(p0, p1,
				bytes_per_row, rowsize,
				kdiff_BytesPerBlockWidth,
				dy, height);

			p0 += kdiff_BytesPerBlockWidth;
			p1 += kdiff_BytesPerBlockWidth;
		}

		if (bytes_per_blockwidth1)
		{
			*pblock |= diff_partial_block1(p0, p1,
				bytes_per_row, rowsize,
				bytes_per_blockwidth1,
				dy, height);
		}
	}
}
// 比较线
void differ_mark_dirty_blocks1(struct differ *pdiffer, const uint8_t *psrc,
	const unsigned char *pdst, unsigned int rowsize,
	unsigned char start, 
	const struct rectangle16 *prectangle)
{
	// Offset from the start of one diff_info row to the next.
	uint8_t *_pblock;
	uint8_t *pblock;
	const uint8_t *_p0 = psrc;
	const uint8_t *p0;
	const uint8_t *_p1 = pdst;
	const uint8_t *p1;
	const unsigned int bytes_per_row = pdiffer->bytes_per_row;
	const unsigned int block_stride0 = pdiffer->block_stride;
	const unsigned int block_stride1 = rowsize * kdiff_BlockSize;
	// Offset from the start of one diff_info row to the next.
	const unsigned int stride = pdiffer->m;
	unsigned int bytes_per_blockwidth0;
	unsigned int bytes_per_blockwidth1;
	unsigned int height;
	unsigned int bm, bn;
	unsigned int i, j;
	unsigned int k;
	unsigned int x, y;
	unsigned int dy;
	// 扫描线需要用到
	unsigned int top;

	bm = pdiffer->bm;
	bn = pdiffer->bn;

	x = prectangle->left / kdiff_BlockSize;
	y = prectangle->top / kdiff_BlockSize;
	i = prectangle->right / kdiff_BlockSize;
	j = prectangle->bottom / kdiff_BlockSize;

	bm = i < bm ? i : bm;
	bn = j < bn ? j : bn;

	bytes_per_blockwidth0 = 0;
	if ((k = x * kdiff_BlockSize) < prectangle->left)
	{
		bytes_per_blockwidth0 = kdiff_BlockSize + k - prectangle->left;
		bytes_per_blockwidth0 *= kdiff_BytesPerPixel;
	}
	dy = 0;
	if ((k = y * kdiff_BlockSize) < prectangle->top)
	{
		dy = prectangle->top - k;
	}
	// 处理线
	top = k + start;

	bytes_per_blockwidth1 = 0;
	if ((k = bm * kdiff_BlockSize) < prectangle->right)
	{
		bytes_per_blockwidth1 = prectangle->right - k;
		bytes_per_blockwidth1 *= kdiff_BytesPerPixel;

		// 第二个逻辑也需要, 否则当 bytes_per_blockwidth0 == 0 的时候将得到错误的结果
		if (x == i && bytes_per_blockwidth0 + bytes_per_blockwidth1 > kdiff_BytesPerBlockWidth)
		{
			bytes_per_blockwidth0 = bytes_per_blockwidth0 + bytes_per_blockwidth1 - kdiff_BytesPerBlockWidth;
			bytes_per_blockwidth1 = 0;
		}
	}
	height = 0;
	if ((k = bn * kdiff_BlockSize) < prectangle->bottom)
	{
		height = prectangle->bottom - k;
	}

	if (dy > start)
	{
		y++;

		top += kdiff_BlockSize;
	}

	if (top < prectangle->bottom)
	{
		_pblock = pdiffer->pb_blocks->buffer1;
		_pblock += stride * y;
		_pblock += x;

		_p0 += bytes_per_row * top;
		_p0 += kdiff_BytesPerPixel * prectangle->left;

		_p1 += rowsize * (prectangle->bottom - top - 1);

		for (j = y; j < bn; ++j)
		{
			p0 = _p0;
			p1 = _p1;

			pblock = _pblock;

			if (bytes_per_blockwidth0)
			{
				*pblock++ |= diff_partial_block(p0, p1,
					bytes_per_blockwidth0);

				p0 += bytes_per_blockwidth0;
				p1 += bytes_per_blockwidth0;
			}

			for (i = x + (bytes_per_blockwidth0 != 0); i < bm; ++i)
			{
				// Mark this block as being modified so that it gets
				// incorporated into a dirty rect.
				*pblock++ |= diff_block(pdiffer, p0, p1);

				p0 += kdiff_BytesPerBlockWidth;
				p1 += kdiff_BytesPerBlockWidth;
			}

			if (bytes_per_blockwidth1)
			{
				*pblock |= diff_partial_block(p0, p1,
					bytes_per_blockwidth1);
			}

			// 因为只扫一条线, 所以这里没有必要了
			if (0 && dy)
			{
				_p0 -= bytes_per_row * dy;
				_p1 += rowsize * dy;

				dy = 0;
			}

			// Update pointers for next row.
			_p0 += block_stride0;
			_p1 -= block_stride1;

			_pblock += stride;
		}

		// If the screen height is not a multiple of the block size, then this
		// handles the last partial row. This situation is far more common than
		// the 'partial column' case.
		//if (height && height > start)
		if (height > start)
		{
			p0 = _p0;
			p1 = _p1;

			pblock = _pblock;

			if (bytes_per_blockwidth0)
			{
				*pblock++ |= diff_partial_block(p0, p1,
					bytes_per_blockwidth0);

				p0 += bytes_per_blockwidth0;
				p1 += bytes_per_blockwidth0;
			}

			for (i = x + (bytes_per_blockwidth0 != 0); i < bm; ++i)
			{
				*pblock++ |= diff_partial_block(p0, p1,
					kdiff_BytesPerBlockWidth);

				p0 += kdiff_BytesPerBlockWidth;
				p1 += kdiff_BytesPerBlockWidth;
			}

			if (bytes_per_blockwidth1)
			{
				*pblock |= diff_partial_block(p0, p1,
					bytes_per_blockwidth1);
			}
		}
	}
}

//
// After the dirty blocks have been identified, this routine merges adjacent
// blocks into a region.
// The goal is to minimize the region that covers the dirty blocks.
// 参数 prectangle 是改变的矩形范围
unsigned int differ_merge_blocks(struct differ *pdiffer, unsigned char *rectangles, struct rectangle16 *prectangle)
{
	struct xypagebuffer *pb_blocks = pdiffer->pb_blocks;
	struct rectangle16 *prectangle0;
	struct rectangle16 *prectangle1;
	uint8_t *_p0;
	uint8_t *p0;
	uint8_t *_p1;
	uint8_t *p1;
	const unsigned int stride = pdiffer->m;
	unsigned int m, n;
	unsigned int i, j;
	unsigned int k;
	unsigned int x, y;
	unsigned int right, bottom;
	unsigned int width, height;
	int flag;

	prectangle0 = (struct rectangle16 *)rectangles;
	prectangle1 = prectangle0;

	width = pdiffer->width;
	height = pdiffer->height;

	m = pdiffer->m;
	n = pdiffer->n;

	x = 0;
	y = 0;

	if (prectangle)
	{
		x = prectangle->left / kdiff_BlockSize;
		y = prectangle->top / kdiff_BlockSize;
		i = (prectangle->right + kdiff_BlockSize - 1) / kdiff_BlockSize;
		j = (prectangle->bottom + kdiff_BlockSize - 1) / kdiff_BlockSize;

		m = i < m ? i : m;
		n = j < n ? j : n;
	}

	_p0 = (uint8_t *)pb_blocks->buffer1;
	_p0 += stride * y;
	_p0 += x;

	for (j = y; j < n; ++j)
	{
		p0 = _p0;

		for (i = x; i < m; ++i)
		{
			// We've found a modified block. Look at blocks to the right and
			// below to group this block with as many others as we can.
			if (*p0)
			{
				// bottom
				_p1 = p0;

				// Width and height of the rectangle in blocks.
				right = i;
				bottom = j + 1;

				// Group with blocks to the right.
				// We can keep looking until we find an unchanged block because
				// we have a boundary block which is never marked as having
				// diffs.

				// 横向找连续的点
				do
				{
					// 下一个(并恢复为 0)
					*p0++ = 0;

					++right;
				} while (right < m && *p0);
				// 原来的设计边界永远是 0, 不需要判断边界, 修改后需要

				// 倒退回一个位置, 因为逻辑外会 + 1
				p0--;

				// Group with blocks below.
				// The entire width of blocks that we matched above much match
				// for each row that we add.

				flag = 1;
				while (flag && bottom < n)
				{
					flag = 1;
					// bottom
					_p1 += stride;
					// right
					p1 = _p1;

					for (k = i; k < right; ++k)
					{
						// 这里只能比较, 不能设置为 0
						if (*p1++ == 0)
						{
							flag = 0;

							break;
						}
					}

					if (flag)
					{
						++bottom;

						// We need to go back and erase the diff markers so
						// that we don't try to add these blocks a second time.
						p1 = _p1;

						for (k = i; k < right; ++k)
						{
							*p1++ = 0;
						}
					}
				}
				// 原来的设计边界永远是 0, 不需要判断边界, 修改后需要

				prectangle1->left = i * kdiff_BlockSize;
				prectangle1->top = j * kdiff_BlockSize;
				prectangle1->right = right * kdiff_BlockSize;
				prectangle1->bottom = bottom * kdiff_BlockSize;

				prectangle1->right = prectangle1->right < width ? prectangle1->right : width;
				prectangle1->bottom = prectangle1->bottom < height ? prectangle1->bottom : height;

				if (prectangle1->left < prectangle1->right && prectangle1->top < prectangle1->bottom)
				{
					prectangle1++;
				}

				i = right - 1;
			}

			// Increment to next block in this row.
			++p0;
		}

		// Go to start of next row.
		_p0 += stride;
	}

	return(prectangle1 - prectangle0);
}

unsigned char differ_start_increment(unsigned char start)
{
	start += 3;
	start &= kdiff_BlockSize - 1;

	return(start);
}

unsigned int differ_calc_dirty(struct differ *pdiffer, const uint8_t *prev_image, const uint8_t *curr_image,
	unsigned char *rectangles)
{
	// Identify all the blocks that contain changed pixels.
	differ_mark_dirty_blocks(pdiffer, prev_image, curr_image);

	//
	// Now that we've identified the blocks that have changed, merge adjacent
	// blocks to minimize the number of rects that we return.
	//
	return(differ_merge_blocks(pdiffer, rectangles, NULL));
}
// 线, 没有必要, 淘汰
unsigned int differ_calc_dirty(struct differ *pdiffer, const uint8_t *prev_image, const uint8_t *curr_image,
	unsigned char *start, int *rewind, 
	unsigned char *rectangles)
{
	// Identify all the blocks that contain changed pixels.
	differ_mark_dirty_blocks(pdiffer, prev_image, curr_image, *start);

	*rewind = *start;
	*start = differ_start_increment(*start);
	*rewind = *start < *rewind;

	//
	// Now that we've identified the blocks that have changed, merge adjacent
	// blocks to minimize the number of rects that we return.
	//
	return(differ_merge_blocks(pdiffer, rectangles, NULL));
}
//---------------------------------------------------------------------------