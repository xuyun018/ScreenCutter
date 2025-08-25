#include <Windows.h>
#include <windowsx.h>
#include <CommCtrl.h>
#include <stdint.h>

#include <list>

#include "cutter.h"

#include "region.h"
#include "differ.h"
//---------------------------------------------------------------------------
using namespace std;
//---------------------------------------------------------------------------
#define MALLOC(x) HeapAlloc(GetProcessHeap(), 0, (x))
#define FREE(x) HeapFree(GetProcessHeap(), 0, (x))
//---------------------------------------------------------------------------
#define CUTTER_TYPE_NORMAL													0
#define CUTTER_TYPE_FREERDP													1
#define CUTTER_TYPE_ASPIA													2

#define CUTTER_FLAG_LINE													0x01
#define CUTTER_FLAG_GRID													0x02

#define CUTTER_STATE_LBUTTONDOWN											0x01

#define CUTTER_ALGO_NONE													0
#define CUTTER_ALGO_GH0ST													1
#define CUTTER_ALGO_REGION													2
#define CUTTER_ALGO_DIFF													3
//---------------------------------------------------------------------------
#define SCREEN_WIDTH														800
#define SCREEN_HEIGHT														600

#define DEF_STEP															19
#define OFF_SET																24
//---------------------------------------------------------------------------
void set_font(HWND hwnd, HFONT hfont)
{
	if (hfont == NULL)
	{
		hfont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
	}
	SendMessage(hwnd, WM_SETFONT, (WPARAM)hfont, MAKELPARAM(TRUE, 0));
}
void set_guifont(HWND hwnd)
{
	set_font(hwnd, NULL);
}

void scan_line(void *bit0s, void *bit1s, unsigned int stride, unsigned int width, unsigned int height,
	unsigned int dx, unsigned int dy,
	list<RECT> *rectangles)
{
	const unsigned char *p0;
	const unsigned char *_p0;
	const unsigned char *p1;
	const unsigned char *_p1;
	unsigned int i;
	unsigned int j;
	unsigned int r;

	p0 = (const unsigned char *)bit0s;
	p1 = (const unsigned char *)bit1s;
	i = stride * (height - 1);
	p0 += i;
	p1 += i;

	r = stride * dy;

	RECT rect;

	for (j = 0; j < height; j += dy)
	{
		rect.left = -1;
		rect.top = j;
		rect.right = -1;
		rect.bottom = j;

		rect.top -= dy;
		rect.bottom += dy + dy;

		_p0 = p0;
		_p1 = p1;
		for (i = 0; i < width; i++)
		{
			if (_p0[0] != _p1[0] || _p0[1] != _p1[1] || _p0[2] != _p1[2])
			{
				if (rect.right == -1)
				{
					rect.left = i;
					rect.left -= dx;
				}
				rect.right = i + dx;
			}

			_p0 += 3;
			_p1 += 3;
		}

		p0 -= r;
		p1 -= r;

		if (rect.right != -1)
		{
			rect.left = rect.left > 0 ? rect.left : 0;
			rect.top = rect.top > 0 ? rect.top : 0;
			rect.right = rect.right < (int)width ? rect.right : (int)width;
			rect.bottom = rect.bottom < (int)height ? rect.bottom : (int)height;

			// 矩形必然合法, 不需要判断

			rectangles->push_back(rect);
		}
	}
}

void region16_draw(HDC hdc, const REGION16* region, unsigned int width, unsigned int height)
{
	const RECTANGLE_16* rects;
	UINT32 nbRects, i;
	int currentBandY = -1;
	rects = region16_rects(region, &nbRects);

	for (i = 0; i < nbRects; i++, rects++)
	{
		draw_rectangle(rects->left, rects->top, rects->right, rects->bottom,
			width, height, hdc);
	}
}

// 24 位转 32 位
unsigned int bitmap24_to_bits(struct xypagebuffer *pb_bit0s, struct xypagebuffer *pb_bit1s, const void *bit0s, const void *bit1s,
	unsigned int stride, unsigned int width, unsigned int height)
{
	const unsigned char *p0;
	const unsigned char *_p0;
	unsigned char *p1;
	unsigned char *_p1;
	unsigned int stride1;
	unsigned int size;
	unsigned int offset;
	unsigned int i;
	unsigned int j;

	stride1 = ((width * 32 + 31) >> 5) << 2;
	size = stride1 * height;
	offset = stride * height;

	if (xypagebuffer_write(pb_bit0s, NULL, size))
	{
		p0 = (const unsigned char *)bit0s;
		p1 = pb_bit0s->buffer1;

		p0 += offset;

		for (j = 0; j < height; j++)
		{
			p0 -= stride;

			_p0 = p0;
			_p1 = p1;
			for (i = 0; i < width; i++)
			{
				_p1[0] = _p0[0];
				_p1[1] = _p0[1];
				_p1[2] = _p0[2];
				_p1[3] = 0;

				_p0 += 3;
				_p1 += 4;
			}

			p1 += stride1;
		}
	}
	if (xypagebuffer_write(pb_bit1s, NULL, size))
	{
		p0 = (const unsigned char *)bit1s;
		p1 = pb_bit1s->buffer1;

		p0 += offset;

		for (j = 0; j < height; j++)
		{
			p0 -= stride;

			_p0 = p0;
			_p1 = p1;
			for (i = 0; i < width; i++)
			{
				_p1[0] = _p0[0];
				_p1[1] = _p0[1];
				_p1[2] = _p0[2];
				_p1[3] = 0;

				_p0 += 3;
				_p1 += 4;
			}

			p1 += stride1;
		}
	}
	return(size);
}

struct cutter
{
	list<RECT> rectangles;

	struct xypagebuffer pbs[2];

	REGION16 dst[1];
	REGION16 src[1];

	struct xypagebuffer pb_rectangles[2];
	struct xypagebuffer pb_bits[2];

	struct differ pdiffer[1];

	HBITMAP hbmp0;
	void *bit0s;
	HBITMAP hbmp1;
	void *bit1s;
	unsigned int stride;
	unsigned int width, height;

	// 
	HWND hbutton_line;
	HWND hbutton_grid;
	HWND hbutton_gh0st;
	HWND hbutton_region;
	HWND hbutton_aspia;

	HWND hbutton_clear;

	int x, y;
	int x2, y2;

	uint8_t type;
	uint8_t flags;
	uint8_t state;
};

LRESULT WindowOnCreate(HWND hwnd, WPARAM wparam, LPARAM lparam)
{
	CREATESTRUCT *pcs;
	struct cutter *pctr;
	HBITMAP hbmp;
	void *bits;
	unsigned int stride;
	unsigned int width, height;
	HINSTANCE hinstance;
	HWND hbutton;
	LRESULT result = 0;

	pcs = (CREATESTRUCT *)lparam;
	SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)(pctr = (struct cutter *)pcs->lpCreateParams));

	hinstance = pcs->hInstance;

	pctr->hbutton_clear =
		hbutton = CreateWindowEx(WS_EX_LTRREADING, WC_BUTTON, (LPCWSTR)L"清空矩形",
			WS_CHILD | WS_VISIBLE, 808, 8, 90, 24, hwnd, NULL, hinstance, NULL);
	set_guifont(hbutton);
	pctr->hbutton_line =
		hbutton = CreateWindowEx(WS_EX_LTRREADING, WC_BUTTON, (LPCWSTR)L"隔行扫描",
			WS_CHILD | WS_VISIBLE, 808, 40, 90, 24, hwnd, NULL, hinstance, NULL);
	set_guifont(hbutton);
	pctr->hbutton_grid =
		hbutton = CreateWindowEx(WS_EX_LTRREADING, WC_BUTTON, (LPCWSTR)L"网格 8x8",
			WS_CHILD | WS_VISIBLE, 808, 72, 90, 24, hwnd, NULL, hinstance, NULL);
	set_guifont(hbutton);
	pctr->hbutton_gh0st =
		hbutton = CreateWindowEx(WS_EX_LTRREADING, WC_BUTTON, (LPCWSTR)L"粗糙算法",
			WS_CHILD | WS_VISIBLE, 808, 104, 90, 24, hwnd, NULL, hinstance, NULL);
	set_guifont(hbutton);
	pctr->hbutton_region =
		hbutton = CreateWindowEx(WS_EX_LTRREADING, WC_BUTTON, (LPCWSTR)L"FreeRDP算法",
			WS_CHILD | WS_VISIBLE, 808, 136, 90, 24, hwnd, NULL, hinstance, NULL);
	set_guifont(hbutton);
	pctr->hbutton_aspia =
		hbutton = CreateWindowEx(WS_EX_LTRREADING, WC_BUTTON, (LPCWSTR)L"ASPIA算法",
			WS_CHILD | WS_VISIBLE, 808, 168, 90, 24, hwnd, NULL, hinstance, NULL);
	set_guifont(hbutton);

	pctr->width = width = SCREEN_WIDTH;
	pctr->height = height = SCREEN_HEIGHT;

	hbmp = bitmap_create(&bits, &stride, width, height, 24, NULL);
	pctr->hbmp0 = hbmp;
	pctr->bit0s = bits;
	pctr->stride = stride;
	hbmp = bitmap_create(&bits, &stride, width, height, 24, NULL);
	pctr->hbmp1 = hbmp;
	pctr->bit1s = bits;

	fill_rect(pctr->bit0s, stride, width, height,
		0, 0, width, height,
		0, 0, 0);
	fill_rect(pctr->bit1s, stride, width, height,
		0, 0, width, height,
		0, 0, 0);

	xypagebuffer_initialize(&pctr->pbs[0], NULL, 0, 0x1000);
	xypagebuffer_initialize(&pctr->pbs[1], NULL, 0, 0x1000);

	region16_init(pctr->dst);
	region16_init(pctr->src);

	xypagebuffer_initialize(pctr->pb_rectangles, NULL, 0, 0x1000);
	xypagebuffer_initialize(&pctr->pb_bits[0], NULL, 0, 0x1000);
	xypagebuffer_initialize(&pctr->pb_bits[1], NULL, 0, 0x1000);

	differ_initialize(pctr->pdiffer);

	pctr->type = CUTTER_TYPE_NORMAL;
	pctr->flags = 0;
	pctr->state = 0;

	return(result);
}
VOID WindowOnClose(HWND hwnd, WPARAM wparam, LPARAM lparam)
{
	struct cutter *pctr;

	pctr = (struct cutter *)GetWindowLongPtr(hwnd, GWLP_USERDATA);

}
VOID WindowOnDestroy(HWND hwnd, WPARAM wparam, LPARAM lparam)
{
	struct cutter *pctr;

	pctr = (struct cutter *)GetWindowLongPtr(hwnd, GWLP_USERDATA);

	differ_uninitialize(pctr->pdiffer);

	bitmap_delete(&pctr->hbmp0, &pctr->bit0s);
	bitmap_delete(&pctr->hbmp1, &pctr->bit1s);

	xypagebuffer_uninitialize(&pctr->pb_bits[0]);
	xypagebuffer_uninitialize(&pctr->pb_bits[1]);

	xypagebuffer_uninitialize(pctr->pb_rectangles);

	xypagebuffer_uninitialize(&pctr->pbs[0]);
	xypagebuffer_uninitialize(&pctr->pbs[1]);
}
VOID WindowOnSize(HWND hwnd, WPARAM wparam, LPARAM lparam)
{
	HDWP hdwp;
	HWND hlistview;
	int width, height;

	width = LOWORD(lparam);
	height = HIWORD(lparam);
}

VOID WindowOnPaint(HWND hwnd, WPARAM wparam, LPARAM lparam)
{
	struct cutter *pctr;
	PAINTSTRUCT ps;
	RECT *prect;
	RECT *prect1;
	RECT prect2[1];
	HDC hdc;
	int x1, y1, x2, y2;
	int t;

	pctr = (struct cutter *)GetWindowLongPtr(hwnd, GWLP_USERDATA);

	hdc = BeginPaint(hwnd, &ps);
	if (hdc)
	{
		prect = &ps.rcPaint;

		if (prect->left < prect->right && prect->top < prect->bottom)
		{
			HDC hdc1;
			HGDIOBJ hobj;

			//if (hdc1 = CreateCompatibleDC(hdc))
			{
				unsigned int width;
				unsigned int height;
				unsigned int i;
				unsigned int j;

				width = 800;
				height = 600;

				HPEN hpen;
				HBRUSH hbrush;
				HGDIOBJ hobject;

				prect2->left = 0;
				prect2->top = 0;
				prect2->right = width;
				prect2->bottom = height;

				hbrush = CreateSolidBrush(RGB(0, 0, 0));
				FillRect(hdc, prect2, hbrush);
				DeleteBrush(hbrush);

				list<RECT> *rectangles = &pctr->rectangles;
				list<RECT>::iterator it;

				for (it = rectangles->begin(); it != rectangles->end(); ++it)
				{
					prect1 = &*it;

					Rectangle(hdc, prect1->left, prect1->top, prect1->right, prect1->bottom);
				}

				if (pctr->state & CUTTER_STATE_LBUTTONDOWN)
				{
					if (pctr->x2 != pctr->x && pctr->y2 != pctr->y)
					{
						x1 = pctr->x2;
						y1 = pctr->y2;
						x2 = pctr->x;
						y2 = pctr->y;

						if (x1 > x2)
						{
							t = x2;
							x2 = x1;
							x1 = t;
						}
						if (y1 > y2)
						{
							t = y2;
							y2 = y1;
							y1 = t;
						}

						prect2->left = x1;
						prect2->top = y1;
						prect2->right = x2;
						prect2->bottom = y2;

						prect1 = prect2;
						Rectangle(hdc, prect1->left, prect1->top, prect1->right, prect1->bottom);
					}
				}

				if (pctr->flags & CUTTER_FLAG_LINE)
				{
					hpen = CreatePen(PS_SOLID, 1, RGB(0, 255, 0));
					hobject = SelectObject(hdc, hpen);
					for (j = 0; j < height; j += 19)
					{
						MoveToEx(hdc, 0, j, NULL);
						LineTo(hdc, width, j);
					}
					SelectObject(hdc, hobject);
					DeletePen(hpen);
				}
				else if (pctr->flags & CUTTER_FLAG_GRID)
				{
					hpen = CreatePen(PS_SOLID, 1, RGB(0, 96, 0));
					hobject = SelectObject(hdc, hpen);
					for (i = 0; i < width; i += 8)
					{
						MoveToEx(hdc, i, 0, NULL);
						LineTo(hdc, i, height);
					}
					for (j = 0; j < height; j += 8)
					{
						MoveToEx(hdc, 0, j, NULL);
						LineTo(hdc, width, j);
					}
					SelectObject(hdc, hobject);
					DeletePen(hpen);
				}

				if ((pctr->state & CUTTER_STATE_LBUTTONDOWN) == 0)
				{
					list<RECT> rectangle1s;
					unsigned int count;
					unsigned int i;
					struct rectangle16 *prectangle;
					RECTANGLE_16 prect3[1];
					REGION16 *dst = pctr->dst;
					REGION16 *src = pctr->src;
					int index = 0;

					switch (pctr->type)
					{
					case CUTTER_ALGO_NONE:
						break;
					case CUTTER_ALGO_GH0ST:
						scan_line(pctr->bit0s, pctr->bit1s, pctr->stride, pctr->width, pctr->height,
							OFF_SET, DEF_STEP,
							&rectangle1s);

						hpen = CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
						hobject = SelectObject(hdc, hpen);
						for (it = rectangle1s.begin(); it != rectangle1s.end(); ++it)
						{
							prect1 = &*it;

							draw_rectangle(prect1->left, prect1->top, prect1->right, prect1->bottom,
								pctr->width, pctr->height, hdc);
						}
						SelectObject(hdc, hobject);
						DeletePen(hpen);
						break;
					case CUTTER_ALGO_REGION:
						scan_line(pctr->bit0s, pctr->bit1s, pctr->stride, pctr->width, pctr->height,
							OFF_SET, DEF_STEP,
							&rectangle1s);

						src->extents.left = 0;
						src->extents.top = 0;
						src->extents.right = 0;
						src->extents.bottom = 0;

						src->data->size = 0;
						src->data->nbRects = 0;

						dst->extents.left = 0;
						dst->extents.top = 0;
						dst->extents.right = 0;
						dst->extents.bottom = 0;

						dst->data->size = 0;
						dst->data->nbRects = 0;

						for (it = rectangle1s.begin(); it != rectangle1s.end(); ++it)
						{
							prect3->left = it->left;
							prect3->top = it->top;
							prect3->right = it->right;
							prect3->bottom = it->bottom;

							if (index == 0)
							{
								region16_union_rect(&pctr->pbs[index], src, dst, prect3);

								region16_bands(src);
							}
							else
							{
								region16_union_rect(&pctr->pbs[index], dst, src, prect3);

								region16_bands(dst);
							}

							index ^= 1;
						}
						hpen = CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
						hobject = SelectObject(hdc, hpen);
						if (index == 0)
						{
							region16_draw(hdc, dst, pctr->width, pctr->height);
						}
						else
						{
							region16_draw(hdc, src, pctr->width, pctr->height);
						}
						SelectObject(hdc, hobject);
						DeletePen(hpen);
						break;
					case CUTTER_ALGO_DIFF:
						count = differ_reset(pctr->pdiffer,
							pctr->pb_rectangles,
							pctr->width, pctr->height);
						differ_clear_mask(pctr->pdiffer);
						bitmap24_to_bits(&pctr->pb_bits[0], &pctr->pb_bits[1], pctr->bit0s, pctr->bit1s,
							pctr->stride, pctr->width, pctr->height);
						count = differ_calc_dirty(pctr->pdiffer, (const uint8_t *)pctr->pb_bits[0].buffer1, (const uint8_t *)pctr->pb_bits[1].buffer1,
							pctr->pb_rectangles->buffer1);
						prectangle = (struct rectangle16 *)pctr->pb_rectangles->buffer1;

						hpen = CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
						hobject = SelectObject(hdc, hpen);
						for (i = 0; i < count; i++)
						{
							prect2->left = prectangle->left;
							prect2->top = prectangle->top;
							prect2->right = prectangle->right;
							prect2->bottom = prectangle->bottom;

							prect1 = prect2;

							WCHAR debugtext[256];
							wsprintf(debugtext, L"left %d, top %d, right %d, bottom %d\r\n", prect2->left, prect2->top, prect2->right, prect2->bottom);
							OutputDebugString(debugtext);

							draw_rectangle(prect1->left, prect1->top, prect1->right, prect1->bottom,
								pctr->width, pctr->height, hdc);

							++prectangle;
						}
						SelectObject(hdc, hobject);
						DeletePen(hpen);
						OutputDebugString(L"---------------\r\n");
						break;
					default:
						break;
					}
				}

				//DeleteDC(hdc1);
			}
		}

		EndPaint(hwnd, &ps);
	}
}

VOID WindowOnCommand(HWND hwnd, WPARAM wparam, LPARAM lparam)
{
	struct cutter *pctr;

	pctr = (struct cutter *)GetWindowLongPtr(hwnd, GWLP_USERDATA);

	switch (HIWORD(wparam))
	{
	case BN_CLICKED:
		if (lparam == (LPARAM)pctr->hbutton_clear)
		{
			pctr->rectangles.clear();

			differ_reset(pctr->pdiffer,
				pctr->pb_rectangles,
				SCREEN_WIDTH, SCREEN_HEIGHT);

			fill_rect(pctr->bit1s, pctr->stride, pctr->width, pctr->height,
				0, 0, pctr->width, pctr->height,
				0, 0, 0);

			pctr->type = CUTTER_ALGO_NONE;

			InvalidateRect(hwnd, NULL, 0);
		}
		else if (lparam == (LPARAM)pctr->hbutton_line)
		{
			if (pctr->flags & CUTTER_FLAG_LINE)
			{
				pctr->flags &= ~CUTTER_FLAG_LINE;
			}
			else
			{
				pctr->flags |= CUTTER_FLAG_LINE;
			}
			pctr->flags &= ~CUTTER_FLAG_GRID;

			InvalidateRect(hwnd, NULL, 0);
		}
		else if (lparam == (LPARAM)pctr->hbutton_grid)
		{
			pctr->flags &= ~CUTTER_FLAG_LINE;
			if (pctr->flags & CUTTER_FLAG_GRID)
			{
				pctr->flags &= ~CUTTER_FLAG_GRID;
			}
			else
			{
				pctr->flags |= CUTTER_FLAG_GRID;
			}

			InvalidateRect(hwnd, NULL, 0);
		}
		else if (lparam == (LPARAM)pctr->hbutton_gh0st)
		{
			if (pctr->type == CUTTER_ALGO_NONE)
			{
				pctr->type = CUTTER_ALGO_GH0ST;
			}
			else
			{
				pctr->type = CUTTER_ALGO_NONE;
			}

			InvalidateRect(hwnd, NULL, 0);
		}
		else if (lparam == (LPARAM)pctr->hbutton_region)
		{
			if (pctr->type == CUTTER_ALGO_NONE)
			{
				pctr->type = CUTTER_ALGO_REGION;
			}
			else
			{
				pctr->type = CUTTER_ALGO_NONE;
			}

			InvalidateRect(hwnd, NULL, 0);
		}
		else if (lparam == (LPARAM)pctr->hbutton_aspia)
		{
			if (pctr->type == CUTTER_ALGO_NONE)
			{
				pctr->type = CUTTER_ALGO_DIFF;
			}
			else
			{
				pctr->type = CUTTER_ALGO_NONE;
			}

			InvalidateRect(hwnd, NULL, 0);
		}
		break;
	default:
		break;
	}
}
VOID WindowOnMouseMove(HWND hwnd, WPARAM wparam, LPARAM lparam)
{
	struct cutter *pctr;
	int x, y;

	pctr = (struct cutter *)GetWindowLongPtr(hwnd, GWLP_USERDATA);

	x = GET_X_LPARAM(lparam);
	y = GET_Y_LPARAM(lparam);

	pctr->x2 = x;
	pctr->y2 = y;

	if (pctr->state & CUTTER_STATE_LBUTTONDOWN)
	{
		InvalidateRect(hwnd, NULL, 0);
	}
}
VOID WindowOnLButtonDown(HWND hwnd, WPARAM wparam, LPARAM lparam)
{
	struct cutter *pctr;
	int x, y;

	pctr = (struct cutter *)GetWindowLongPtr(hwnd, GWLP_USERDATA);

	x = GET_X_LPARAM(lparam);
	y = GET_Y_LPARAM(lparam);

	pctr->x = x;
	pctr->y = y;

	pctr->state |= CUTTER_STATE_LBUTTONDOWN;
}
VOID WindowOnLButtonUp(HWND hwnd, WPARAM wparam, LPARAM lparam)
{
	struct cutter *pctr;
	RECT rect;
	int x, y;
	int x1, y1, x2, y2;
	int t;

	pctr = (struct cutter *)GetWindowLongPtr(hwnd, GWLP_USERDATA);

	x = GET_X_LPARAM(lparam);
	y = GET_Y_LPARAM(lparam);

	pctr->state &= ~CUTTER_STATE_LBUTTONDOWN;

	if (x != pctr->x && y != pctr->y)
	{
		x1 = x;
		y1 = y;
		x2 = pctr->x;
		y2 = pctr->y;

		if (x1 > x2)
		{
			t = x2;
			x2 = x1;
			x1 = t;
		}
		if (y1 > y2)
		{
			t = y2;
			y2 = y1;
			y1 = t;
		}

		rect.left = x1;
		rect.top = y1;
		rect.right = x2;
		rect.bottom = y2;

		pctr->rectangles.push_back(rect);

		fill_rect(pctr->bit1s, pctr->stride, pctr->width, pctr->height,
			x1, y1, x2 - x1, y2 - y1,
			255, 255, 255);

		InvalidateRect(hwnd, NULL, 0);
	}
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
	LRESULT result = 0;

	switch (message)
	{
	case WM_CREATE:
		WindowOnCreate(hwnd, wparam, lparam);
		break;
	case WM_CLOSE:
		WindowOnClose(hwnd, wparam, lparam);
		break;
	case WM_DESTROY:
		WindowOnDestroy(hwnd, wparam, lparam);

		PostQuitMessage(0);
		break;
	case WM_SIZE:
		WindowOnSize(hwnd, wparam, lparam);
		break;
	case WM_PAINT:
		WindowOnPaint(hwnd, wparam, lparam);
		break;
	case WM_COMMAND:
		WindowOnCommand(hwnd, wparam, lparam);
		break;
	case WM_TIMER:
		break;

	case WM_MOUSEMOVE:
		WindowOnMouseMove(hwnd, wparam, lparam);
		break;
	case WM_LBUTTONDOWN:
		WindowOnLButtonDown(hwnd, wparam, lparam);
		break;
	case WM_LBUTTONUP:
		WindowOnLButtonUp(hwnd, wparam, lparam);
		break;
	default:
		break;
	}

	if (result == 0)
	{
		result = DefWindowProc(hwnd, message, wparam, lparam);
	}

	return(result);
}

HWND CreateMainWindow(HINSTANCE hinstance, struct cutter *pctr)
{
	HWND hwnd;
	WNDCLASSEX wc;
	int width, height;

	width = 920;
	height = 600;

	wc.cbSize = sizeof(wc);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = hinstance;
	wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)COLOR_WINDOW;
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszMenuName = NULL;
	wc.lpszClassName = L"RectangleCutClass";

	RegisterClassEx(&wc);

	hwnd = CreateWindowEx(0,
		wc.lpszClassName,   // window class name
		NULL,				// window caption
		WS_OVERLAPPEDWINDOW | WS_VISIBLE,      // window style
		(GetSystemMetrics(SM_CXSCREEN) - width) / 2,            // initial x position
		(GetSystemMetrics(SM_CYSCREEN) - height) / 2,            // initial y position
		width,            // initial x size
		height,            // initial y size
		NULL,                     // parent window handle
		NULL,                     // window menu handle
		hinstance,                // program instance handle
		(LPVOID)pctr);                    // creation parameters

	UpdateWindow(hwnd);

	return(hwnd);
}

int wmain(int argc, WCHAR *argv[])
{
	struct cutter pctr[1];

	CreateMainWindow((HINSTANCE)GetModuleHandle(NULL), pctr);

	MSG  msg;

	while (GetMessage(&msg, NULL, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return(0);
}