/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/str.h"
#include "common/ustr.h"
#include "common/util.h"
#include "common/endian.h"
#include "common/error.h"
#include "common/system.h"
#include "common/enc-internal.h"
#include "common/file.h"

namespace Common {

// //TODO: This is a quick and dirty converter. Refactoring needed:
// 1. Original version has an option for performing strict / nonstrict
//    conversion for the 0xD800...0xDFFF interval
// 2. Original version returns a result code. This version does NOT
//    insert 'FFFD' on errors & does not inform caller on any errors
//
// More comprehensive one lives in wintermute/utils/convert_utf.cpp
void U32String::decodeUTF8(const char *src, uint32 len) {
	ensureCapacity(len, false);

	// The String class, and therefore the Font class as well, assume one
	// character is one byte, but in this case it's actually an UTF-8
	// string with up to 4 bytes per character. To work around this,
	// convert it to an U32String before drawing it, because our Font class
	// can handle that.
	for (uint i = 0; i < len;) {
		uint32 chr = 0;
		uint num = 1;

		if ((src[i] & 0xF8) == 0xF0) {
			num = 4;
		} else if ((src[i] & 0xF0) == 0xE0) {
			num = 3;
		} else if ((src[i] & 0xE0) == 0xC0) {
			num = 2;
		}

		if (len - i >= num) {
			switch (num) {
			case 4:
				chr |= (src[i++] & 0x07) << 18;
				chr |= (src[i++] & 0x3F) << 12;
				chr |= (src[i++] & 0x3F) << 6;
				chr |= (src[i++] & 0x3F);
				break;

			case 3:
				chr |= (src[i++] & 0x0F) << 12;
				chr |= (src[i++] & 0x3F) << 6;
				chr |= (src[i++] & 0x3F);
				break;

			case 2:
				chr |= (src[i++] & 0x1F) << 6;
				chr |= (src[i++] & 0x3F);
				break;

			default:
				chr = (src[i++] & 0x7F);
				break;
			}
		} else {
			break;
		}

		operator+=(chr);
	}
}

const uint16 invalidCode = 0xFFFD;

static bool cjk_tables_loaded = false;
static const uint16 *windows932ConversionTable = 0;
static const uint16 *windows932ReverseConversionTable = 0;
static const uint16 *windows936ConversionTable = 0;
static const uint16 *windows936ReverseConversionTable = 0;
static const uint16 *windows949ConversionTable = 0;
static const uint16 *windows949ReverseConversionTable = 0;
static const uint16 *windows950ConversionTable = 0;
static uint16 *windows950ReverseConversionTable = 0;
static const uint16 *johabConversionTable = 0;
static const uint16 *johabReverseConversionTable = 0;
static const uint16 *traditional2SimplifiedChineseConversionTable = 0;

static const uint16 *loadCJKTable(File &f, int idx, size_t sz) {
	f.seek(16 + idx * 4);
	uint32 off = f.readUint32LE();
	f.seek(off);
	uint16 *res = new uint16[sz];
	f.read(res, 2 * sz);
#ifndef SCUMM_LITTLE_ENDIAN
	for (uint i = 0; i < sz; i++)
		res[i] = FROM_LE_16(res[i]);
#endif
	return res;
}

static void loadChineseT2S(File &f) {
	f.seek(16 + 5 * 4);
	uint32 off = f.readUint32LE();
	f.seek(off);
	uint16 *res = new uint16[0x10000];
	for (uint i = 0; i < 0x10000; i++) {
		res[i] = i;
	}
	uint32 num_entries = f.readUint32LE();
	for (uint i = 0; i < num_entries; i++) {
		uint16 t = f.readUint16LE();
		uint16 s = f.readUint16LE();
		res[t] = s;
	}
	traditional2SimplifiedChineseConversionTable = res;
}

static void loadCJKTables() {
	File f;

	cjk_tables_loaded = true;

	if (!f.open("encoding.dat")) {
		warning("encoding.dat is not found. Support for CJK is disabled");
		return;
	}

	if (f.size() < 16 + 3 * 4) {
		warning("encoding.dat is invalid. Support for CJK is disabled");
		return;
	}

	if (f.readUint32BE() != MKTAG('S', 'C', 'V', 'M')
	    || f.readUint32BE() != MKTAG('E', 'N', 'C', 'D')) {
		warning("encoding.dat is invalid. Support for CJK is disabled");
		return;
	}

	int ver = f.readUint32LE();
	int num_tables = f.readUint32LE();

	// Version and number of tables.
	if (ver != 0 || num_tables < 3) {
		warning("encoding.dat is of incompatible version. Support for CJK is disabled");
		return;
	}

	windows932ConversionTable = loadCJKTable(f, 0, 47 * 192);
	windows949ConversionTable = loadCJKTable(f, 1, 0x7e * 0xb2);
	windows950ConversionTable = loadCJKTable(f, 2, 89 * 157);
	if (num_tables >= 4)
		johabConversionTable = loadCJKTable(f, 3, 80 * 188);
	if (num_tables >= 5)
		windows936ConversionTable = loadCJKTable(f, 4, 126 * 190);
	if (num_tables >= 6)
		loadChineseT2S(f);
}

void releaseCJKTables() {
	cjk_tables_loaded = false;
	delete[] windows932ConversionTable;
	windows932ConversionTable = 0;
	delete[] windows932ReverseConversionTable;
	windows932ReverseConversionTable = 0;
	delete[] windows936ConversionTable;
	windows936ConversionTable = 0;
	delete[] windows936ReverseConversionTable;
	windows936ReverseConversionTable = 0;
	delete[] windows949ConversionTable;
	windows949ConversionTable = 0;
	delete[] windows949ReverseConversionTable;
	windows949ReverseConversionTable = 0;
	delete[] windows950ConversionTable;
	windows950ConversionTable = 0;
	delete[] windows950ReverseConversionTable;
	windows950ReverseConversionTable = 0;
	delete[] johabConversionTable;
	johabConversionTable = 0;
	delete[] johabReverseConversionTable;
	johabReverseConversionTable = 0;
	delete[] traditional2SimplifiedChineseConversionTable;
	traditional2SimplifiedChineseConversionTable = 0;
}

// The characters Apple added to Shift JIS, from
// https://www.unicode.org/Public/MAPPINGS/VENDORS/APPLE/JAPANESE.TXT
//
// The vertical forms in 0xeb41-0xed96 become the normal characters. Where Apple
// and Microsoft only disagree on which Unicode character a JIS one is, such as
// the wave dash, we use Microsoft's choice for both.
static const struct MacJapaneseChar {
	uint16 code;
	uint16 unicode;
} macJapaneseChars[] = {
	{ 0x8540, 0x2460 }, { 0x8541, 0x2461 }, { 0x8542, 0x2462 }, { 0x8543, 0x2463 }, { 0x8544, 0x2464 },
	{ 0x8545, 0x2465 }, { 0x8546, 0x2466 }, { 0x8547, 0x2467 }, { 0x8548, 0x2468 }, { 0x8549, 0x2469 },
	{ 0x854a, 0x246a }, { 0x854b, 0x246b }, { 0x854c, 0x246c }, { 0x854d, 0x246d }, { 0x854e, 0x246e },
	{ 0x854f, 0x246f }, { 0x8550, 0x2470 }, { 0x8551, 0x2471 }, { 0x8552, 0x2472 }, { 0x8553, 0x2473 },
	{ 0x855e, 0x2474 }, { 0x855f, 0x2475 }, { 0x8560, 0x2476 }, { 0x8561, 0x2477 }, { 0x8562, 0x2478 },
	{ 0x8563, 0x2479 }, { 0x8564, 0x247a }, { 0x8565, 0x247b }, { 0x8566, 0x247c }, { 0x8567, 0x247d },
	{ 0x8568, 0x247e }, { 0x8569, 0x247f }, { 0x856a, 0x2480 }, { 0x856b, 0x2481 }, { 0x856c, 0x2482 },
	{ 0x856d, 0x2483 }, { 0x856e, 0x2484 }, { 0x856f, 0x2485 }, { 0x8570, 0x2486 }, { 0x8571, 0x2487 },
	{ 0x857c, 0x2776 }, { 0x857d, 0x2777 }, { 0x857e, 0x2778 }, { 0x8580, 0x2779 }, { 0x8581, 0x277a },
	{ 0x8582, 0x277b }, { 0x8583, 0x277c }, { 0x8584, 0x277d }, { 0x8585, 0x277e }, { 0x8592, 0x2488 },
	{ 0x8593, 0x2489 }, { 0x8594, 0x248a }, { 0x8595, 0x248b }, { 0x8596, 0x248c }, { 0x8597, 0x248d },
	{ 0x8598, 0x248e }, { 0x8599, 0x248f }, { 0x859a, 0x2490 }, { 0x859f, 0x2160 }, { 0x85a0, 0x2161 },
	{ 0x85a1, 0x2162 }, { 0x85a2, 0x2163 }, { 0x85a3, 0x2164 }, { 0x85a4, 0x2165 }, { 0x85a5, 0x2166 },
	{ 0x85a6, 0x2167 }, { 0x85a7, 0x2168 }, { 0x85a8, 0x2169 }, { 0x85a9, 0x216a }, { 0x85aa, 0x216b },
	{ 0x85b3, 0x2170 }, { 0x85b4, 0x2171 }, { 0x85b5, 0x2172 }, { 0x85b6, 0x2173 }, { 0x85b7, 0x2174 },
	{ 0x85b8, 0x2175 }, { 0x85b9, 0x2176 }, { 0x85ba, 0x2177 }, { 0x85bb, 0x2178 }, { 0x85bc, 0x2179 },
	{ 0x85bd, 0x217a }, { 0x85be, 0x217b }, { 0x85db, 0x249c }, { 0x85dc, 0x249d }, { 0x85dd, 0x249e },
	{ 0x85de, 0x249f }, { 0x85df, 0x24a0 }, { 0x85e0, 0x24a1 }, { 0x85e1, 0x24a2 }, { 0x85e2, 0x24a3 },
	{ 0x85e3, 0x24a4 }, { 0x85e4, 0x24a5 }, { 0x85e5, 0x24a6 }, { 0x85e6, 0x24a7 }, { 0x85e7, 0x24a8 },
	{ 0x85e8, 0x24a9 }, { 0x85e9, 0x24aa }, { 0x85ea, 0x24ab }, { 0x85eb, 0x24ac }, { 0x85ec, 0x24ad },
	{ 0x85ed, 0x24ae }, { 0x85ee, 0x24af }, { 0x85ef, 0x24b0 }, { 0x85f0, 0x24b1 }, { 0x85f1, 0x24b2 },
	{ 0x85f2, 0x24b3 }, { 0x85f3, 0x24b4 }, { 0x85f4, 0x24b5 }, { 0x8640, 0x339c }, { 0x8641, 0x339f },
	{ 0x8642, 0x339d }, { 0x8643, 0x33a0 }, { 0x8644, 0x33a4 }, { 0x8645, 0xff4d }, { 0x8646, 0x33a1 },
	{ 0x8647, 0x33a5 }, { 0x8648, 0x339e }, { 0x8649, 0x33a2 }, { 0x864a, 0x338e }, { 0x864b, 0xff47 },
	{ 0x864c, 0x338f }, { 0x864d, 0x33c4 }, { 0x864e, 0x3396 }, { 0x864f, 0x3397 }, { 0x8650, 0x2113 },
	{ 0x8651, 0x3398 }, { 0x8652, 0x33b3 }, { 0x8653, 0x33b2 }, { 0x8654, 0x33b1 }, { 0x8655, 0x33b0 },
	{ 0x8656, 0x2109 }, { 0x8657, 0x33d4 }, { 0x8658, 0x33cb }, { 0x8659, 0x3390 }, { 0x865a, 0x3385 },
	{ 0x865b, 0x3386 }, { 0x865c, 0x3387 }, { 0x869b, 0x2116 }, { 0x869c, 0x33cd }, { 0x869d, 0x2121 },
	{ 0x869f, 0x2664 }, { 0x86a0, 0x2667 }, { 0x86a1, 0x2661 }, { 0x86a2, 0x2662 }, { 0x86a3, 0x2660 },
	{ 0x86a4, 0x2663 }, { 0x86a5, 0x2665 }, { 0x86a6, 0x2666 }, { 0x86b3, 0x3020 }, { 0x86b4, 0x260e },
	{ 0x86b5, 0x3004 }, { 0x86c7, 0x261e }, { 0x86c8, 0x261c }, { 0x86c9, 0x261d }, { 0x86ca, 0x261f },
	{ 0x86cb, 0x21c6 }, { 0x86cc, 0x21c4 }, { 0x86cd, 0x21c5 }, { 0x86cf, 0x21e8 }, { 0x86d0, 0x21e6 },
	{ 0x86d1, 0x21e7 }, { 0x86d2, 0x21e9 }, { 0x86d3, 0x21e8 }, { 0x86d4, 0x21e6 }, { 0x86d5, 0x21e7 },
	{ 0x86d6, 0x21e9 }, { 0x8740, 0x3230 }, { 0x8741, 0x322a }, { 0x8742, 0x322b }, { 0x8743, 0x322c },
	{ 0x8744, 0x322d }, { 0x8745, 0x322e }, { 0x8746, 0x322f }, { 0x8747, 0x3240 }, { 0x8748, 0x3237 },
	{ 0x8749, 0x3242 }, { 0x874a, 0x3243 }, { 0x874b, 0x3239 }, { 0x874c, 0x323a }, { 0x874d, 0x3231 },
	{ 0x874e, 0x323e }, { 0x874f, 0x3234 }, { 0x8750, 0x3232 }, { 0x8751, 0x323b }, { 0x8752, 0x3236 },
	{ 0x8753, 0x3233 }, { 0x8754, 0x3235 }, { 0x8755, 0x323c }, { 0x8756, 0x323d }, { 0x8757, 0x323f },
	{ 0x8758, 0x3238 }, { 0x8793, 0x32a4 }, { 0x8794, 0x32a5 }, { 0x8795, 0x32a6 }, { 0x8796, 0x32a7 },
	{ 0x8797, 0x32a8 }, { 0x8798, 0x32a9 }, { 0x8799, 0x3296 }, { 0x879a, 0x329d }, { 0x879b, 0x3298 },
	{ 0x879c, 0x329e }, { 0x879e, 0x3299 }, { 0x879f, 0x3349 }, { 0x87a0, 0x3322 }, { 0x87a1, 0x334d },
	{ 0x87a2, 0x3314 }, { 0x87a3, 0x3316 }, { 0x87a4, 0x3305 }, { 0x87a5, 0x3333 }, { 0x87a6, 0x334e },
	{ 0x87a7, 0x3303 }, { 0x87a8, 0x3336 }, { 0x87a9, 0x3318 }, { 0x87aa, 0x3315 }, { 0x87ab, 0x3327 },
	{ 0x87ac, 0x3351 }, { 0x87ad, 0x334a }, { 0x87ae, 0x3339 }, { 0x87af, 0x3357 }, { 0x87b0, 0x330d },
	{ 0x87b1, 0x3342 }, { 0x87b2, 0x3323 }, { 0x87b3, 0x3326 }, { 0x87b4, 0x333b }, { 0x87b5, 0x332b },
	{ 0x87bd, 0x3300 }, { 0x87be, 0x331e }, { 0x87bf, 0x332a }, { 0x87c0, 0x3331 }, { 0x87c1, 0x3347 },
	{ 0x87e5, 0x337e }, { 0x87e6, 0x337d }, { 0x87e7, 0x337c }, { 0x87e8, 0x337b }, { 0x87fa, 0x337f },
	{ 0x8840, 0x222e }, { 0x8841, 0x221f }, { 0x8842, 0x22bf }, { 0x8854, 0x301d }, { 0x8855, 0x301f },
	{ 0x8868, 0x3094 }, { 0x886a, 0x30f7 }, { 0x886b, 0x30f8 }, { 0x886c, 0x30f9 }, { 0x886d, 0x30fa },
	{ 0xeb41, 0x3001 }, { 0xeb42, 0x3002 }, { 0xeb50, 0xffe3 }, { 0xeb51, 0xfe33 }, { 0xeb5b, 0x30fc },
	{ 0xeb5c, 0xfe31 }, { 0xeb5d, 0x2010 }, { 0xeb60, 0x301c }, { 0xeb61, 0x2016 }, { 0xeb62, 0xff5c },
	{ 0xeb63, 0x2026 }, { 0xeb64, 0xfe30 }, { 0xeb69, 0xfe35 }, { 0xeb6a, 0xfe36 }, { 0xeb6b, 0xfe39 },
	{ 0xeb6c, 0xfe3a }, { 0xeb6d, 0xff3b }, { 0xeb6e, 0xff3d }, { 0xeb6f, 0xfe37 }, { 0xeb70, 0xfe38 },
	{ 0xeb71, 0xfe3f }, { 0xeb72, 0xfe40 }, { 0xeb73, 0xfe3d }, { 0xeb74, 0xfe3e }, { 0xeb75, 0xfe41 },
	{ 0xeb76, 0xfe42 }, { 0xeb77, 0xfe43 }, { 0xeb78, 0xfe44 }, { 0xeb79, 0xfe3b }, { 0xeb7a, 0xfe3c },
	{ 0xeb81, 0xff1d }, { 0xec9f, 0x3041 }, { 0xeca1, 0x3043 }, { 0xeca3, 0x3045 }, { 0xeca5, 0x3047 },
	{ 0xeca7, 0x3049 }, { 0xecc1, 0x3063 }, { 0xece1, 0x3083 }, { 0xece3, 0x3085 }, { 0xece5, 0x3087 },
	{ 0xecec, 0x308e }, { 0xed40, 0x30a1 }, { 0xed42, 0x30a3 }, { 0xed44, 0x30a5 }, { 0xed46, 0x30a7 },
	{ 0xed48, 0x30a9 }, { 0xed62, 0x30c3 }, { 0xed83, 0x30e3 }, { 0xed85, 0x30e5 }, { 0xed87, 0x30e7 },
	{ 0xed8e, 0x30ee }, { 0xed95, 0x30f5 }, { 0xed96, 0x30f6 },
};

// Single characters that take several Unicode characters
static const struct MacJapaneseSequence {
	uint16 code;
	uint16 unicode[5];
} macJapaneseSequences[] = {
	{ 0x8591, { '0', '.' } },
	{ 0x85ab, { 'X', 'I', 'I', 'I' } },
	{ 0x85ac, { 'X', 'I', 'V' } },
	{ 0x85ad, { 'X', 'V' } },
	{ 0x85bf, { 'x', 'i', 'i', 'i' } },
	{ 0x85c0, { 'x', 'i', 'v' } },
	{ 0x85c1, { 'x', 'v' } },
	{ 0x865d, { 'T', 'B' } },
	{ 0x869e, { 'F', 'A', 'X' } },
	{ 0x86ce, { 0x2193, 0x2191 } },
	{ 0x8791, { 0x5927, 0x20dd } },
	{ 0x8792, { 0x5c0f, 0x20dd } },
	{ 0x879d, { 0x63a7, 0x20dd } },
	{ 0x87fb, { 0x6709, 0x9650, 0x4f1a, 0x793e } },
	{ 0x87fc, { 0x8ca1, 0x56e3, 0x6cd5, 0x4eba } }
};

// The single byte characters which are the start of a pair on Windows.
// 0x5c is a yen sign in Mac fonts, but it is used as a backslash.
static uint16 macJapaneseSingleByte(uint8 c) {
	switch (c) {
	case 0x80:
		return '\\';
	case 0xa0:
		return 0x00a0;	// no-break space
	case 0xfd:
		return 0x00a9;	// copyright sign
	case 0xfe:
		return 0x2122;	// trade mark sign
	case 0xff:
		return 0x2026;	// ellipsis
	default:
		return 0;
	}
}

void U32String::decodeWindows932(const char *src, uint32 len, bool mac) {
	ensureCapacity(len, false);

	if (!cjk_tables_loaded)
		loadCJKTables();

	for (uint i = 0; i < len;) {
		uint8 high = src[i++];

		if ((high & 0x80) == 0x00) {
			operator+=(high);
			continue;
		}

		// Katakana
		if (high >= 0xa1 && high <= 0xdf) {
			operator+=(high - 0xa1 + 0xFF61);
			continue;
		}

		if (mac && macJapaneseSingleByte(high)) {
			operator+=(macJapaneseSingleByte(high));
			continue;
		}

		if (i >= len) {
			operator+=(invalidCode);
			continue;
		}

		uint8 low = src[i++];
		if (low < 0x40) {
			operator+=(invalidCode);
			continue;
		}

		if (mac && ((high >= 0x85 && high <= 0x88) || (high >= 0xeb && high <= 0xed))) {
			const uint16 code = (high << 8) | low;
			bool found = false;

			for (const MacJapaneseChar &c : macJapaneseChars) {
				if (c.code == code) {
					operator+=(c.unicode);
					found = true;
					break;
				}
			}

			for (const MacJapaneseSequence &s : macJapaneseSequences) {
				if (s.code == code) {
					for (uint j = 0; s.unicode[j]; j++)
						operator+=(s.unicode[j]);
					found = true;
					break;
				}
			}

			if (found)
				continue;
		}

		uint8 lowidx = low - 0x40;
		uint8 highidx;

		if (high >= 0x81 && high < 0x85)
			highidx = high - 0x81;
		else if (high >= 0x87 && high < 0xa0)
			highidx = high - 0x87 + 4;
		else if (high >= 0xe0 && high < 0xef)
			highidx = high - 0xe0 + 29;
		else if (high >= 0xfa && high < 0xfd)
			highidx = high - 0xfa + 44;
		else {
			operator+=(invalidCode);
			continue;
		}

		if (!windows932ConversionTable) {
			operator+=(invalidCode);
			continue;
		}

		// Main range
		uint16 val = windows932ConversionTable[highidx * 192 + lowidx];
		operator+=(val ? val : invalidCode);
	}
}

void U32String::decodeWindows936(const char *src, uint32 len) {
	ensureCapacity(len, false);

	if (!cjk_tables_loaded)
		loadCJKTables();

	for (uint i = 0; i < len;) {
		uint8 high = src[i++];

		if ((high & 0x80) == 0x00) {
			operator+=(high);
			continue;
		}

		// Euro symbol
		if (high == 0x80) {
			operator+=(0x20ac);
			continue;
		}

		if (high == 0xff) {
			operator+=(invalidCode);
			continue;
		}

		uint8 low = src[i++];
		if (low < 0x40 || low == 0x7f || low == 0xff) {
			operator+=(invalidCode);
			continue;
		}
		uint8 lowidx = low > 0x7f ? low - 0x41 : low - 0x40;
		uint8 highidx = high - 0x81;

		if (!windows936ConversionTable) {
			operator+=(invalidCode);
			continue;
		}

		uint16 val = windows936ConversionTable[highidx * 190 + lowidx];
		operator+=(val ? val : invalidCode);
	}
}

static uint16 convertUHCToUCSReal(uint8 high, uint8 low) {
	uint lowidx = 0;
	if (low >= 0x41 && low < 0x5b)
		lowidx = low - 0x41;
	else if (low >= 0x61 && low < 0x7b)
		lowidx = low - 0x61 + 0x1a;
	else if (low >= 0x81 && low < 0xff)
		lowidx = low - 0x81 + 0x1a * 2;
	else
		return 0;
	if (!windows949ConversionTable)
		return 0;
	uint16 idx = (high - 0x81) * 0xb2 + lowidx;
	return windows949ConversionTable[idx];
}

uint16 convertUHCToUCS(uint8 high, uint8 low) {
	if (!cjk_tables_loaded)
		loadCJKTables();

	return convertUHCToUCSReal(high, low);
}


void U32String::decodeWindows949(const char *src, uint32 len) {
	ensureCapacity(len, false);

	if (!cjk_tables_loaded)
		loadCJKTables();

	for (uint i = 0; i < len;) {
		uint8 high = src[i++];

		if ((high & 0x80) == 0x00) {
			operator+=(high);
			continue;
		}

		if (high == 0x80 || high == 0xff) {
			operator+=(invalidCode);
			continue;
		}

		if (i >= len) {
			operator+=(invalidCode);
			continue;
		}

		uint8 low = src[i++];
		uint16 val = convertUHCToUCSReal(high, low);

		operator+=(val ? val : invalidCode);
	}
}

void U32String::decodeWindows950(const char *src, uint32 len) {
	ensureCapacity(len, false);

	if (!cjk_tables_loaded)
		loadCJKTables();

	for (uint i = 0; i < len;) {
		uint8 high = src[i++];

		if ((high & 0x80) == 0x00) {
			operator+=(high);
			continue;
		}

		// Euro symbol
		if (high == 0x80) {
			operator+=(0x20ac);
			continue;
		}

		if (high == 0xff) {
			operator+=(invalidCode);
			continue;
		}

		if (i >= len) {
			operator+=(invalidCode);
			continue;
		}

		uint8 low = src[i++];
		uint8 lowidx = low < 0x80 ? low - 0x40 : (low - 0xa1 + 0x3f);

		// Main range
		if (high >= 0xa1 && high < 0xfa) {
			uint16 val = windows950ConversionTable ?
				windows950ConversionTable[(high - 0xa1) * 157 + lowidx] : 0;
			operator+=(val ? val : invalidCode);
			continue;
		}

		// PUA range
		if (high <= 0x8d) {
			operator+=(0xeeb8 + 157 * (high-0x81) + lowidx);
			continue;
		}
		if (high <= 0xa0) {
			operator+=(0xe311 + (157 * (high-0x8e)) + lowidx);
			continue;
		}
		if (high >= 0xfa) {
			operator+=(0xe000 + (157 * (high-0xfa)) + lowidx);
			continue;
		}
	}
}

static uint16 convertJohabToUCSReal(uint8 high, uint8 low) {
	if (high >= 0x84 && high < 0xD4)
		high -= 0x84;
	else
		return 0;

	if (low >= 0x41 && low < 0x7F)
		low -= 0x41;
	else if (low >= 0x81 && low < 0xFF)
		low -= (0x81 - (0x7F - 0x41));
	else
		return 0;

	if (!johabConversionTable)
		return 0;

	uint16 idx = high * 188 + low;
	return johabConversionTable[idx];
}

void U32String::decodeJohab(const char *src, uint32 len) {
	ensureCapacity(len, false);

	if (!cjk_tables_loaded)
		loadCJKTables();

	for (uint i = 0; i < len;) {
		uint8 high = src[i++];

		if ((high & 0x80) == 0x00) {
			operator+=(high);
			continue;
		}

		if (high == 0x80 || high == 0xff) {
			operator+=(invalidCode);
			continue;
		}

		if (i >= len) {
			operator+=(invalidCode);
			continue;
		}

		uint8 low = src[i++];
		uint16 val = convertJohabToUCSReal(high, low);

		operator+=(val ? val : invalidCode);
	}
}


StringEncodingResult String::encodeWindows932(const U32String &src, bool mac, char errorChar) {
	StringEncodingResult encodingResult = kStringEncodingResultSucceeded;

	ensureCapacity(src.size() * 2, false);

	if (!cjk_tables_loaded)
		loadCJKTables();

	if (!windows932ReverseConversionTable && windows932ConversionTable) {
		uint16 *rt = new uint16[0x10000]();
		for (uint highidx = 0; highidx < 47; highidx++) {
			uint8 high = 0;
			if (highidx < 4)
				high = highidx + 0x81;
			else if (highidx < 29)
				high = highidx + 0x87 - 4;
			else if (highidx < 44)
				high = highidx + 0xe0 - 29;
			else
				high = highidx + 0xfa - 44;

			for (uint lowidx = 0; lowidx < 192; lowidx++) {
				uint8 low = lowidx + 0x40;
				uint16 unicode = windows932ConversionTable[highidx * 192 + lowidx];

				// Some characters are in the table more than once. Windows uses
				// the first one, but avoids the NEC selected extensions in 0xed
				// and 0xee.
				uint8 oldHigh = rt[unicode] >> 8;
				if (oldHigh && oldHigh != 0xed && oldHigh != 0xee)
					continue;

				rt[unicode] = (high << 8) | low;
			}
		}
		windows932ReverseConversionTable = rt;
	}

	for (uint i = 0; i < src.size();) {
		uint32 point = src[i++];

		if (point < 0x80) {
			operator+=(point);
			continue;
		}

		// Katakana
		if (point >= 0xff61 && point <= 0xff9f) {
			operator+=(0xa1 + (point - 0xFF61));
			continue;
		}

		if (point > 0x10000) {
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
			continue;
		}

		if (mac) {
			uint8 single = 0;
			for (uint c = 0xa0; c <= 0xff && !single; c++) {
				if (macJapaneseSingleByte(c) == point && point != 0x2026)	// the ellipsis is 0x8163
					single = c;
			}
			if (single) {
				operator+=(single);
				continue;
			}

			// Use Apple's additions only for what isn't in Shift JIS proper
			uint8 high = windows932ReverseConversionTable ? windows932ReverseConversionTable[point] >> 8 : 0;
			if (!high || high == 0x87 || high >= 0xeb) {
				uint16 code = 0;
				for (const MacJapaneseChar &c : macJapaneseChars) {
					if (c.unicode == point) {
						code = c.code;
						break;
					}
				}

				if (code) {
					operator+=(code >> 8);
					operator+=(code & 0xff);
				} else {
					operator+=(errorChar);
					encodingResult = kStringEncodingResultHasErrors;
				}
				continue;
			}
		}

		if (!windows932ReverseConversionTable) {
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
			continue;
		}

		uint16 rev = windows932ReverseConversionTable[point];
		if (rev != 0) {
			operator+=(rev >> 8);
			operator+=(rev & 0xff);
			continue;
		}

		// This codepage contains cyrillic, so no need to transliterate

		operator+=(errorChar);
		encodingResult = kStringEncodingResultHasErrors;
		continue;
	}

	return encodingResult;
}

StringEncodingResult String::encodeWindows936(const U32String &src, char errorChar) {
	StringEncodingResult encodingResult = kStringEncodingResultSucceeded;

	ensureCapacity(src.size() * 2, false);

	if (!cjk_tables_loaded)
		loadCJKTables();

	if (!windows936ReverseConversionTable && windows936ConversionTable) {
		uint16 *rt = new uint16[0x10000]();
		for (uint highidx = 0; highidx < 190; highidx++) {
			uint8 high = highidx + 0x81;
			for (uint lowidx = 0; lowidx < 192; lowidx++) {
				uint8 low = lowidx + 0x40;
				if (low >= 0x7f)
					low++;
				uint16 unicode = windows936ConversionTable[highidx * 190 + lowidx];

				rt[unicode] = (high << 8) | low;
			}
		}
		windows936ReverseConversionTable = rt;
	}

	for (uint i = 0; i < src.size();) {
		uint32 point = src[i++];

		if (point < 0x80) {
			operator+=(point);
			continue;
		}

		if (point > 0x10000) {
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
			continue;
		}

		if (!windows936ReverseConversionTable) {
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
			continue;
		}

		uint16 rev = windows936ReverseConversionTable[point];
		if (rev != 0) {
			operator+=(rev >> 8);
			operator+=(rev & 0xff);
			continue;
		}

		// This codepage contains cyrillic, so no need to transliterate

		operator+=(errorChar);
		encodingResult = kStringEncodingResultHasErrors;
		continue;
	}

	return encodingResult;
}

StringEncodingResult String::encodeWindows949(const U32String &src, char errorChar) {
	StringEncodingResult encodingResult = kStringEncodingResultSucceeded;

	ensureCapacity(src.size() * 2, false);

	if (!cjk_tables_loaded)
		loadCJKTables();

	if (!windows949ReverseConversionTable && windows949ConversionTable) {
		uint16 *rt = new uint16[0x10000]();

		for (uint lowidx = 0; lowidx < 0xb2; lowidx++) {
			uint8 low = 0;
			if (lowidx < 0x1a)
				low = 0x41 + lowidx;
			else if (lowidx < 0x1a * 2)
				low = 0x61 + lowidx - 0x1a;
			else
				low = 0x81 + lowidx - 0x1a * 2;

			for (uint highidx = 0; highidx < 0x7e; highidx++) {
				uint8 high = highidx + 0x81;
				uint16 unicode = windows949ConversionTable[highidx * 0xb2 + lowidx];

				rt[unicode] = (high << 8) | low;
			}
		}

		windows949ReverseConversionTable = rt;
	}

	for (uint i = 0; i < src.size();) {
		uint32 point = src[i++];

		if (point < 0x80) {
			operator+=(point);
			continue;
		}

		if (point > 0x10000 || !windows949ReverseConversionTable) {
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
			continue;
		}

		uint16 rev = windows949ReverseConversionTable[point];
		if (rev == 0) {
			// This codepage contains cyrillic, so no need to transliterate
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
			continue;
		}

		operator+=(rev >> 8);
		operator+=(rev & 0xff);
	}

	return encodingResult;
}

static const char g_cyrillicTransliterationTable[] = {
	' ', 'E', 'D', 'G', 'E', 'Z', 'I', 'I', 'J', 'L', 'N', 'C', 'K', 'I', 'U', 'D',
	'A', 'B', 'V', 'G', 'D', 'E', 'Z', 'Z', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
	'R', 'S', 'T', 'U', 'F', 'H', 'C', 'C', 'S', 'S', '\"', 'Y', '\'', 'E', 'U', 'A',
	'a', 'b', 'v', 'g', 'd', 'e', 'z', 'z', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p',
	'r', 's', 't', 'u', 'f', 'h', 'c', 'c', 's', 's', '\"', 'y', '\'', 'e', 'u', 'a',
	'e', 'e', 'd', 'g', 'e', 'z', 'i', 'i', 'j', 'l', 'n', 'c', 'k', 'i', 'u', 'd',
};

StringEncodingResult String::translitChar(U32String::value_type point, char errorChar) {
	if (point == 0xa0) {
		operator+=(' ');
		return kStringEncodingResultSucceeded;
	}

	if (point == 0xad) {
		operator+=('-');
		return kStringEncodingResultSucceeded;
	}

	if (point == 0x2116) {
		operator+=('N');
		return kStringEncodingResultSucceeded;
	}

	if (point >= 0x401 && point <= 0x45f) {
		operator+=(g_cyrillicTransliterationTable[point - 0x400]);
		return kStringEncodingResultSucceeded;
	}

	operator+=(errorChar);
	return kStringEncodingResultHasErrors;
}

StringEncodingResult String::encodeWindows950(const U32String &src, bool transliterate, char errorChar) {
	StringEncodingResult encodingResult = kStringEncodingResultSucceeded;

	ensureCapacity(src.size() * 2, false);

	if (!cjk_tables_loaded)
		loadCJKTables();

	if (!windows950ReverseConversionTable && windows950ConversionTable) {
		uint16 *rt = new uint16[0x10000]();

		for (uint lowidx = 0; lowidx < 157; lowidx++) {
			uint8 low = 0;
			if (lowidx < 0x3f)
				low = 0x40 + lowidx;
			else
				low = 0xa1 + lowidx - 0x3f;

			for (uint highidx = 0; highidx < 89; highidx++) {
				uint8 high = highidx + 0xa1;
				uint16 unicode = windows950ConversionTable[highidx * 157 + lowidx];

				rt[unicode] = (high << 8) | low;
			}
		}

		windows950ReverseConversionTable = rt;
	}

	for (uint i = 0; i < src.size();) {
		uint32 point = src[i++];

		if (point < 0x80) {
			operator+=(point);
			continue;
		}

		if (point > 0x10000) {
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
			continue;
		}

		// Euro symbol
		if (point == 0x20ac) {
			operator+=((char) 0x80);
			continue;
		}

		if (!windows950ReverseConversionTable) {
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
			continue;
		}

		uint16 rev = windows950ReverseConversionTable[point];
		if (rev != 0) {
			operator+=(rev >> 8);
			operator+=(rev & 0xff);
			continue;
		}

		// PUA range
		if (point >= 0xe000 && point <= 0xf848) {
			byte lowidx = 0, high = 0, low = 0;
			if (point <= 0xe310) {
				high = (point - 0xe000) / 157 + 0xfa;
				lowidx = (point - 0xe000) % 157;
			} else if (point <= 0xeeb7) {
				high = (point - 0xe311) / 157 + 0x8e;
				lowidx = (point - 0xe311) % 157;
			} else if (point <= 0xf6b0) {
				high = (point - 0xeeb8) / 157 + 0x81;
				lowidx = (point - 0xeeb8) % 157;
			} else {
				high = (point - 0xf672) / 157 + 0xc6;
				lowidx = (point - 0xf672) % 157;
			}

			if (lowidx <= 0x3e)
				low = 0x40 + lowidx;
			else
				low = 0x62 + lowidx;

			operator+=(high);
			operator+=(low);
			windows950ReverseConversionTable[point] = (high << 8) | low;
			continue;
		}

		if (transliterate) {
			StringEncodingResult translitResult = translitChar(point, errorChar);
			if (translitResult != kStringEncodingResultSucceeded)
				encodingResult = translitResult;
			continue;
		}

		operator+=(errorChar);
		encodingResult = kStringEncodingResultHasErrors;
		continue;
	}

	return encodingResult;
}

StringEncodingResult String::encodeJohab(const U32String &src, char errorChar) {
	StringEncodingResult encodingResult = kStringEncodingResultSucceeded;

	ensureCapacity(src.size() * 2, false);

	if (!cjk_tables_loaded)
		loadCJKTables();

	if (!johabReverseConversionTable && johabConversionTable) {
		uint16 *rt = new uint16[0x10000]();
		for (uint lowidx = 0; lowidx < 188; lowidx++) {
			uint8 low = 0;
			if (lowidx < (0x7F - 0x41))
				low = 0x41 + lowidx;
			else
				low = 0x81 + lowidx - (0x7F - 0x41);

			for (uint highidx = 0; highidx < 80; highidx++) {
				uint8 high = highidx + 0x84;
				uint16 unicode = johabConversionTable[highidx * 188 + lowidx];
				rt[unicode] = (high << 8) | low;
			}
		}
		johabReverseConversionTable = rt;
	}

	for (uint i = 0; i < src.size();) {
		uint32 point = src[i++];

		if (point < 0x80) {
			operator+=(point);
			continue;
		}

		if (point > 0x10000 || !johabReverseConversionTable) {
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
			continue;
		}

		uint16 rev = johabReverseConversionTable[point];
		if (rev == 0) {
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
			continue;
		}

		operator+=(rev >> 8);
		operator+=(rev & 0xff);
	}

	return encodingResult;
}

// //TODO: This is a quick and dirty converter. Refactoring needed:
// 1. Original version has an option for performing strict / nonstrict
//    conversion for the 0xD800...0xDFFF interval
// 2. Original version returns a result code. This version inserts '0xFFFD' if
//    character does not fit in 4 bytes & does not inform caller on any errors
//
// More comprehensive one lives in wintermute/utils/convert_utf.cpp
StringEncodingResult String::encodeUTF8(const U32String &src, char errorChar) {
	ensureCapacity(src.size(), false);
	static const uint8 firstByteMark[5] = { 0x00, 0x00, 0xC0, 0xE0, 0xF0 };
	char writingBytes[5] = {0x00, 0x00, 0x00, 0x00, 0x00};

	uint i = 0;
	while (i < src.size()) {
		unsigned short bytesToWrite = 0;
		const uint32 byteMask = 0xBF;
		const uint32 byteMark = 0x80;

		uint32 ch = src[i++];
		if (ch < (uint32)0x80) {
			bytesToWrite = 1;
		} else if (ch < (uint32)0x800) {
			bytesToWrite = 2;
		} else if (ch < (uint32)0x10000) {
			bytesToWrite = 3;
		} else if (ch <= 0x0010FFFF) {
			bytesToWrite = 4;
		} else {
			bytesToWrite = 3;
			ch = invalidCode;
		}

		char *pBytes = writingBytes + (4 - bytesToWrite);

		switch (bytesToWrite) {
		case 4:
			pBytes[3] = (char)((ch | byteMark) & byteMask);
			ch >>= 6;
			// fallthrough
		case 3:
			pBytes[2] = (char)((ch | byteMark) & byteMask);
			ch >>= 6;
			// fallthrough
		case 2:
			pBytes[1] = (char)((ch | byteMark) & byteMask);
			ch >>= 6;
			// fallthrough
		case 1:
			pBytes[0] = (char)(ch | firstByteMark[bytesToWrite]);
			break;
		default:
			break;
		}

		operator+=(pBytes);
	}

	return kStringEncodingResultSucceeded;
}

#define decodeUTF16Template(suffix, read)				\
Common::U32String U32String::decodeUTF16 ## suffix (const uint16 *start, uint len) {	\
	const uint16 *ptr = start;					\
	Common::U32String dst;						\
	dst.ensureCapacity(len, false);					\
									\
	while (len > 0) {						\
		uint16 c = read(ptr++);					\
		len--;							\
		if (c >= 0xD800 && c <= 0xDBFF && len > 0) {		\
			uint16 low = read(ptr);				\
			if (low >= 0xDC00 && low <= 0xDFFF) {		\
				/* low is OK, we can advance pointer */	\
				ptr++; len--;				\
				dst += ((c & 0x3ff) << 10)		\
					| (low & 0x3ff);		\
			} else {					\
				dst += invalidCode;			\
			}						\
			continue;					\
		}							\
									\
		if (c >= 0xD800 && c <= 0xDFFF) {			\
			dst += invalidCode;				\
			continue;					\
		}							\
		dst += c;						\
	}								\
									\
	return dst;							\
}

decodeUTF16Template(BE, READ_BE_UINT16)
decodeUTF16Template(LE, READ_LE_UINT16)
decodeUTF16Template(Native, READ_UINT16)

#define encodeUTF16Template(suffix, write)				\
uint16 *U32String::encodeUTF16 ## suffix (uint *len) const {		\
	uint16 *out = new uint16[_size * 2 + 1];			\
	uint16 *ptr = out;						\
									\
	for (uint i = 0; i < _size; i++) {				\
		uint32 c = _str[i];					\
		if (c < 0x10000) {					\
			write(ptr++, c);				\
			continue;					\
		}							\
		write (ptr++, 0xD800 | ((c >> 10) & 0x3ff));		\
		write (ptr++, 0xDC00 | (c & 0x3ff));			\
	}								\
									\
	write(ptr, 0);							\
	if (len)							\
		*len = ptr - out;					\
									\
	return out;							\
}

encodeUTF16Template(BE, WRITE_BE_UINT16)
encodeUTF16Template(LE, WRITE_LE_UINT16)
encodeUTF16Template(Native, WRITE_UINT16)

// Upper bound on unicode codepoint in any single-byte encoding. Must be divisible by 0x100 and be strictly above large codepoint
static const int kMaxCharSingleByte = 0x3000;

static const uint16 *
getConversionTable(CodePage page) {
	switch (page) {
	case kWindows1250:
		return kWindows1250ConversionTable;
	case kWindows1251:
		return kWindows1251ConversionTable;
	case kWindows1252:
		return kWindows1252ConversionTable;
	case kWindows1253:
		return kWindows1253ConversionTable;
	case kWindows1254:
		return kWindows1254ConversionTable;
	case kWindows1255:
		return kWindows1255ConversionTable;
	case kWindows1256:
		return kWindows1256ConversionTable;
	case kWindows1257:
		return kWindows1257ConversionTable;
	case kMacCentralEurope:
		return kMacCentralEuropeConversionTable;
	case kMacRoman:
		return kMacRomanConversionTable;
	case kISO8859_1:
		return kLatin1ConversionTable;
	case kISO8859_2:
		return kLatin2ConversionTable;
	case kISO8859_5:
		return kISO5ConversionTable;
	case kDos850:
		return kDos850ConversionTable;
	case kDos852:
		return kDos852ConversionTable;
	case kDos862:
		return kDos862ConversionTable;
	case kDos866:
		return kDos866ConversionTable;
	case kASCII:
		return kASCIIConversionTable;

	case kCodePageInvalid:
	// Multibyte encodings. Can't be represented in simple table way
	case kUtf8:
	case kWindows932:
	case kWindows936:
	case kWindows949:
	case kWindows950:
	case kJohab:
	case kMacJapanese:
		return nullptr;
	}
	return nullptr;
}

struct ReverseTablePrefixTreeLevel1 {
	struct ReverseTablePrefixTreeLevel2 *next[kMaxCharSingleByte / 0x100];
	bool valid;
};

struct ReverseTablePrefixTreeLevel2 {
	uint8 end[256];

	ReverseTablePrefixTreeLevel2() {
		memset(end, 0, sizeof(end));
	}
};

ReverseTablePrefixTreeLevel1 reverseTables[kLastEncoding + 1];

static const ReverseTablePrefixTreeLevel1 *
getReverseConversionTable(CodePage page) {
	if (reverseTables[page].valid)
		return &reverseTables[page];
	const uint16 *conversionTable = getConversionTable(page);
	if (!conversionTable)
		return nullptr;
	reverseTables[page].valid = true;
	for (uint i = 0; i < 0x80; i++) {
		uint32 c = conversionTable[i];
		if (c == 0 || c >= kMaxCharSingleByte)
			continue;
		if (!reverseTables[page].next[c >> 8]) {
			reverseTables[page].next[c >> 8] = new ReverseTablePrefixTreeLevel2();
		}

		reverseTables[page].next[c >> 8]->end[c&0xff] = i | 0x80;
	}

	return &reverseTables[page];
}

void U32String::decodeOneByte(const char *src, uint32 len, CodePage page) {
	const uint16 *conversionTable = getConversionTable(page);

	if (conversionTable == nullptr) {
		conversionTable = kASCIIConversionTable;
	}

	ensureCapacity(len, false);

	for (uint i = 0; i < len; ++i) {
		if ((src[i] & 0x80) == 0) {
			operator+=(src[i]);
			continue;
		}

		uint16 val = conversionTable[src[i] & 0x7f];
		operator+=(val ? val : invalidCode);
	}
}

StringEncodingResult String::encodeOneByte(const U32String &src, CodePage page, bool transliterate, char errorChar) {
	StringEncodingResult encodingResult = kStringEncodingResultSucceeded;

	const ReverseTablePrefixTreeLevel1 *conversionTable =
		getReverseConversionTable(page);

	ensureCapacity(src.size(), false);

	if (conversionTable == nullptr) {
		for (uint i = 0; i < src.size(); ++i) {
			uint32 c = src[i];
			if (c <= 0x7F) {
				operator+=((char)c);
				continue;
			}

			if (transliterate) {
				StringEncodingResult translitResult = translitChar(c, errorChar);
				if (translitResult != kStringEncodingResultSucceeded)
					encodingResult = translitResult;
			} else {
				operator+=(errorChar);
				encodingResult = kStringEncodingResultHasErrors;
			}
		}
		return encodingResult;
	}

	for (uint i = 0; i < src.size(); ++i) {
		uint32 c = src[i];
		if (c <= 0x7F) {
			operator+=((char)c);
			continue;
		}

		if (c >= kMaxCharSingleByte)
			continue;
		ReverseTablePrefixTreeLevel2 *l2 = conversionTable->next[c>>8];
		unsigned char uc = l2 ? l2->end[c&0xff] : 0;
		if (uc != 0) {
			operator+=((char)uc);
			continue;
		}

		if (transliterate) {
			StringEncodingResult translitResult = translitChar(c, errorChar);
			if (translitResult != kStringEncodingResultSucceeded)
				encodingResult = translitResult;
		} else {
			operator+=(errorChar);
			encodingResult = kStringEncodingResultHasErrors;
		}
	}

	return encodingResult;
}

StringEncodingResult String::encodeInternal(const U32String &src, CodePage page, char errorChar) {
	switch(page) {
	case kUtf8:
		return encodeUTF8(src, errorChar);
	case kWindows932:
		return encodeWindows932(src, false, errorChar);
	case kMacJapanese:
		return encodeWindows932(src, true, errorChar);
	case kWindows936:
		return encodeWindows936(src, errorChar);
	case kWindows949:
		return encodeWindows949(src, errorChar);
	case kWindows950:
		return encodeWindows950(src, true, errorChar);
	case kJohab:
		return encodeJohab(src, errorChar);
	default:
		return encodeOneByte(src, page, true, errorChar);
	}
}

U32String convertToU32String(const char *str, CodePage page) {
	return String(str).decode(page);
}

U32String convertUtf8ToUtf32(const String &str) {
	return str.decode(kUtf8);
}

String convertFromU32String(const U32String &string, CodePage page) {
	return string.encode(page);
}

String convertUtf32ToUtf8(const U32String &u32str) {
	return u32str.encode(kUtf8);
}

void U32String::decodeInternal(const char *str, uint32 len, CodePage page) {
	assert(str);

	_storage[0] = 0;
	_size = 0;

	switch(page) {
	case kUtf8:
		decodeUTF8(str, len);
		break;
	case kWindows932:
		decodeWindows932(str, len, false);
		break;
	case kMacJapanese:
		decodeWindows932(str, len, true);
		break;
	case kWindows936:
		decodeWindows936(str, len);
		break;
	case kWindows949:
		decodeWindows949(str, len);
		break;
	case kWindows950:
		decodeWindows950(str, len);
		break;
	case kJohab:
		decodeJohab(str, len);
		break;
	default:
		decodeOneByte(str, len, page);
		break;
	}
}

U32String String::decode(CodePage page) const {
	if (page == kCodePageInvalid ||
			page > kLastEncoding) {
		error("Invalid codepage");
	}

	U32String unicodeString;
	unicodeString.decodeInternal(_str, _size, page);
	return unicodeString;
}

String U32String::encode(CodePage page) const {
	String string;
	(void)encode(string, page, '?');
	return string;
}

StringEncodingResult U32String::encode(String &outString, CodePage page, char errorChar) const {
	if (page == kCodePageInvalid ||
			page > kLastEncoding) {
		error("Invalid codepage");
	}

	return outString.encodeInternal(*this, page, errorChar);
}

U32String U32String::transcodeChineseT2S() const {
	if (!cjk_tables_loaded)
		loadCJKTables();

	if (!traditional2SimplifiedChineseConversionTable)
		return *this;

	U32String simplified;
	for (uint32 i = 0; i < size(); i++) {
		uint32 ch = _str[i];
		if (ch >= 0x10000)
			simplified += ch;
		else
			simplified += traditional2SimplifiedChineseConversionTable[ch];
	}
	return simplified;
}

} // End of namespace Common
