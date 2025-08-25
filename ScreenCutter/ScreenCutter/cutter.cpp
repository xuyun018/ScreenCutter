#include "cutter.h"
//---------------------------------------------------------------------------
HBITMAP bitmap_create(void **pbits, unsigned int *rowsize, unsigned int width, unsigned int height,
	uint8_t bitcount,
	HDC hdc)
{
	BITMAPINFO pbi[1];
	BITMAPINFOHEADER *pbih;
	HBITMAP hbmp;

	pbih = &pbi->bmiHeader;
	pbih->biSize = sizeof(BITMAPINFOHEADER);
	pbih->biWidth = width;
	pbih->biHeight = height;
	pbih->biPlanes = 1;
	pbih->biBitCount = bitcount;
	pbih->biCompression = BI_RGB;
	pbih->biXPelsPerMeter = 0;
	pbih->biYPelsPerMeter = 0;
	pbih->biClrUsed = 0;
	pbih->biClrImportant = 0;
	pbih->biSizeImage = ((width * bitcount + 31) & ~31) >> 3;
	if (rowsize)
	{
		*rowsize = pbih->biSizeImage;
	}
	pbih->biSizeImage *= height;

	hbmp = CreateDIBSection(hdc, pbi, DIB_RGB_COLORS, pbits, NULL, NULL);

	return(hbmp);
}
void bitmap_delete(HBITMAP *phbmp, void **pbits)
{
	if (*phbmp)
	{
		DeleteObject(*phbmp);
		*phbmp = NULL;
	}
	if (pbits)
	{
		*pbits = NULL;
	}
}

unsigned int draw_rectangle(int left, int top, int right, int bottom,
	unsigned int width, unsigned int height,
	HDC hdc)
{
	int _left, _top, _right, _bottom;
	unsigned int result = 0;

	_left = left;
	_top = top;
	_right = right;
	_bottom = bottom;

	if (valid_rectangle(&_left, &_top, &_right, &_bottom, width, height))
	{
		if (left >= 0 && _top < _bottom)
		{
			MoveToEx(hdc, left, _top, NULL);
			LineTo(hdc, left, _bottom);

			result += _bottom - _top;
		}
		if (top >= 0 && _left + 1 < _right)
		{
			MoveToEx(hdc, _left + (left == _left), top, NULL);
			LineTo(hdc, _right - 1, top);

			result += _right - _left - 1;
		}
		if (left + 1 != right && right < width && _top < _bottom)
		{
			MoveToEx(hdc, right - 1, _top, NULL);
			LineTo(hdc, right - 1, _bottom);

			result += _bottom - _top;
		}
		if (top + 1 != bottom && bottom < height && _left + 1 < _right)
		{
			MoveToEx(hdc, _left + (left == _left), bottom - 1, NULL);
			LineTo(hdc, _right - 1, bottom - 1);

			result += _right - _left - 1;
		}
	}

	return(result);
}

unsigned int fill_rect(void *bits, unsigned int rowsize, unsigned int width, unsigned int height,
	int x, int y, unsigned int cx, unsigned int cy,
	uint8_t _r, uint8_t _g, uint8_t _b)
{
	// 指向索引的指针
	unsigned char *p;
	unsigned char *_p;
	unsigned int _cx;
	unsigned int i;
	unsigned int j;
	unsigned int k = 0;

	_cx = cx;

	if (x < 0)
	{
		i = -x;
		if (i < cx)
		{
			cx -= i;
		}
		else
		{
			cx = 0;
		}
		x = 0;
	}
	else if (x > width)
	{
		x = width;
		cx = 0;
	}
	if (y < 0)
	{
		j = -y;
		if (j < cy)
		{
			cy -= j;
		}
		else
		{
			cy = 0;
		}
		y = 0;
	}
	else if (y > height)
	{
		y = height;
		cy = 0;
	}

	if (x + cx > width)
	{
		cx = width - x;
	}
	if (y + cy > height)
	{
		cy = height - y;
	}

	if (cx && cy)
	{
		p = (unsigned char *)bits;
		p += rowsize * (height - y);
		p += x + x + x;

		for (j = 0; j < cy; j++)
		{
			p -= rowsize;

			_p = p;
			for (i = 0; i < cx; i++)
			{
				_p[0] = _b;
				_p[1] = _g;
				_p[2] = _r;

				_p += 3;
			}
		}
	}

	return(k);
}
//---------------------------------------------------------------------------