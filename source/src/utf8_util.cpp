/*
** utf8_util.cpp
**
** Zandronum CN: minimal, dependency free UTF-8 helpers.
**
**---------------------------------------------------------------------------
**
** This file is distributed under the same license as Zandronum.
**
*/

#include "utf8_util.h"

#include <string.h>

//==========================================================================
//
// UTF8_SequenceLength
//
//==========================================================================

int UTF8_SequenceLength(unsigned char c)
{
	if (c < 0x80)
	{
		return 1;
	}
	if ((c & 0xE0) == 0xC0)
	{
		return 2;
	}
	if ((c & 0xF0) == 0xE0)
	{
		return 3;
	}
	if ((c & 0xF8) == 0xF0)
	{
		return 4;
	}
	// Continuation bytes (10xxxxxx) and 0xF8-0xFF cannot start a sequence.
	return 0;
}

//==========================================================================
//
// DecodeSequence
//
// Validates a complete sequence of 'n' bytes starting at 's'.
//
//==========================================================================

static bool DecodeSequence(const unsigned char *s, size_t avail, unsigned int *cp, int *len)
{
	const int n = UTF8_SequenceLength(s[0]);
	if (n == 0 || (size_t)n > avail)
	{
		return false;
	}

	unsigned int value;
	switch (n)
	{
	case 1:		value = s[0];			break;
	case 2:		value = s[0] & 0x1F;	break;
	case 3:		value = s[0] & 0x0F;	break;
	default:	value = s[0] & 0x07;	break;
	}

	for (int i = 1; i < n; ++i)
	{
		if (!UTF8_IsContinuation(s[i]))
		{
			return false;
		}
		value = (value << 6) | (s[i] & 0x3F);
	}

	// Reject overlong encodings, UTF-16 surrogates and values outside Unicode.
	static const unsigned int minimum[5] = { 0, 0, 0x80, 0x800, 0x10000 };
	if (value < minimum[n])
	{
		return false;
	}
	if (value > 0x10FFFF || (value >= 0xD800 && value <= 0xDFFF))
	{
		return false;
	}

	*cp = value;
	*len = n;
	return true;
}

//==========================================================================
//
// UTF8_Decode
//
//==========================================================================

int UTF8_Decode(const unsigned char *s, size_t avail, unsigned int *cp)
{
	if (s == NULL || avail == 0 || s[0] == 0)
	{
		if (cp != NULL)
		{
			*cp = 0;
		}
		return 0;
	}

	// Never look past the terminator, and never look further than one sequence.
	size_t limit = 0;
	while (limit < avail && limit < UTF8_MAX_BYTES && s[limit] != 0)
	{
		++limit;
	}

	unsigned int value;
	int len;
	if (DecodeSequence(s, limit, &value, &len))
	{
		if (cp != NULL)
		{
			*cp = value;
		}
		return len;
	}

	// Malformed input: treat the byte as Latin-1 so legacy CP-1252 text keeps
	// rendering exactly as it did before.
	if (cp != NULL)
	{
		*cp = s[0];
	}
	return 1;
}

int UTF8_Decode(const char *s, unsigned int *cp)
{
	return UTF8_Decode((const unsigned char *)s, (size_t)-1, cp);
}

//==========================================================================
//
// UTF8_Next
//
//==========================================================================

const char *UTF8_Next(const char *s)
{
	if (s == NULL || *s == 0)
	{
		return s;
	}
	return s + UTF8_CharLen(s);
}

//==========================================================================
//
// UTF8_Prev
//
//==========================================================================

const char *UTF8_Prev(const char *s, const char *start)
{
	if (s == NULL || start == NULL || s <= start)
	{
		return start;
	}

	const char *p = s - 1;
	int guard = 0;
	while (p > start && UTF8_IsContinuation((unsigned char)*p) && guard < UTF8_MAX_BYTES)
	{
		--p;
		++guard;
	}

	// Only accept the candidate if it is a complete sequence ending at s.
	unsigned int cp;
	const int used = UTF8_Decode((const unsigned char *)p, (size_t)(s - p), &cp);
	if (used == s - p)
	{
		return p;
	}
	return s - 1;
}

//==========================================================================
//
// UTF8_CharLen
//
//==========================================================================

int UTF8_CharLen(const char *s)
{
	unsigned int cp;
	return UTF8_Decode(s, &cp);
}

//==========================================================================
//
// UTF8_PrevPos
//
//==========================================================================

int UTF8_PrevPos(const char *s, int pos)
{
	if (s == NULL || pos <= 0)
	{
		return 0;
	}
	--pos;
	while (pos > 0 && UTF8_IsContinuation((unsigned char)s[pos]))
	{
		--pos;
	}
	return pos;
}

//==========================================================================
//
// UTF8_Encode
//
//==========================================================================

int UTF8_Encode(unsigned int cp, char *out)
{
	if (out == NULL || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
	{
		return 0;
	}

	if (cp < 0x80)
	{
		out[0] = (char)cp;
		return 1;
	}
	if (cp < 0x800)
	{
		out[0] = (char)(0xC0 | (cp >> 6));
		out[1] = (char)(0x80 | (cp & 0x3F));
		return 2;
	}
	if (cp < 0x10000)
	{
		out[0] = (char)(0xE0 | (cp >> 12));
		out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
		out[2] = (char)(0x80 | (cp & 0x3F));
		return 3;
	}
	out[0] = (char)(0xF0 | (cp >> 18));
	out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
	out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
	out[3] = (char)(0x80 | (cp & 0x3F));
	return 4;
}

//==========================================================================
//
// UTF8_Strlen
//
//==========================================================================

int UTF8_Strlen(const char *s)
{
	int count = 0;
	if (s == NULL)
	{
		return 0;
	}
	while (*s != 0)
	{
		s += UTF8_CharLen(s);
		++count;
	}
	return count;
}

//==========================================================================
//
// UTF8_SafeCopy
//
//==========================================================================

size_t UTF8_SafeCopy(char *dst, size_t dstsize, const char *src)
{
	if (dst == NULL || dstsize == 0)
	{
		return 0;
	}
	if (src == NULL)
	{
		dst[0] = 0;
		return 0;
	}

	size_t written = 0;
	while (*src != 0)
	{
		const int len = UTF8_CharLen(src);
		if (written + (size_t)len + 1 > dstsize)
		{
			break;
		}
		memcpy(dst + written, src, (size_t)len);
		written += (size_t)len;
		src += len;
	}
	dst[written] = 0;
	return written;
}

//==========================================================================
//
// UTF8_IsValid
//
//==========================================================================

bool UTF8_IsValid(const char *s)
{
	if (s == NULL)
	{
		return true;
	}

	const unsigned char *p = (const unsigned char *)s;
	while (*p != 0)
	{
		const int expected = UTF8_SequenceLength(*p);
		if (expected == 0)
		{
			return false;
		}

		unsigned int cp;
		const int used = UTF8_Decode(p, (size_t)-1, &cp);
		if (used != expected)
		{
			return false;
		}
		p += used;
	}
	return true;
}
