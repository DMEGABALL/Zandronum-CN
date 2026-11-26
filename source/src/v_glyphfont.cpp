/*
** v_glyphfont.cpp
**
** 中文点阵字形回退的实现。
**
** 数据来源：pk3 中的
**   CNF<size>IDX    字形索引（头部 + 定长记录，按码点升序）
**   CNF<size>P<n>   图集页（PageW * PageH 字节，行优先，0 表示透明）
**
** 与 FFont 的衔接方式：字形像素值取 1..ActiveColors-1，正好落在
** FFont 的 FRemapTable 下标区间内，因此文字颜色 / 未翻译色 / 控制台
** 配色无需额外处理。
**
**---------------------------------------------------------------------------
**
** This file is distributed under the same license as Zandronum.
**
*/

#include "v_glyphfont.h"

#include <string.h>

#include "w_wad.h"
#include "textures/textures.h"
#include "v_palette.h"
#include "v_video.h"

//==========================================================================
//
// 图集索引记录（12 字节）
//
//==========================================================================

struct FGlyphRec
{
	unsigned int Code;
	unsigned short Page;
	unsigned short X;
	unsigned short Y;
	unsigned short Flags;			// 保留，当前为 0
};

static inline unsigned short ReadU16 (const BYTE *p)
{
	return (unsigned short)(p[0] | (p[1] << 8));
}

static inline unsigned int ReadU32 (const BYTE *p)
{
	return (unsigned int)p[0] | ((unsigned int)p[1] << 8) |
		((unsigned int)p[2] << 16) | ((unsigned int)p[3] << 24);
}

//==========================================================================
//
// FGlyphAtlas
//
// 一份字号图集：索引常驻内存，图集页按需读取。
//
//==========================================================================

class FGlyphAtlas
{
public:
	FGlyphAtlas ()
	: Cell (0), PageW (0), PageH (0), PageCount (0),
	  Recs (NULL), RecCount (0), Pages (NULL)
	{
	}

	~FGlyphAtlas ()
	{
		delete[] Recs;
		if (Pages != NULL)
		{
			for (int i = 0; i < PageCount; ++i)
			{
				delete[] Pages[i];
			}
			delete[] Pages;
		}
	}

	bool Load (int cell);
	const FGlyphRec *Find (unsigned int cp) const;
	const BYTE *GetPage (int page) const;

	int Cell;
	int PageW, PageH, PageCount;

private:
	FGlyphRec *Recs;
	int RecCount;
	mutable BYTE **Pages;		// 页按需载入，逻辑上仍算只读视图
};

//==========================================================================
//
// FGlyphAtlas :: Load
//
//==========================================================================

bool FGlyphAtlas::Load (int cell)
{
	char name[16];
	mysnprintf (name, countof (name), "CNF%dIDX", cell);

	int lump = Wads.CheckNumForName (name, ns_global);
	if (lump < 0)
	{
		return false;
	}

	FMemLump mem = Wads.ReadLump (lump);
	const BYTE *data = (const BYTE *)mem.GetMem ();
	const size_t size = mem.GetSize ();

	// 头部：magic(4) version(2) cell(2) pageW(2) pageH(2) pageCount(2) reserved(2) count(4)
	if (data == NULL || size < 20 || memcmp (data, "CNF1", 4) != 0)
	{
		return false;
	}
	if (ReadU16 (data + 4) != 1)
	{
		return false;
	}

	Cell = ReadU16 (data + 6);
	PageW = ReadU16 (data + 8);
	PageH = ReadU16 (data + 10);
	PageCount = ReadU16 (data + 12);
	const unsigned int count = ReadU32 (data + 16);

	if (Cell != cell || Cell <= 0 || PageW <= 0 || PageH <= 0 || PageCount <= 0)
	{
		return false;
	}
	if (size < 20 + (size_t)count * 12)
	{
		return false;
	}

	Recs = new FGlyphRec[count == 0 ? 1 : count];
	RecCount = (int)count;
	for (unsigned int i = 0; i < count; ++i)
	{
		const BYTE *p = data + 20 + i * 12;
		Recs[i].Code = ReadU32 (p);
		Recs[i].Page = ReadU16 (p + 4);
		Recs[i].X = ReadU16 (p + 6);
		Recs[i].Y = ReadU16 (p + 8);
		Recs[i].Flags = ReadU16 (p + 10);
	}

	Pages = new BYTE *[PageCount];
	memset (Pages, 0, sizeof (BYTE *) * PageCount);
	return true;
}

//==========================================================================
//
// FGlyphAtlas :: Find
//
// 记录按码点升序排列，二分查找。
//
//==========================================================================

const FGlyphRec *FGlyphAtlas::Find (unsigned int cp) const
{
	int lo = 0;
	int hi = RecCount - 1;

	while (lo <= hi)
	{
		const int mid = (lo + hi) / 2;
		if (Recs[mid].Code == cp)
		{
			return &Recs[mid];
		}
		else if (Recs[mid].Code < cp)
		{
			lo = mid + 1;
		}
		else
		{
			hi = mid - 1;
		}
	}
	return NULL;
}

//==========================================================================
//
// FGlyphAtlas :: GetPage
//
//==========================================================================

const BYTE *FGlyphAtlas::GetPage (int page) const
{
	if (page < 0 || page >= PageCount)
	{
		return NULL;
	}
	if (Pages[page] != NULL)
	{
		return Pages[page];
	}

	char name[16];
	mysnprintf (name, countof (name), "CNF%dP%d", Cell, page);

	const int lump = Wads.CheckNumForName (name, ns_global);
	if (lump < 0)
	{
		return NULL;
	}
	FMemLump mem = Wads.ReadLump (lump);
	const size_t need = (size_t)PageW * (size_t)PageH;
	if (mem.GetMem () == NULL || mem.GetSize () < need)
	{
		return NULL;
	}

	BYTE *buf = new BYTE[need];
	memcpy (buf, mem.GetMem (), need);
	Pages[page] = buf;
	return buf;
}

//==========================================================================
//
// FGlyphTexture
//
// 图集中某个字形格子的只读视图。GetPixels 按需生成，
// 像素值映射到 1..ShadeMax，0 保持透明。
//
//==========================================================================

class FGlyphTexture : public FTexture
{
public:
	FGlyphTexture (const FGlyphAtlas *atlas, int page, int x, int y,
		int cell, int shadeMax, int destHeight, int scale, const BYTE *shades);
	~FGlyphTexture ();

	const BYTE *GetColumn (unsigned int column, const Span **spans_out);
	const BYTE *GetPixels ();
	void Unload ();

protected:
	void MakeTexture ();

	const FGlyphAtlas *Atlas;
	int PageIndex, CellX, CellY;
	int ShadeMax;
	const BYTE *Shades;
	BYTE *Pixels;
	Span **Spans;
};

//==========================================================================
//
// FGlyphTexture :: FGlyphTexture
//
//==========================================================================

FGlyphTexture::FGlyphTexture (const FGlyphAtlas *atlas, int page, int x, int y,
	int cell, int shadeMax, int destHeight, int scale, const BYTE *shades)
: Atlas (atlas), PageIndex (page), CellX (x), CellY (y),
  ShadeMax (shadeMax), Shades (shades), Pixels (NULL), Spans (NULL)
{
	UseType = FTexture::TEX_FontChar;
	Width = (WORD)cell;
	Height = (WORD)cell;
	CalcBitSize ();
	LeftOffset = TopOffset = 0;
	bMasked = true;
	bNoDecals = true;
	// Point sampling keeps bitmap glyphs sharp. It is only correct when the
	// cell maps 1:1 onto the screen, which is why the caller picks the atlas
	// for the scale the text is actually drawn at.
	gl_info.bNoFilter = (destHeight * scale == cell);

	// 把格子缩放到目标字体的行高，保持正方形
	SetScaledSize (destHeight, destHeight);
}

FGlyphTexture::~FGlyphTexture ()
{
	Unload ();
}

//==========================================================================
//
// FGlyphTexture :: Unload
//
//==========================================================================

void FGlyphTexture::Unload ()
{
	if (Spans != NULL)
	{
		FreeSpans (Spans);
		Spans = NULL;
	}
	if (Pixels != NULL)
	{
		delete[] Pixels;
		Pixels = NULL;
	}
}

//==========================================================================
//
// FGlyphTexture :: MakeTexture
//
// 从图集页抠出格子并映射明暗级数：
//   cov == 0     -> 0（透明）
//   cov == 255   -> ShadeMax（最亮）
//   ActiveColors 为 0 的字体没有重映射表，直接用调色板白色。
//
//==========================================================================

void FGlyphTexture::MakeTexture ()
{
	if (Pixels != NULL)
	{
		return;
	}

	const int w = Width;
	const int h = Height;
	Pixels = new BYTE[w * h];
	memset (Pixels, 0, w * h);

	const BYTE *page = Atlas->GetPage (PageIndex);
	if (page == NULL)
	{
		Spans = CreateSpans (Pixels);
		return;
	}

	const int pageW = Atlas->PageW;
	const bool remap = (ShadeMax > 0);
	const BYTE direct = GPalette.WhiteIndex;

	for (int x = 0; x < w; ++x)
	{
		const BYTE *src = page + (size_t)CellY * pageW + CellX + x;
		BYTE *dst = Pixels + x * h;
		for (int y = 0; y < h; ++y)
		{
			const BYTE cov = src[(size_t)y * pageW];
			if (cov != 0)
			{
				if (remap)
				{
					const int rank = 1 + ((int)cov * (ShadeMax - 1) + 127) / 255;
					dst[y] = Shades[rank];
				}
				else
				{
					dst[y] = direct;
				}
			}
		}
	}

	Spans = CreateSpans (Pixels);
}

//==========================================================================
//
// FGlyphTexture :: GetPixels
//
//==========================================================================

const BYTE *FGlyphTexture::GetPixels ()
{
	if (Pixels == NULL)
	{
		MakeTexture ();
	}
	return Pixels;
}

//==========================================================================
//
// FGlyphTexture :: GetColumn
//
//==========================================================================

const BYTE *FGlyphTexture::GetColumn (unsigned int column, const Span **spans_out)
{
	if (Pixels == NULL)
	{
		MakeTexture ();
	}
	if (column >= Width)
	{
		column = Width - 1;
	}
	if (spans_out != NULL)
	{
		*spans_out = Spans[column];
	}
	return Pixels + column * Height;
}

//==========================================================================
//
// FGlyphSet
//
//==========================================================================

TArray<FGlyphSet *> FGlyphSet::Sets;
TArray<FGlyphAtlas *> FGlyphSet::Atlases;

// 生成时产出的字号；运行时选与行高最接近的一份
// Pick the atlas whose cell matches fontHeight * drawScale exactly, so the
// 2D draw is a 1:1 texel->pixel mapping instead of a filtered upscale.
// Sizes are the atlas cell sizes that are shipped in cnfont.pk3:
//   console 8/16/24/32, SmallFont (9) -> 9/18/27/36/54,
//   BigFont (15) -> 30/45/60/90.
static const int GlyphSizes[] = { 8, 9, 16, 18, 24, 27, 30, 32, 36, 45, 48, 54, 60, 90 };
static const int NumGlyphSizes = (int)countof (GlyphSizes);

// 未收录码点的替换字形
static const unsigned int ReplacementChar = 0xFFFD;

//==========================================================================
//
// FGlyphSet :: FGlyphSet
//
//==========================================================================

FGlyphSet::FGlyphSet (const FGlyphAtlas *atlas, int shadeMax, int fontHeight, int scale, const BYTE *shades)
: Atlas (atlas), ShadeMax (shadeMax), FontHeight (fontHeight), Scale (scale), Advance (fontHeight)
{
	if (shades != NULL)
	{
		memcpy (Shades, shades, sizeof (Shades));
	}
	else
	{
		for (int i = 0; i < 256; ++i)
		{
			Shades[i] = (BYTE)i;
		}
	}
}

FGlyphSet::~FGlyphSet ()
{
	for (unsigned int i = 0; i < Created.Size (); ++i)
	{
		delete Created[i];
	}
}

//==========================================================================
//
// FGlyphSet :: FindAtlas
//
// 选字号：优先不小于行高的最小一份，没有再退回最大一份。
//
//==========================================================================

FGlyphAtlas *FGlyphSet::FindAtlas (int fontHeight, int scale)
{
	// scale is the draw-time pixel scale (CleanXfac, CleanXfac_1, or 1 for
	// the console). Pick an atlas of exactly fontHeight * scale so the 2D
	// draw is a 1:1 texel/pixel mapping.
	const int wanted = fontHeight * scale;
	int first = NumGlyphSizes - 1;
	for (int i = 0; i < NumGlyphSizes; ++i)
	{
		if (GlyphSizes[i] >= wanted)
		{
			first = i;
			break;
		}
	}

	// 从 first 开始向上找，再向下找，跳过没打包进 pk3 的字号
	for (int pass = 0; pass < 2; ++pass)
	{
		for (int i = (pass == 0 ? first : first - 1); 
			 (pass == 0 ? i < NumGlyphSizes : i >= 0); 
			 i += (pass == 0 ? 1 : -1))
		{
			const int cell = GlyphSizes[i];

			// 已加载？
			for (unsigned int j = 0; j < Atlases.Size (); ++j)
			{
				if (Atlases[j]->Cell == cell)
				{
					return Atlases[j];
				}
			}

			FGlyphAtlas *atlas = new FGlyphAtlas;
			if (atlas->Load (cell))
			{

				Atlases.Push (atlas);
				return atlas;
			}
			delete atlas;
		}
	}
	return NULL;
}

//==========================================================================
//
// FGlyphSet :: ForFont
//
//==========================================================================

FGlyphSet *FGlyphSet::ForFont (int fontHeight, int shadeMax, int scale, const BYTE *shades)
{
	if (fontHeight <= 0)
	{
		return NULL;
	}

	// The caller (DrawText) knows how many screen pixels a design pixel maps to:
	// ConsoleXfac=1 for the console, CleanXfac / CleanXfac_1 for everything else,
	// both relative to a 320x200 design (3 at 1280x720, 4 at 1920x1080).
	if (scale < 1)
	{
		scale = 1;
	}
	else if (scale > 8)
	{
		scale = 8;
	}

	for (unsigned int i = 0; i < Sets.Size (); ++i)
	{
		FGlyphSet *set = Sets[i];
		if (set->FontHeight == fontHeight && set->ShadeMax == shadeMax && set->Scale == scale
			&& memcmp (set->Shades, shades, 256) == 0)
		{
			return set;
		}
	}

	FGlyphAtlas *atlas = FindAtlas (fontHeight, scale);
	if (atlas == NULL)
	{
		return NULL;
	}

	FGlyphSet *set = new FGlyphSet (atlas, shadeMax, fontHeight, scale, shades);
	Sets.Push (set);
	return set;
}

//==========================================================================
//
// FGlyphSet :: ClearAll
//
//==========================================================================

void FGlyphSet::ClearAll ()
{
	for (unsigned int i = 0; i < Sets.Size (); ++i)
	{
		delete Sets[i];
	}
	Sets.Clear ();

	for (unsigned int i = 0; i < Atlases.Size (); ++i)
	{
		delete Atlases[i];
	}
	Atlases.Clear ();
}

//==========================================================================
//
// FGlyphSet :: GetChar
//
//==========================================================================

FTexture *FGlyphSet::GetChar (unsigned int cp, int *width)
{
	if (width != NULL)
	{
		*width = Advance;
	}

	FTexture **cached = Glyphs.CheckKey (cp);
	if (cached != NULL && *cached != NULL)
	{
		return *cached;
	}

	const FGlyphRec *rec = Atlas->Find (cp);
	if (rec == NULL)
	{
		// 图集没收录：画替换字符，至少让人看出“这里有个字”
		rec = Atlas->Find (ReplacementChar);
		if (rec == NULL)
		{
			return NULL;
		}
	}

	FGlyphTexture *tex = new FGlyphTexture (Atlas, rec->Page, rec->X, rec->Y,
		Atlas->Cell, ShadeMax, FontHeight, Scale, Shades);
	Glyphs[cp] = tex;
	Created.Push (tex);
	return tex;
}

//==========================================================================
//
// FGlyphSet :: GetCharWidth
//
// 图集里所有字形都是满宽方格，前进宽度就是缩放后的行高。
//
//==========================================================================

int FGlyphSet::GetCharWidth (unsigned int cp) const
{
	(void)cp;
	return Advance;
}

