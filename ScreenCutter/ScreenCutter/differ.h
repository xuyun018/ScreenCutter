#ifndef DIFFER_H
#define DIFFER_H
//---------------------------------------------------------------------------
#include "xypagebuffer.h"

#include <stdint.h>
//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
typedef uint8_t (*t_diff_block)(const uint8_t *, const uint8_t *);
//---------------------------------------------------------------------------
struct rectangle16
{
	uint16_t left;
	uint16_t top;
	uint16_t right;
	uint16_t bottom;
};

struct differ
{
	struct xypagebuffer pb_blocks[1];

	t_diff_block p_diff_block;

	unsigned int width, height;

	unsigned int bytes_per_row;
	unsigned int block_stride;

	// 完整的 block 横坐标和纵坐标个数
	unsigned int bm;
	unsigned int bn;

	// partial, edge
	unsigned int edge_width;
	unsigned int edge_height;

	unsigned int m;
	unsigned int n;
};
//---------------------------------------------------------------------------
void differ_initialize(struct differ *pdiffer);
void differ_uninitialize(struct differ *pdiffer);

void differ_clear_mask(struct differ *pdiffer);

unsigned int differ_blockheight(void);

unsigned int differ_reset(struct differ *pdiffer,
	struct xypagebuffer *pb_rectangles, 
	unsigned int width, unsigned int height);

unsigned int differ_mark_dirty(struct differ *pdiffer,
	unsigned int left, unsigned int top, unsigned int right, unsigned int bottom);
unsigned int differ_mark_dirty_blocks(struct differ *pdiffer, const uint8_t *psrc,
	const unsigned char *pdst, 
	unsigned int y1, unsigned int y2);
void differ_mark_dirty_blocks(struct differ *pdiffer, const uint8_t *psrc,
	const unsigned char *pdst, unsigned int rowsize,
	const struct rectangle16 *prectangle);
// 纵坐标相反
// 扫描块
void differ_mark_dirty_blocks1(struct differ *pdiffer, const uint8_t *psrc,
	const unsigned char *pdst, unsigned int rowsize,
	const struct rectangle16 *prectangle);
// 扫描线
void differ_mark_dirty_blocks1(struct differ *pdiffer, const uint8_t *psrc,
	const unsigned char *pdst, unsigned int rowsize,
	unsigned char start,
	const struct rectangle16 *prectangle);
unsigned int differ_merge_blocks(struct differ *pdiffer, unsigned char *rectangles, struct rectangle16 *prectangle);

unsigned char differ_start_increment(unsigned char start);

// 块
unsigned int differ_calc_dirty(struct differ *pdiffer, const uint8_t *prev_image, const uint8_t *curr_image,
	unsigned char *rectangles);
// 线, 没有必要, 淘汰
unsigned int differ_calc_dirty(struct differ *pdiffer, const uint8_t *prev_image, const uint8_t *curr_image,
	unsigned char *start, int *rewind,
	unsigned char *rectangles);
//---------------------------------------------------------------------------
#endif
