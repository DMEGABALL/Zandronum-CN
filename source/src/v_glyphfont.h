/*
** v_glyphfont.h
**
** 中文点阵字形回退（CJK glyph fallback）。
**
** 引擎原有的 FFont 只能处理单字节字符：每个字形是 Chars[] 里的一个
** FTexture。中文码点远超 256，因此这里另立一套“稀疏字形表”：
**
**   - 字形数据来自 pk3 中的 CNF<size>IDX（索引）与 CNF<size>P<n>（图集页）
**   - 每个字号一份图集，运行时选与字体行高最接近的一份，再按比例缩放
**   - 字形纹理按需生成，像素值直接落在 FFont 的重映射表下标区间内，
**     所以文字颜色、CR_UNTRANSLATED、控制台配色都照常生效
**
** 图集格式见 tools/fontgen/gen-cnfont.ps1 的注释。
**
**---------------------------------------------------------------------------
**
** This file is distributed under the same license as Zandronum.
**
*/

#ifndef V_GLYPHFONT_H
#define V_GLYPHFONT_H

#include "doomtype.h"
#include "tarray.h"

class FTexture;
class FGlyphAtlas;
class FGlyphTexture;

//==========================================================================
//
// 一组字形：同一字号 + 同一明暗级数（对应某个 FFont 的 ActiveColors）。
//
// 由 FFont 按需创建并缓存，不同字体可以共享同一组（只要行高和色阶一致）。
//
//==========================================================================

class FGlyphSet
{
public:
	// fontHeight：目标字体的行高（FFont::GetHeight()）
	// shadeMax：满覆盖像素映射到的重映射下标，通常是 ActiveColors - 1
	// scale：绘制时的像素倍率（CleanXfac / CleanXfac_1，控制台为 1），
	//        用来挑一份格子大小正好等于 fontHeight * scale 的图集，实现 1:1 采样。
	// 没有可用的字形图集时返回 NULL。
	static FGlyphSet *ForFont (int fontHeight, int shadeMax, int scale, const BYTE *shades);

	// 释放全部字形缓存（换 WAD、关闭视频时调用）
	static void ClearAll ();

	// 取字形纹理。*width 返回前进宽度（已按目标行高缩放）。
	// 图集里没有的码点会回退到替换字形；连替换字形都没有时返回 NULL。
	FTexture *GetChar (unsigned int cp, int *width);

	// 只查前进宽度，不生成纹理（自动换行时用得很多）
	int GetCharWidth (unsigned int cp) const;

private:
	FGlyphSet (const FGlyphAtlas *atlas, int shadeMax, int fontHeight, int scale, const BYTE *shades);
	~FGlyphSet ();

	const FGlyphAtlas *Atlas;
	const int ShadeMax;
	const int FontHeight;
	const int Scale;					// 取图集时使用的 CleanXfac（控制台固定 1）
	BYTE Shades[256];					// 亮度排序后的调色板下标（1=最暗）
	int Advance;						// 缩放后的单字前进宽度

	TMap<unsigned int, FTexture *> Glyphs;
	TArray<FTexture *> Created;

	static TArray<FGlyphSet *> Sets;
	static TArray<FGlyphAtlas *> Atlases;

	static FGlyphAtlas *FindAtlas (int fontHeight, int scale);

	friend class FGlyphTexture;
};

#endif // V_GLYPHFONT_H
