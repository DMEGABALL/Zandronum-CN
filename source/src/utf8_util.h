/*
** utf8_util.h
**
** Zandronum CN: minimal, dependency free UTF-8 helpers.
**
** The engine's text pipeline is byte oriented (FFont, DCanvas::DrawTextV,
** V_BreakLines, chat buffer, ...). These helpers let that code walk text by
** code point instead of by byte without pulling in engine headers.
**
** Decoding is strict on purpose. Anything that is not a well formed UTF-8
** sequence is treated as a single Latin-1 byte, which keeps all of the
** existing CP-1252 content in mods rendering exactly like before.
**
**---------------------------------------------------------------------------
**
** This file is distributed under the same license as Zandronum.
**
*/

#ifndef UTF8_UTIL_H
#define UTF8_UTIL_H

#include <stddef.h>

// Maximum bytes a single code point can occupy in UTF-8.
#define UTF8_MAX_BYTES 4

// Length of the UTF-8 sequence introduced by 'c', or 0 if 'c' cannot start a
// sequence. Only looks at the lead byte; use UTF8_Decode for full validation.
int UTF8_SequenceLength(unsigned char c);

// True if the byte is a UTF-8 continuation byte (10xxxxxx).
inline bool UTF8_IsContinuation(unsigned char c)
{
	return (c & 0xC0) == 0x80;
}

// Decode one code point from 's', reading at most 'avail' bytes and never past
// a NUL terminator.
//
// Returns the number of bytes consumed (>= 1), or 0 when 's' points at a NUL
// terminator. On success *cp receives the code point. If the sequence is
// malformed (truncated, overlong, surrogate, > U+10FFFF) exactly one byte is
// consumed and *cp receives its Latin-1 value.
int UTF8_Decode(const unsigned char *s, size_t avail, unsigned int *cp);

// NUL terminated convenience wrapper around UTF8_Decode.
int UTF8_Decode(const char *s, unsigned int *cp);

// Advance one code point (never past the NUL terminator).
const char *UTF8_Next(const char *s);

// Step back one code point, stopping at 'start'. Safe to call with s == start.
const char *UTF8_Prev(const char *s, const char *start);

// Byte length of the code point starting at 's' (1 for a malformed byte,
// 0 at the NUL terminator).
int UTF8_CharLen(const char *s);

// Step back one code point from byte index 'pos' in 's'. Returns the new
// index (always < pos, never negative). Used by the console/chat line editors,
// where the cursor is a byte offset that must stay on a code point boundary.
int UTF8_PrevPos(const char *s, int pos);

// Encode 'cp' into 'out' (at least UTF8_MAX_BYTES bytes available).
// Returns the number of bytes written, or 0 if 'cp' is not encodable.
int UTF8_Encode(unsigned int cp, char *out);

// Number of code points in a NUL terminated string.
int UTF8_Strlen(const char *s);

// Copy 'src' into 'dst' (capacity 'dstsize' including the terminator) without
// splitting a multi byte sequence. Returns the number of bytes written,
// excluding the terminator.
size_t UTF8_SafeCopy(char *dst, size_t dstsize, const char *src);

// True if the string is valid UTF-8 from start to the NUL terminator.
bool UTF8_IsValid(const char *s);

#endif // UTF8_UTIL_H
