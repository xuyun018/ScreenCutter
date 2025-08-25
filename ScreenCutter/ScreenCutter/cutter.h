//---------------------------------------------------------------------------
// 
//---------------------------------------------------------------------------
#ifndef _CUTTER_H
#define _CUTTER_H
//---------------------------------------------------------------------------
#include <Windows.h>
#include <stdint.h>
//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
struct bitmap_info_header
{
	uint32_t size;
	int32_t width;
	int32_t height;
	uint16_t planes;
	uint16_t bitcount;
	uint32_t compression;
	uint32_t image_size;
	int32_t x_pels_per_meter;
	int32_t y_pels_per_meter;
	uint32_t clr_used;
	uint32_t clr_important;
};

struct bitmap
{
	const unsigned char *bits;
	unsigned int stride;
	unsigned int width, height;
};
//---------------------------------------------------------------------------
inline int valid_rectangle(int *left, int *top, int *right, int *bottom, unsigned int width, unsigned int height)
{
	if (*left < 0)
	{
		*left = 0;
	}
	else if (*left > width)
	{
		*left = width;
	}
	if (*top < 0)
	{
		*top = 0;
	}
	else if (*top > height)
	{

		*top = height;
	}
	if (*right < 0)
	{
		*right = 0;
	}
	else if (*right > width)
	{
		*right = width;
	}
	if (*bottom < 0)
	{
		*bottom = 0;
	}
	else if (*bottom > height)
	{

		*bottom = height;
	}
	return(*left < *right && *top < *bottom);
}

HBITMAP bitmap_create(void **pbits, unsigned int *rowsize, unsigned int width, unsigned int height,
	uint8_t bitcount,
	HDC hdc);
void bitmap_delete(HBITMAP *phbmp, void **pbits);

unsigned int draw_rectangle(int left, int top, int right, int bottom,
	unsigned int width, unsigned int height,
	HDC hdc);

unsigned int fill_rect(void *bits, unsigned int rowsize, unsigned int width, unsigned int height,
	int x, int y, unsigned int cx, unsigned int cy,
	uint8_t _r, uint8_t _g, uint8_t _b);
//---------------------------------------------------------------------------
#endif