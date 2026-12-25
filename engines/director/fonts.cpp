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

#include "common/archive.h"
#include "common/compression/unzip.h"
#include "common/substream.h"

#include "graphics/fonts/macfont.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/pfr1.h"

namespace Director {

// Line heights of the common Windows TrueType fonts in Windows Director,
// D4 to D7, by size. Windows sets a size of n points at n pixels per em,
// and Director gives a line the font's hinted height at that size (its
// VDMX record) plus its line gap, rounded, plus one pixel: T_FONT01 in
// D7 matches all four fonts at 8 to 36 points, and so do the heights D4
// stores in STXT. The Mac fonts the font map puts in their place have
// other heights, so lines and fields take these.
static const struct WinFontLineHeights {
	const char *name;
	byte heights[128];
} winFontLineHeights[] = {
	{ "Arial", {
		  0,   3,   4,   5,   6,   8,   9,  10,  11,  13,  14,  15,  16,  17,  17,  18,
		 20,  21,  23,  24,  25,  26,  27,  28,  29,  30,  33,  34,  34,  35,  37,  37,
		 38,  40,  41,  42,  43,  44,  45,  46,  47,  49,  49,  51,  52,  52,  55,  56,
		 58,  59,  60,  61,  63,  63,  64,  66,  68,  68,  69,  69,  70,  71,  72,  74,
		 75,  76,  77,  78,  79,  80,  82,  83,  84,  85,  85,  86,  87,  91,  91,  92,
		 93,  95,  95,  96,  98, 100, 100, 101, 103, 104, 103, 105, 107, 108, 108, 110,
		111, 112, 113, 115, 116, 117, 119, 119, 120, 122, 123, 124, 125, 127, 128, 128,
		130, 131, 133, 133, 135, 136, 137, 138, 139, 141, 142, 142, 143, 144, 146, 146,
	} },
	{ "Courier New", {
		  0,   3,   4,   5,   7,   8,   8,  10,   9,  13,  13,  15,  16,  17,  18,  18,
		 19,  21,  21,  22,  23,  24,  25,  26,  28,  30,  30,  31,  32,  33,  34,  34,
		 37,  37,  38,  40,  40,  40,  41,  43,  43,  45,  46,  47,  48,  48,  50,  51,
		 51,  52,  54,  57,  58,  59,  60,  61,  61,  63,  63,  64,  66,  67,  68,  69,
		 70,  71,  72,  72,  74,  75,  76,  77,  78,  79,  80,  81,  82,  82,  84,  86,
		 86,  87,  88,  89,  90,  90,  94,  96,  96,  97,  99,  99, 100, 100, 102, 103,
		104, 106, 107, 107, 108, 110, 110, 111, 111, 114, 115, 115, 117, 118, 118, 119,
		120, 121, 123, 124, 125, 126, 126, 128, 130, 131, 132, 134, 135, 136, 137, 138,
	} },
	{ "Times New Roman", {
		  0,   3,   4,   5,   6,   8,   9,  10,  11,  13,  13,  15,  17,  17,  18,  19,
		 21,  21,  22,  23,  24,  25,  27,  28,  29,  31,  31,  33,  35,  35,  36,  37,
		 38,  39,  41,  42,  44,  45,  46,  46,  49,  50,  51,  52,  54,  55,  56,  56,
		 58,  59,  60,  60,  63,  64,  64,  65,  67,  68,  70,  71,  72,  73,  74,  75,
		 77,  78,  79,  80,  81,  82,  84,  85,  85,  87,  88,  89,  90,  92,  93,  94,
		 94,  96,  98,  99, 100, 102, 103, 103, 105, 106, 108, 108, 109, 110, 112, 113,
		114, 115, 116, 117, 119, 120, 121, 122, 123, 123, 127, 128, 129, 129, 131, 132,
		133, 134, 136, 137, 137, 138, 139, 142, 142, 143, 144, 146, 146, 148, 149, 150,
	} },
	{ "Verdana", {
		  0,   4,   5,   6,   7,   9,  10,  11,  11,  13,  13,  14,  15,  17,  18,  19,
		 19,  21,  23,  24,  26,  26,  27,  29,  30,  32,  33,  33,  35,  36,  37,  39,
		 39,  41,  42,  43,  45,  46,  47,  48,  49,  50,  52,  53,  54,  55,  56,  58,
		 60,  60,  61,  62,  63,  66,  66,  67,  68,  69,  72,  73,  74,  74,  75,  77,
		 79,  79,  80,  81,  83,  85,  86,  86,  87,  89,  90,  92,  93,  93,  95,  96,
		 98,  99, 100, 101, 102, 103, 105, 107, 107, 108, 109, 111, 114, 114, 115, 116,
		117, 120, 120, 121, 122, 123, 126, 127, 127, 128, 129, 131, 133, 133, 134, 135,
		137, 139, 139, 140, 141, 143, 144, 146, 146, 147, 149, 150, 152, 152, 153, 155,
	} },
};

static const WinFontLineHeights *findWinFontLineHeights(const Common::String &name) {
	if (g_director->getPlatform() != Common::kPlatformWindows || g_director->getVersion() < 400)
		return nullptr;

	for (const WinFontLineHeights &font : winFontLineHeights) {
		if (name.equalsIgnoreCase(font.name))
			return &font;
	}
	return nullptr;
}

// Line heights and ascents of the TrueType fonts of Windows 3.1, by pixels
// per em, for regular, bold, italic and bold italic: the fonts' hinted
// heights at that size, their VDMX records, with no line gap. Below 8 pixels
// the fonts have no VDMX record, and those sizes keep the Mac font's height
static const struct WinD3FontLineHeights {
	const char *name;
	byte heights[4][144];
	byte ascents[4][144];
} winD3FontLineHeights[] = {
	{ "Arial", {
		{
			  0,   0,   0,   0,   0,   0,   0,   0,  10,  12,  13,  14,  15,  16,  16,  17,
			 18,  19,  21,  22,  23,  24,  25,  26,  27,  28,  31,  32,  32,  33,  35,  35,
			 36,  38,  39,  40,  41,  42,  43,  44,  45,  47,  47,  49,  50,  50,  52,  53,
			 55,  56,  57,  58,  60,  60,  61,  63,  65,  65,  66,  66,  67,  68,  69,  71,
			 72,  73,  74,  75,  76,  77,  79,  80,  81,  82,  82,  83,  84,  87,  87,  88,
			 89,  91,  91,  92,  94,  96,  96,  97,  99, 100,  99, 101, 103, 104, 104, 106,
			107, 108, 109, 111, 112, 113, 115, 115, 116, 118, 119, 119, 120, 122, 123, 123,
			125, 126, 128, 128, 130, 131, 132, 133, 134, 136, 137, 137, 138, 139, 141, 141,
			143, 144, 146, 147, 147, 149, 150, 151, 152, 154, 155, 155, 156, 157, 158, 160,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,  10,  11,  12,  14,  15,  16,  16,  18,
			 19,  19,  21,  22,  24,  24,  26,  27,  29,  30,  30,  32,  33,  34,  35,  36,
			 37,  38,  40,  41,  43,  44,  45,  45,  46,  47,  49,  51,  51,  53,  54,  55,
			 56,  56,  59,  60,  61,  62,  63,  64,  65,  66,  67,  69,  70,  71,  72,  73,
			 75,  77,  78,  78,  79,  80,  81,  81,  84,  86,  87,  88,  88,  89,  91,  92,
			 93,  95,  95,  96,  97,  97,  99, 100, 102, 103, 103, 104, 107, 108, 108, 109,
			111, 112, 113, 113, 115, 116, 118, 118, 120, 121, 123, 124, 124, 125, 126, 128,
			129, 130, 132, 133, 134, 134, 135, 137, 139, 140, 140, 141, 143, 144, 144, 147,
			148, 149, 150, 150, 151, 153, 155, 156, 157, 158, 159, 160, 160, 162, 164, 165,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,  11,  12,  13,  14,  15,  16,  16,  17,
			 19,  20,  22,  23,  24,  24,  26,  28,  28,  29,  30,  31,  31,  34,  35,  36,
			 37,  38,  39,  40,  41,  43,  44,  45,  45,  47,  48,  50,  50,  52,  53,  54,
			 55,  56,  57,  58,  61,  61,  62,  63,  64,  64,  65,  67,  68,  68,  69,  70,
			 74,  74,  76,  76,  77,  77,  79,  80,  81,  82,  83,  84,  86,  87,  87,  88,
			 89,  91,  91,  93,  94,  95,  97,  98,  99, 100, 100, 101, 103, 104, 104, 107,
			109, 110, 110, 112, 113, 114, 115, 115, 116, 117, 119, 119, 120, 121, 123, 123,
			125, 126, 127, 127, 129, 130, 132, 132, 134, 135, 136, 136, 137, 139, 140, 142,
			143, 144, 145, 146, 146, 148, 149, 150, 150, 152, 154, 155, 155, 156, 158, 159,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,  10,  11,  11,  13,  15,  16,  16,  17,
			 18,  19,  21,  23,  24,  24,  25,  26,  28,  28,  30,  32,  32,  34,  34,  35,
			 36,  38,  39,  40,  41,  42,  43,  44,  46,  47,  48,  49,  50,  51,  52,  54,
			 55,  56,  57,  59,  59,  60,  61,  63,  65,  65,  66,  67,  68,  68,  71,  72,
			 74,  75,  75,  76,  77,  79,  80,  81,  82,  83,  85,  85,  87,  88,  89,  90,
			 91,  92,  93,  94,  96,  97,  98, 100, 100, 101, 102, 104, 105, 105, 107, 108,
			110, 110, 112, 113, 114, 115, 116, 117, 118, 121, 120, 122, 123, 125, 126, 126,
			127, 129, 130, 130, 132, 133, 134, 136, 137, 138, 139, 140, 141, 142, 143, 145,
			146, 146, 148, 149, 151, 151, 153, 154, 155, 158, 158, 159, 160, 162, 163, 164,
		},
	}, {
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   8,   9,  10,  11,  12,  13,  13,  14,
			 15,  15,  17,  18,  19,  19,  20,  21,  21,  23,  25,  26,  26,  27,  28,  28,
			 29,  31,  32,  32,  33,  34,  34,  35,  36,  38,  38,  39,  40,  40,  42,  43,
			 45,  45,  46,  47,  48,  48,  49,  51,  52,  52,  53,  53,  54,  55,  56,  57,
			 58,  59,  60,  60,  61,  62,  63,  64,  65,  66,  66,  67,  68,  70,  70,  71,
			 72,  73,  73,  74,  75,  77,  77,  78,  79,  80,  80,  81,  83,  84,  84,  85,
			 86,  87,  87,  89,  90,  91,  92,  92,  93,  94,  96,  96,  97,  98,  99,  99,
			100, 101, 103, 103, 104, 105, 106, 106, 107, 109, 110, 110, 111, 112, 113, 113,
			115, 116, 117, 118, 118, 119, 120, 121, 122, 123, 124, 125, 125, 126, 127, 129,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   8,   9,  10,  11,  12,  13,  13,  14,
			 15,  15,  17,  18,  19,  19,  21,  22,  23,  24,  24,  25,  26,  27,  28,  29,
			 30,  31,  32,  32,  34,  35,  36,  36,  37,  38,  39,  40,  40,  42,  43,  44,
			 45,  45,  47,  48,  49,  49,  50,  51,  52,  53,  53,  55,  56,  57,  57,  58,
			 60,  61,  62,  62,  63,  64,  65,  65,  67,  68,  69,  70,  70,  71,  73,  74,
			 75,  75,  76,  77,  78,  78,  80,  81,  82,  83,  83,  84,  86,  87,  87,  88,
			 89,  90,  91,  91,  93,  94,  95,  95,  96,  97,  99, 100, 100, 101, 102, 103,
			104, 105, 106, 107, 108, 108, 109, 110, 112, 113, 113, 114, 115, 116, 116, 118,
			119, 120, 121, 121, 122, 123, 125, 125, 126, 127, 128, 129, 129, 131, 132, 133,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   8,   9,  10,  11,  12,  13,  13,  14,
			 16,  16,  17,  18,  19,  19,  20,  22,  22,  23,  24,  25,  25,  27,  28,  29,
			 29,  30,  31,  32,  33,  34,  35,  36,  36,  37,  38,  40,  40,  41,  42,  43,
			 44,  45,  46,  47,  48,  48,  49,  50,  51,  51,  52,  53,  54,  54,  55,  56,
			 59,  59,  60,  61,  62,  62,  63,  64,  65,  65,  66,  67,  69,  70,  70,  71,
			 72,  73,  73,  74,  75,  76,  77,  78,  79,  80,  80,  81,  83,  84,  84,  85,
			 87,  88,  88,  89,  90,  91,  92,  92,  93,  94,  96,  96,  97,  98,  99,  99,
			100, 101, 102, 102, 104, 105, 107, 107, 108, 109, 110, 110, 111, 112, 113, 114,
			115, 116, 117, 118, 118, 119, 120, 121, 121, 123, 124, 125, 125, 126, 127, 128,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   8,   9,   9,  11,  12,  13,  13,  14,
			 15,  15,  17,  18,  19,  19,  20,  21,  22,  23,  24,  26,  26,  27,  27,  28,
			 29,  31,  31,  32,  33,  34,  34,  35,  37,  38,  38,  39,  40,  41,  42,  44,
			 45,  45,  46,  47,  47,  48,  49,  51,  52,  52,  53,  54,  55,  55,  57,  58,
			 59,  60,  60,  61,  62,  64,  64,  65,  66,  67,  68,  68,  70,  71,  72,  72,
			 73,  74,  75,  76,  77,  78,  79,  80,  80,  81,  82,  84,  85,  85,  86,  87,
			 88,  88,  90,  91,  92,  93,  93,  94,  95,  97,  97,  98,  99, 100, 101, 101,
			102, 104, 105, 105, 106, 107, 108, 109, 110, 111, 112, 113, 113, 114, 115, 117,
			118, 118, 119, 120, 121, 121, 123, 124, 125, 127, 127, 128, 129, 130, 131, 132,
		},
	} },
	{ "Courier New", {
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   8,  12,  12,  14,  15,  16,  17,  17,
			 18,  20,  20,  21,  22,  23,  24,  25,  27,  29,  29,  30,  31,  32,  33,  33,
			 36,  36,  37,  39,  39,  39,  40,  42,  42,  44,  45,  46,  47,  47,  49,  50,
			 50,  51,  53,  56,  57,  58,  59,  60,  60,  62,  62,  63,  65,  66,  67,  68,
			 69,  70,  71,  71,  73,  74,  75,  76,  77,  78,  79,  80,  81,  81,  83,  85,
			 85,  86,  87,  88,  89,  89,  93,  95,  95,  96,  98,  98,  99,  99, 101, 102,
			103, 105, 106, 106, 107, 109, 109, 110, 110, 113, 114, 114, 116, 117, 117, 118,
			119, 120, 122, 123, 124, 125, 125, 127, 129, 130, 131, 133, 134, 135, 136, 137,
			138, 138, 140, 140, 142, 143, 144, 145, 146, 147, 148, 148, 149, 151, 152, 153,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,  11,  12,  13,  14,  16,  16,  16,  17,
			 18,  20,  21,  22,  23,  23,  25,  27,  27,  29,  30,  31,  31,  33,  34,  34,
			 36,  37,  37,  40,  41,  41,  43,  46,  46,  47,  49,  49,  50,  52,  52,  53,
			 54,  55,  56,  57,  59,  60,  60,  62,  63,  63,  64,  67,  67,  68,  70,  72,
			 73,  75,  75,  76,  77,  78,  79,  80,  82,  83,  84,  85,  86,  87,  87,  89,
			 90,  90,  92,  92,  94,  97,  97,  98, 101, 102, 103, 104, 105, 106, 107, 109,
			110, 111, 111, 113, 114, 114, 116, 117, 117, 120, 121, 121, 122, 124, 124, 125,
			127, 129, 130, 132, 133, 134, 134, 136, 137, 137, 139, 140, 140, 143, 144, 144,
			145, 147, 147, 148, 150, 150, 151, 154, 154, 155, 158, 159, 160, 161, 162, 163,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   8,  12,  12,  15,  16,  17,  17,  18,
			 19,  20,  20,  21,  23,  24,  25,  25,  27,  29,  29,  30,  31,  33,  34,  34,
			 35,  36,  37,  38,  38,  40,  44,  44,  45,  47,  48,  49,  49,  51,  52,  53,
			 54,  54,  56,  56,  57,  59,  60,  61,  62,  62,  64,  64,  65,  67,  67,  72,
			 73,  73,  74,  76,  76,  78,  78,  80,  81,  81,  82,  83,  84,  86,  87,  87,
			 89,  89,  90,  91,  92,  94,  95,  95, 100, 101, 101, 102, 102, 104, 106, 106,
			107, 109, 109, 110, 110, 112, 114, 114, 115, 116, 117, 118, 119, 119, 122, 122,
			121, 123, 124, 125, 126, 126, 130, 132, 132, 133, 133, 135, 136, 136, 138, 140,
			140, 141, 142, 143, 144, 144, 146, 147, 148, 149, 151, 151, 153, 154, 155, 156,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,  11,  12,  13,  14,  16,  16,  17,  18,
			 19,  20,  20,  22,  23,  23,  25,  27,  28,  30,  30,  31,  31,  33,  34,  34,
			 37,  38,  38,  40,  41,  41,  44,  46,  46,  47,  50,  50,  51,  53,  53,  54,
			 55,  56,  57,  58,  60,  61,  61,  63,  64,  64,  65,  67,  68,  69,  71,  71,
			 74,  76,  76,  77,  78,  80,  81,  82,  83,  84,  85,  86,  87,  88,  89,  91,
			 92,  92,  94,  94,  95,  97,  97,  99, 100, 103, 104, 105, 106, 107, 108, 109,
			111, 112, 112, 114, 115, 115, 117, 118, 118, 120, 122, 122, 123, 125, 125, 126,
			128, 128, 131, 133, 134, 135, 135, 137, 138, 138, 140, 141, 142, 144, 145, 145,
			146, 148, 148, 149, 151, 152, 153, 155, 155, 156, 157, 160, 161, 162, 164, 165,
		},
	}, {
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   6,   9,   9,  11,  12,  12,  13,  13,
			 14,  15,  15,  16,  17,  17,  18,  19,  20,  22,  22,  23,  23,  24,  25,  25,
			 27,  27,  28,  29,  29,  29,  30,  31,  31,  33,  33,  34,  35,  35,  36,  37,
			 37,  38,  39,  42,  43,  43,  44,  45,  45,  46,  46,  47,  49,  49,  50,  51,
			 51,  52,  53,  53,  54,  55,  56,  57,  57,  58,  59,  59,  60,  60,  62,  63,
			 63,  64,  65,  65,  66,  66,  69,  71,  71,  72,  73,  73,  74,  74,  75,  76,
			 77,  78,  79,  79,  80,  81,  81,  82,  82,  84,  85,  85,  86,  87,  87,  88,
			 88,  89,  91,  91,  92,  93,  93,  94,  96,  97,  98,  99, 100, 101, 101, 102,
			103, 103, 104, 104, 106, 107, 107, 108, 109, 109, 110, 110, 111, 112, 113, 114,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   8,   9,  10,  11,  12,  12,  12,  12,
			 13,  15,  16,  16,  17,  17,  18,  20,  20,  21,  22,  23,  23,  24,  25,  25,
			 26,  27,  27,  29,  30,  30,  32,  34,  34,  35,  36,  36,  37,  38,  38,  39,
			 40,  40,  41,  42,  43,  44,  44,  45,  46,  46,  47,  49,  49,  50,  51,  53,
			 54,  55,  55,  56,  57,  57,  58,  59,  60,  61,  62,  62,  63,  64,  64,  65,
			 66,  66,  67,  67,  69,  71,  71,  72,  75,  75,  76,  77,  77,  78,  79,  80,
			 81,  82,  82,  83,  84,  84,  85,  86,  86,  88,  89,  89,  90,  91,  91,  92,
			 93,  95,  96,  97,  98,  99,  99, 100, 101, 101, 102, 103, 103, 105, 106, 106,
			107, 108, 108, 109, 110, 110, 111, 113, 113, 114, 117, 117, 118, 119, 119, 120,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   6,   9,   9,  11,  12,  13,  13,  13,
			 14,  15,  15,  16,  17,  18,  19,  19,  20,  22,  22,  23,  23,  25,  26,  26,
			 27,  27,  28,  29,  29,  30,  33,  33,  34,  35,  36,  37,  37,  39,  39,  40,
			 41,  41,  42,  42,  43,  45,  45,  46,  47,  47,  48,  48,  49,  51,  51,  54,
			 55,  55,  56,  57,  57,  59,  59,  60,  61,  61,  62,  63,  63,  65,  66,  66,
			 67,  67,  68,  69,  69,  71,  72,  72,  75,  76,  76,  77,  77,  78,  80,  80,
			 81,  82,  82,  83,  83,  84,  86,  86,  87,  88,  88,  89,  90,  90,  92,  92,
			 91,  92,  92,  93,  94,  94,  98,  99,  99, 100, 100, 101, 102, 102, 104, 105,
			105, 106, 107, 107, 108, 108, 110, 111, 111, 112, 113, 113, 114, 115, 116, 117,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   8,   9,  10,  11,  12,  12,  13,  13,
			 14,  15,  15,  16,  17,  17,  18,  20,  21,  22,  22,  23,  23,  24,  25,  25,
			 27,  28,  28,  29,  30,  30,  33,  34,  34,  35,  37,  37,  38,  39,  39,  40,
			 41,  41,  42,  43,  44,  45,  45,  46,  47,  47,  48,  49,  50,  51,  52,  52,
			 55,  56,  56,  57,  58,  59,  60,  61,  61,  62,  63,  63,  64,  65,  66,  67,
			 68,  68,  69,  69,  70,  71,  71,  73,  74,  76,  77,  78,  78,  79,  80,  80,
			 82,  83,  83,  84,  85,  85,  86,  87,  87,  88,  90,  90,  91,  92,  92,  93,
			 94,  94,  97,  98,  99, 100, 100, 101, 102, 102, 103, 104, 105, 106, 107, 107,
			108, 109, 109, 110, 111, 112, 113, 114, 114, 115, 116, 118, 119, 120, 121, 122,
		},
	} },
	{ "Times New Roman", {
		{
			  0,   0,   0,   0,   0,   0,   0,   0,  10,  12,  12,  14,  15,  15,  16,  17,
			 19,  19,  20,  21,  22,  23,  25,  26,  27,  29,  29,  31,  33,  33,  34,  35,
			 36,  37,  39,  40,  41,  42,  43,  43,  46,  47,  48,  49,  51,  52,  53,  53,
			 55,  56,  57,  57,  60,  61,  61,  62,  64,  65,  67,  67,  68,  69,  70,  71,
			 73,  74,  75,  76,  77,  78,  80,  81,  81,  83,  84,  85,  86,  88,  89,  90,
			 90,  92,  94,  94,  95,  97,  98,  98, 100, 101, 103, 103, 104, 105, 107, 108,
			109, 110, 111, 112, 114, 115, 116, 117, 118, 118, 121, 122, 123, 123, 125, 126,
			127, 128, 130, 131, 131, 132, 133, 136, 136, 137, 138, 140, 140, 142, 143, 144,
			145, 146, 147, 149, 150, 151, 152, 153, 154, 156, 156, 158, 159, 160, 160, 163,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,  11,  12,  12,  13,  15,  15,  17,  17,
			 19,  19,  20,  22,  23,  24,  25,  25,  26,  29,  30,  31,  32,  32,  35,  36,
			 36,  37,  38,  40,  41,  42,  43,  44,  45,  47,  48,  49,  51,  52,  53,  53,
			 55,  56,  57,  58,  60,  61,  62,  62,  63,  65,  67,  67,  68,  69,  69,  72,
			 73,  73,  74,  76,  77,  78,  79,  81,  81,  83,  84,  85,  85,  87,  88,  91,
			 90,  92,  93,  93,  95,  96,  98,  98,  99, 100, 102, 103, 104, 105, 105, 108,
			109, 110, 110, 111, 114, 115, 115, 116, 117, 118, 120, 121, 122, 123, 124, 126,
			128, 127, 129, 130, 130, 133, 133, 135, 135, 136, 138, 140, 140, 141, 142, 143,
			145, 146, 147, 147, 148, 151, 152, 152, 153, 155, 156, 157, 158, 160, 160, 161,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   9,  10,  12,  14,  15,  15,  16,  17,
			 19,  19,  20,  21,  22,  23,  25,  26,  27,  29,  29,  31,  33,  34,  35,  36,
			 37,  38,  40,  41,  42,  43,  44,  44,  47,  48,  48,  49,  51,  52,  53,  53,
			 55,  55,  57,  58,  60,  61,  61,  62,  64,  65,  66,  67,  68,  69,  70,  71,
			 73,  74,  75,  76,  77,  78,  80,  81,  81,  83,  84,  85,  86,  88,  89,  90,
			 90,  92,  94,  94,  95,  97,  98,  98, 100, 101, 103, 103, 104, 105, 107, 108,
			109, 110, 111, 112, 114, 115, 116, 117, 118, 118, 121, 122, 123, 123, 125, 126,
			127, 128, 130, 131, 131, 132, 133, 136, 136, 137, 138, 140, 140, 142, 143, 144,
			145, 146, 147, 149, 150, 151, 152, 153, 154, 156, 156, 158, 159, 160, 160, 163,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,  11,  11,  11,  14,  15,  16,  17,  18,
			 19,  20,  21,  22,  23,  24,  25,  26,  28,  30,  30,  31,  32,  33,  34,  36,
			 36,  38,  39,  41,  41,  43,  44,  44,  46,  47,  47,  49,  51,  52,  52,  52,
			 54,  54,  57,  58,  58,  61,  61,  62,  63,  65,  65,  66,  67,  67,  69,  71,
			 72,  72,  73,  75,  77,  77,  78,  79,  81,  82,  83,  84,  84,  86,  87,  89,
			 89,  90,  93,  93,  94,  96,  97,  97,  99, 100, 100, 102, 103, 104, 104, 106,
			108, 109, 109, 110, 112, 114, 114, 115, 116, 117, 118, 119, 120, 122, 123, 125,
			127, 127, 128, 129, 129, 130, 132, 133, 134, 135, 136, 138, 138, 139, 141, 141,
			143, 144, 146, 146, 147, 149, 150, 150, 151, 153, 154, 155, 157, 158, 159, 160,
		},
	}, {
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   8,  10,  10,  11,  12,  12,  13,  13,
			 15,  15,  16,  16,  17,  18,  20,  20,  21,  23,  23,  24,  26,  26,  27,  28,
			 28,  29,  31,  32,  32,  33,  34,  34,  36,  37,  38,  39,  40,  41,  42,  42,
			 43,  44,  45,  45,  47,  48,  48,  49,  50,  51,  53,  53,  54,  54,  55,  56,
			 58,  58,  59,  60,  61,  61,  63,  64,  64,  65,  66,  67,  68,  69,  70,  71,
			 71,  72,  74,  74,  75,  76,  77,  77,  79,  80,  81,  81,  82,  83,  84,  85,
			 86,  87,  87,  88,  90,  91,  91,  92,  93,  93,  95,  96,  97,  97,  98,  99,
			100, 101, 102, 103, 103, 104, 105, 107, 107, 108, 109, 110, 110, 112, 113, 113,
			114, 115, 116, 117, 118, 119, 120, 120, 121, 123, 123, 124, 125, 126, 126, 128,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   9,  10,  10,  11,  12,  12,  14,  14,
			 15,  15,  16,  17,  18,  19,  20,  20,  21,  24,  24,  25,  26,  26,  28,  29,
			 29,  30,  31,  32,  33,  34,  35,  35,  36,  38,  39,  40,  41,  42,  43,  43,
			 44,  45,  46,  47,  48,  49,  50,  50,  51,  53,  54,  54,  55,  56,  56,  58,
			 59,  59,  60,  61,  62,  63,  64,  65,  65,  67,  68,  69,  69,  70,  71,  73,
			 73,  74,  75,  75,  77,  78,  79,  79,  80,  81,  83,  83,  84,  85,  85,  87,
			 88,  89,  89,  90,  92,  93,  93,  94,  95,  95,  97,  98,  99,  99, 100, 102,
			103, 103, 104, 105, 105, 107, 108, 109, 109, 110, 112, 113, 113, 114, 115, 116,
			117, 118, 119, 119, 120, 122, 123, 123, 124, 125, 126, 127, 128, 129, 129, 130,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   7,   8,  10,  11,  12,  12,  13,  13,
			 15,  15,  16,  16,  17,  18,  20,  20,  21,  23,  23,  24,  26,  27,  28,  29,
			 29,  30,  32,  33,  33,  34,  35,  35,  37,  38,  38,  39,  40,  41,  42,  42,
			 43,  43,  45,  46,  47,  48,  48,  49,  50,  51,  52,  53,  54,  54,  55,  56,
			 58,  58,  59,  60,  61,  61,  63,  64,  64,  65,  66,  67,  68,  69,  70,  71,
			 71,  72,  74,  74,  75,  76,  77,  77,  79,  80,  81,  81,  82,  83,  84,  85,
			 86,  87,  87,  88,  90,  91,  91,  92,  93,  93,  95,  96,  97,  97,  98,  99,
			100, 101, 102, 103, 103, 104, 105, 107, 107, 108, 109, 110, 110, 112, 113, 113,
			114, 115, 116, 117, 118, 119, 120, 120, 121, 123, 123, 124, 125, 126, 126, 128,
		},
		{
			  0,   0,   0,   0,   0,   0,   0,   0,   8,   9,   9,  11,  12,  12,  13,  14,
			 15,  15,  16,  16,  17,  19,  20,  20,  22,  24,  24,  25,  26,  27,  28,  29,
			 29,  31,  32,  33,  33,  35,  36,  36,  37,  38,  38,  40,  41,  42,  42,  42,
			 43,  43,  46,  47,  47,  49,  49,  50,  51,  52,  52,  53,  54,  54,  56,  57,
			 58,  58,  59,  61,  62,  62,  63,  64,  65,  66,  67,  68,  68,  69,  70,  72,
			 72,  73,  75,  75,  76,  77,  78,  78,  79,  80,  81,  82,  83,  84,  84,  85,
			 87,  88,  88,  89,  90,  92,  92,  93,  94,  94,  95,  96,  97,  98,  99, 101,
			102, 102, 103, 104, 104, 105, 106, 107, 108, 109, 110, 111, 111, 112, 114, 114,
			115, 116, 118, 118, 119, 120, 121, 121, 122, 123, 124, 125, 127, 128, 128, 129,
		},
	} },
};

// The Windows player of Director 3 draws the fonts of a Mac movie in the
// Windows fonts of its own map, at more pixels than points. Before it calls
// CreateFont, 000WRATH.EXE (Wrath of the Gods) takes a size as
// size * 12 / 10 * 67 / 72 pixels per em, times its ScalePercentage setting
// (100 unless LINGO.INI changes it) / 100, rounding each step down: size 12
// becomes 13, 24 becomes 26. A line is the hinted height of the Windows font
// at that size. Its map has Terminal for Monaco, but it asks for an ANSI font,
// and Windows gives it Arial then, as for any font it doesn't have. At
// size 9 it gives a narrower bitmap font with 11 pixel lines instead, which
// isn't imitated: Arial has 12 there. Geneva is
// Windows' bitmap font System, 16 pixels high up to size 18, then two or three
// times that. It is left at its Mac size here, in the Mac font
static const struct WinD3FontMap {
	const char *macName;
	int macId;
	const char *winFont;
	const char *standIn;
} winD3FontMap[] = {
	{ "Chicago",	Graphics::kMacFontSystem,	"Arial",			"Helvetica" },
	{ "Chicago",	Graphics::kMacFontChicago,	"Arial",			"Helvetica" },
	{ "Helvetica",	Graphics::kMacFontHelvetica, "Arial",			"Helvetica" },
	{ "Courier",	Graphics::kMacFontCourier,	"Courier New",		"Courier" },
	{ "Monaco",		Graphics::kMacFontMonaco,	"Arial",			"Helvetica" },
	{ "New York",	Graphics::kMacFontNewYork,	"Times New Roman",	"Times" },
	{ "Palatino",	Graphics::kMacFontPalatino,	"Times New Roman",	"Times" },
	{ "Times",		Graphics::kMacFontTimes,	"Times New Roman",	"Times" },
};

// The Liberation fonts in fonts.dat have the widths of the Windows fonts,
// letter for letter, so lines of text break and end where they do there
static const struct WinStandInFiles {
	const char *winFont;
	const char *name;
	const char *files[4];	// regular, bold, italic, bold italic
} winStandInFiles[] = {
	{ "Arial", "Liberation Sans", { "LiberationSans-Regular.ttf", "LiberationSans-Bold.ttf", "LiberationSans-Italic.ttf", "LiberationSans-BoldItalic.ttf" } },
	{ "Courier New", "Liberation Mono", { "LiberationMono-Regular.ttf", "LiberationMono-Bold.ttf", "LiberationMono-Italic.ttf", "LiberationMono-BoldItalic.ttf" } },
	{ "Times New Roman", "Liberation Serif", { "LiberationSerif-Regular.ttf", "LiberationSerif-Bold.ttf", "LiberationSerif-Italic.ttf", "LiberationSerif-BoldItalic.ttf" } },
};

// Give a font name the Liberation font that stands in for a Windows font.
// False if there is none, or fonts.dat or FreeType is missing
static bool loadWinStandIn(const Common::String &winFont, const Common::String &name) {
	Common::HashMap<Common::String, bool> &loaded = g_director->_winFontStandIns;
	if (loaded.contains(name))
		return loaded.getVal(name);

	// Don't remember a font without a stand-in of its own, such as Verdana:
	// registerMissingWinFont gives that name the one for Arial afterwards
	bool known = false;
	for (const WinStandInFiles &files : winStandInFiles)
		known = known || winFont.equalsIgnoreCase(files.winFont);
	if (!known)
		return false;

	bool found = false;
#ifdef USE_FREETYPE2
	for (const WinStandInFiles &files : winStandInFiles) {
		if (!winFont.equalsIgnoreCase(files.winFont))
			continue;

		Common::SeekableReadStream *archiveStream = SearchMan.createReadStreamForMember("fonts.dat");
		Common::Archive *archive = archiveStream ? Common::makeZipArchive(archiveStream) : nullptr;
		if (!archive)
			break;

		Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
		for (int style = 0; style < 4; style++) {
			Common::SeekableReadStream *file = archive->createReadStreamForMember(Common::Path(files.files[style], Common::Path::kNoSeparator));
			if (!file)
				continue;
			Common::SeekableReadStream *ttf = file->readStream(file->size());
			delete file;
			if (ttf && fontMan->registerTTFData(name, ttf, style))
				found = true;
		}
		delete archive;
		break;
	}
#endif
	loaded.setVal(name, found);
	return found;
}

static bool isJapaneseFontName(const Common::String &name) {
	for (uint i = 0; i < name.size(); i++)
		if ((byte)name[i] >= 0x80)
			return true;	// "MS Gothic" and the like, in Shift JIS
	return name.hasPrefixIgnoreCase("Osaka") || name.equalsIgnoreCase("MS Gothic") || name.equalsIgnoreCase("MS PGothic") ||
		name.equalsIgnoreCase("MS UI Gothic") || name.equalsIgnoreCase("MS Mincho") || name.equalsIgnoreCase("MS PMincho");
}

// Draw the Japanese fonts of a Japanese Windows movie in VL Gothic, from
// fonts-cjk.dat. Osaka from japanesemacfonts.dat goes first, if it is there.
// Returns -1 to leave the font to the others
int registerJapaneseWinFont(const Common::String &name, int preferredId) {
	if (g_director->getPlatform() != Common::kPlatformWindows || g_director->getLanguage() != Common::JA_JPN ||
			!isJapaneseFontName(name))
		return -1;

	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	// A Windows font ID makes the font manager give it Windows' Shift JIS
	if (preferredId < 0x8000)
		preferredId = 0x8000;
	Common::HashMap<Common::String, bool> &loaded = g_director->_winFontStandIns;
	if (!loaded.contains(name)) {
		bool found = false;
#ifdef USE_FREETYPE2
		Common::Archive *archive = nullptr;
		Common::SeekableReadStream *archiveStream = SearchMan.createReadStreamForMember("fonts-cjk.dat");
		if (archiveStream)
			archive = Common::makeZipArchive(archiveStream);
		Common::SeekableReadStream *file = archive ? archive->createReadStreamForMember("VL-Gothic-Regular.ttf") : nullptr;
		Common::SeekableReadStream *ttf = file ? file->readStream(file->size()) : nullptr;
		delete file;
		delete archive;
		if (ttf) {
			fontMan->registerFontName(name, preferredId);
			fontMan->registerTTFData(name, ttf);
			found = true;
		} else {
			warning("registerJapaneseWinFont(): no fonts-cjk.dat, Japanese text will not show");
		}
#endif
		loaded.setVal(name, found);
	}
	return loaded.getVal(name) ? fontMan->registerFontName(name, preferredId) : -1;
}

static void setWinFontLineHeights(const Common::String &name, int fontId) {
	const WinFontLineHeights *font = findWinFontLineHeights(name);
	if (font)
		g_director->_wm->_fontMan->setLineHeights(fontId, font->heights, ARRAYSIZE(font->heights));
}

// From Director 4 on, a Windows movie names the Windows fonts themselves.
// Draw one in its stand-in, on the Windows font's baseline, and under its own
// name, which the textFont answers. Returns -1 to leave it to the font map.
// With an alias, the Windows font takes the place of a font of that name
static int registerWinFont(const Common::String &name, const Common::String &alias = "", int preferredId = -1) {
	if (alias.empty()) {
		int japaneseFont = registerJapaneseWinFont(name, preferredId);
		if (japaneseFont != -1)
			return japaneseFont;
	}

	const WinFontLineHeights *font = findWinFontLineHeights(name);
	if (!font || !loadWinStandIn(font->name, alias.empty() ? Common::String(font->name) : alias))
		return -1;

	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	int id = fontMan->registerFontName(alias.empty() ? Common::String(font->name) : alias, preferredId);

	// Bold and italic are fonts of their own, with other heights: a line of
	// Courier New 18 is 21 pixels high, and 22 in bold (T_TEXT07 in D4).
	// Director adds the same to each of them
	static byte lineHeights[ARRAYSIZE(winD3FontLineHeights)][4][128];
	for (uint f = 0; f < ARRAYSIZE(winD3FontLineHeights); f++) {
		const WinD3FontLineHeights &table = winD3FontLineHeights[f];
		if (strcmp(table.name, font->name))
			continue;
		for (int style = 0; style < 4; style++) {
			for (int size = 0; size < 128; size++) {
				lineHeights[f][style][size] = font->heights[size];
				if (table.heights[style][size])
					lineHeights[f][style][size] += table.heights[style][size] - table.heights[0][size];
			}
			fontMan->setLineHeights(id, lineHeights[f][style], 128, style, table.ascents[style]);
		}
	}
	return id;
}

static bool isWinD3() {
	return g_director->getPlatform() == Common::kPlatformWindows && g_director->getVersion() < 400;
}

static int winD3PixelSize(int size) {
	return size * 12 / 10 * 67 / 72;
}

static const WinD3FontMap *findWinD3Font(const Common::String &name) {
	for (const WinD3FontMap &font : winD3FontMap) {
		if (name.equalsIgnoreCase(font.macName))
			return &font;
	}
	// Movies made on Windows name the Windows fonts themselves, and get
	// them at the same sizes: the timer in the Body Park demo
	for (const WinD3FontMap &font : winD3FontMap) {
		if (name.equalsIgnoreCase(font.winFont))
			return &font;
	}

	// Not replaced: the other fonts of Windows 3.1, and the stand-ins
	static const char *const keptFonts[] = {
		"Geneva", "System", "MS Sans Serif", "MS Serif", "Small Fonts", "Symbol",
		"Wingdings", "Modern", "Roman", "Script"
	};
	for (const char *kept : keptFonts) {
		if (name.equalsIgnoreCase(kept))
			return nullptr;
	}
	for (const WinStandInFiles &files : winStandInFiles) {
		if (name.equalsIgnoreCase(files.name))
			return nullptr;
	}
	if (name.empty() || g_director->getLanguage() == Common::JA_JPN)
		return nullptr;

	// Any other font isn't there, and Windows uses Arial for it
	return &winD3FontMap[0];
}

// The font that stands in for the Windows font of a Director 3 font, drawn
// at the Windows sizes, with the Windows line heights
static int registerWinD3Font(const WinD3FontMap &font) {
	static byte drawSizes[128];
	static byte lineHeights[ARRAYSIZE(winD3FontLineHeights)][4][128];
	static byte lineAscents[ARRAYSIZE(winD3FontLineHeights)][4][128];
	static bool tablesBuilt = false;

	if (!tablesBuilt) {
		for (int size = 0; size < 128; size++) {
			int pixels = winD3PixelSize(size);
			drawSizes[size] = pixels;
			for (uint f = 0; f < ARRAYSIZE(winD3FontLineHeights); f++)
				for (int style = 0; style < 4; style++) {
					lineHeights[f][style][size] = winD3FontLineHeights[f].heights[style][pixels];
					lineAscents[f][style][size] = winD3FontLineHeights[f].ascents[style][pixels];
				}
		}
		tablesBuilt = true;
	}

	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	const char *standIn = font.standIn;
	for (const WinStandInFiles &files : winStandInFiles) {
		if (!strcmp(files.winFont, font.winFont) && loadWinStandIn(font.winFont, files.name))
			standIn = files.name;
	}
	int id = fontMan->registerFontName(standIn);
	fontMan->setDrawSizes(id, drawSizes, ARRAYSIZE(drawSizes));
	for (uint f = 0; f < ARRAYSIZE(winD3FontLineHeights); f++) {
		if (strcmp(winD3FontLineHeights[f].name, font.winFont))
			continue;
		// The tables count bold as 1 and italic as 2, as Mac styles do
		for (int style = 0; style < 4; style++)
			fontMan->setLineHeights(id, lineHeights[f][style], 128, style, lineAscents[f][style]);
	}
	return id;
}

// Put the stand-ins in place of the Mac fonts, whether the font map names
// a font or a text run uses a standard Mac font ID without one
void Cast::mapWinD3Fonts() {
	if (!isWinD3())
		return;

	Graphics::MacFontManager *fontMan = _vm->_wm->_fontMan;
	for (const WinD3FontMap &font : winD3FontMap) {
		int id = registerWinD3Font(font);
		if (!_fontMap.contains(font.macId)) {
			FontMapEntry *entry = new FontMapEntry;
			entry->toFont = id;
			_fontMap[font.macId] = entry;
		}
	}
	for (auto &it : _fontMap) {
		const WinD3FontMap *font = findWinD3Font(fontMan->getFontName(it._value->toFont));
		if (font)
			it._value->toFont = registerWinD3Font(*font);
	}
}

void Cast::loadFontMap(Common::SeekableReadStreamEndian &stream) {
	if (stream.size() == 0)
		return;

	debugC(2, kDebugLoading, "****** Loading FontMap VWFM");

	uint16 count = stream.readUint16();
	uint32 offset = (count * 2) + 2;
	uint32 currentRawPosition = offset;

	for (uint16 i = 0; i < count; i++) {
		uint16 id = stream.readUint16();
		uint32 positionInfo = stream.pos();

		stream.seek(currentRawPosition);

		uint16 size = stream.readByte();
		Common::String font;

		for (uint16 k = 0; k < size; k++) {
			font += stream.readByte();
		}

		// Map cast font ID to window manager font ID
		FontMapEntry *entry = new FontMapEntry;
		entry->toFont = _vm->_wm->_fontMan->registerFontName(font, id);
		_fontMap[id] = entry;

		debugC(3, kDebugLoading, "Cast::loadFontMap: Mapping font %d (%s) to %d", id, font.c_str(), _fontMap[id]->toFont);
		currentRawPosition = stream.pos();
		stream.seek(positionInfo);
	}
}

// Director 7 font cast members (Font Xtra) keep their font as PFR1 in an
// XMED chunk. Make each a TrueType font under the member's font name, e.g.
// "QuickType Mono *", which the font map and text runs then use
void Cast::loadEmbeddedFonts() {
#ifdef USE_FREETYPE2
	Common::Array<uint32> ids = _castArchive->getResourceIDList(MKTAG('X', 'M', 'E', 'D'));
	for (auto id : ids) {
		Common::SeekableReadStreamEndian *r = _castArchive->getResource(MKTAG('X', 'M', 'E', 'D'), id);
		if (!r)
			continue;
		uint32 size = r->size();
		byte magic[4] = { 0, 0, 0, 0 };
		r->read(magic, 4);
		if (memcmp(magic, "PFR1", 4) != 0) {
			delete r;
			continue;
		}
		Common::Array<byte> data(size);
		r->seek(0);
		r->read(data.data(), size);
		delete r;

		Common::String name;
		Common::SeekableReadStream *ttf = convertPFR1ToTTF(data.data(), size, name);
		if (!ttf || name.empty()) {
			warning("Cast::loadEmbeddedFonts(): XMED %d: PFR1 font '%s' could not be read", id, name.c_str());
			delete ttf;
			continue;
		}
		if (_vm->_wm->_fontMan->registerTTFData(name, ttf))
			debugC(2, kDebugLoading, "Cast::loadEmbeddedFonts(): XMED %d: font '%s'", id, name.c_str());
	}
#endif
}

static bool hasFontData(Graphics::MacFontManager *fontMan, const Common::String &name) {
	for (auto *family : fontMan->getFontFamilies())
		if (family->getName().equalsIgnoreCase(name))
			return true;
	// Windows fonts that a game quirk loaded
	int id = fontMan->getFontIdByName(name);
	if (id == 1 && !fontMan->getFontName(1).equalsIgnoreCase(name))
		return false;
	Graphics::MacFont macFont(id, 12);
	const Graphics::Font *font = fontMan->getFont(&macFont);
	return font && font != macFont.getFallback();
}

// The font that a Windows movie gets for one that is missing, such as Slam
// Dunk Typing's "H Avenir Heavy", which its installer adds. Windows picks
// System (seen in Director 5), and the textFont then answers that name. There
// is no stand-in for System, so use Arial. Returns -1 if the font is there
static int registerMissingWinFont(const Common::String &name, int preferredId = -1) {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	Common::Language lang = g_director->getLanguage();
	if (g_director->getPlatform() != Common::kPlatformWindows || g_director->getVersion() < 400 ||
			lang == Common::JA_JPN || lang == Common::KO_KOR || lang == Common::ZH_CHN || lang == Common::ZH_TWN ||
			name.empty() || hasFontData(fontMan, name))
		return -1;
	debugC(3, kDebugLoading, "registerMissingWinFont: no font '%s', using Arial", name.c_str());
	int id = registerWinFont("Arial", name, preferredId);
	// A font that Windows does have, such as MS Sans Serif, keeps its heights
	if (id != -1)
		setWinFontLineHeights(name, id);
	return id;
}

// A name ending in " *" is a font cast member (Font Asset Xtra). Its own
// outlines are used when loadEmbeddedFonts could convert them (this needs
// FreeType); otherwise draw with the font it was made from, or else a Mac
// font of the same kind. Left to itself the font manager
// falls back to a Latin-1 GUI font, which draws the Mac Roman text it is
// given wrongly: F13's Evil Genius types in "QuickType Mono *", and its
// curly quotes came out as Ò and Ó
Common::String substituteFontMember(const Common::String &name) {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	if (fontMan->getFontFamilies().empty())
		return name;
	if (!name.hasSuffix(" *")) {
		// Text can also name the original font, which only its author had
		// (Pistolgrip in the S.T.A.L.K.E.R. press kit)
		if (!name.empty() && !hasFontData(fontMan, name) && hasFontData(fontMan, name + " *"))
			return name + " *";
		return name;
	}
	if (hasFontData(fontMan, name))
		return name;
	Common::String original(name.c_str(), name.size() - 2);
	if (hasFontData(fontMan, original))
		return original;
	Common::String lower = original;
	lower.toLowercase();
	const char *sub = (lower.contains("mono") || lower.contains("courier") || lower.contains("typewriter"))
		? "Courier" : "Geneva";
	if (!hasFontData(fontMan, sub))
		return name;
	debugC(3, kDebugLoading, "substituteFontMember: no font '%s', using %s", name.c_str(), sub);
	return sub;
}

void Cast::loadFontMapV4(Common::SeekableReadStreamEndian &stream) {
	if (stream.size() == 0)
		return;

	debugC(2, kDebugLoading, "****** Loading FontMap Fmap");

	uint32 mapLength = stream.readUint32();
	/* uint32 namesLength = */ stream.readUint32();
	uint32 bodyStart = stream.pos();
	uint32 namesStart = bodyStart + mapLength;

	/* uint32 unk1 = */ stream.readUint32();
	/* uint32 unk2 = */ stream.readUint32();
	uint32 entriesUsed = stream.readUint32();
	/* uint32 entriesTotal = */ stream.readUint32();
	/* uint32 unk3 = */ stream.readUint32();
	/* uint32 unk4 = */ stream.readUint32();
	/* uint32 unk5 = */ stream.readUint32();

	for (uint32 i = 0; i < entriesUsed; i++) {
		uint32 nameOffset = stream.readUint32();

		uint32 returnPos = stream.pos();
		stream.seek(namesStart + nameOffset);
		uint32 nameLength = stream.readUint32();
		Common::String name = stream.readString(0, nameLength);
		stream.seek(returnPos);

		Common::Platform platform = platformFromID(stream.readUint16());
		uint16 id = stream.readUint16();

		// Map cast font ID to window manager font ID
		FontMapEntry *entry = new FontMapEntry;
		// A Windows movie also lists the fonts of its text members under
		// Mac IDs (VinceWorld's retina.dir has Arial as Mac font 2001), and
		// draws them in that same Windows font: map those too
		int winFont = registerWinFont(name);
		// The Windows player draws the Mac fonts of a movie made on a Mac in
		// the Windows fonts of the movie's cross-platform map: BackPacker's
		// airport signs are in Helvetica, and come out in Arial
		if (winFont == -1 && platform == Common::kPlatformMacintosh && _macFontsToWin.contains(name)) {
			FontXPlatformInfo *xinfo = _macFontsToWin[name];
			winFont = registerWinFont(xinfo->toFont);
			if (winFont != -1)
				entry->fontSizeMap = xinfo->sizeMap;
		}
		// Without such a map, Windows puts Arial in the place of a Mac font
		// it does not know: `number of chars` in Lingo Workshop has Geneva
		// and New York, and real Windows D4 draws both in Arial
		if (winFont == -1 && platform == Common::kPlatformMacintosh && _macFontsToWin.empty() &&
				_vm->getPlatform() == Common::kPlatformWindows && _version < kFileVer500 &&
				(name == "Geneva" || name == "New York" || name == "Chicago"))
			winFont = registerWinFont("Arial");
		if (winFont != -1) {
			entry->toFont = winFont;
		} else if ((platform == Common::kPlatformWindows || _vm->getPlatform() == Common::kPlatformWindows) &&
				_fontXPlatformMap.contains(name)) {
			FontXPlatformInfo *xinfo = _fontXPlatformMap[name];
			entry->toFont = _vm->_wm->_fontMan->registerFontName(xinfo->toFont, id);
			entry->remapChars = xinfo->remapChars;
			entry->sizeMap = xinfo->sizeMap;
		} else {
			Common::String substitute = substituteFontMember(name);
			int missingFont = registerMissingWinFont(substitute, id);
			entry->toFont = missingFont != -1 ? missingFont : _vm->_wm->_fontMan->registerFontName(substitute, id);
		}
		setWinFontLineHeights(name, entry->toFont);
		_fontMap[id] = entry;

		debugC(3, kDebugLoading, "Cast::loadFontMapV4: Mapping %s font %d (%s) to %d", getPlatformAbbrev(platform), id, name.c_str(), _fontMap[id]->toFont);
	}
}

// The font a script names. A Windows movie puts the Mac font of its
// cross-platform map in a Windows font's place, as it does for the fonts of
// its font map
int Cast::getFontIdByName(const Common::String &name) {
	Graphics::MacFontManager *fontMan = _vm->_wm->_fontMan;

	if (isWinD3()) {
		const WinD3FontMap *font = findWinD3Font(name);
		if (font)
			return registerWinD3Font(*font);
	}

	int winFont = registerWinFont(name);
	if (winFont != -1)
		return winFont;

	if (_vm->getPlatform() == Common::kPlatformWindows && _fontXPlatformMap.contains(name)) {
		int id = fontMan->registerFontName(_fontXPlatformMap[name]->toFont);
		setWinFontLineHeights(name, id);
		return id;
	}

	int missingFont = registerMissingWinFont(name);
	if (missingFont != -1)
		return missingFont;

	int id = fontMan->getFontIdByName(name);

	// A Windows font with no Mac font in its place keeps its name, and so
	// its line heights, as in the font map, rather than turn into Geneva,
	// the font of a name the font manager does not know
	const WinFontLineHeights *font = findWinFontLineHeights(name);
	if (font && id == 1) {
		id = fontMan->registerFontName(name);
		fontMan->setLineHeights(id, font->heights, ARRAYSIZE(font->heights));
	}

	return id;
}

enum FXmpTokenType {
	FXMP_TOKEN_WORD,
	FXMP_TOKEN_INT,
	FXMP_TOKEN_STRING,
	FXMP_TOKEN_COLON,
	FXMP_TOKEN_ARROW,
	FXMP_TOKEN_NEWLINE,
	FXMP_TOKEN_EOF,
	FXMP_TOKEN_ERROR
};

const char *const FXmpTokenTypeStrings[] = {
	"WORD",
	"INT",
	"STRING",
	"COLON",
	"ARROW",
	"NEWLINE",
	"EOF",
	"ERROR"
};

struct FXmpToken {
	FXmpTokenType type;
	Common::String str;
};

FXmpToken readFXmpToken(Common::SeekableReadStreamEndian &stream) {
	FXmpToken res;
	res.type = FXMP_TOKEN_ERROR;
	res.str = "";

	char ch = stream.readByte();

	// skip non-newline whitespace
	while (!stream.eos() && (ch == ' ' || ch == '\t' || ch == '\v' || ch == '\f')) {
		ch = stream.readByte();
	}
	if (stream.eos()) {
		res.type = FXMP_TOKEN_EOF;
		return res;
	}

	// skip comment
	bool foundComment = false;
	if (ch == ';') {
		foundComment = true;
	} else if (ch == '-') {
		ch = stream.readByte();
		if (stream.eos()) {
			res.type = FXMP_TOKEN_ERROR;
			warning("BUILDBOT: readFXmpToken: Expected '-' but got EOF");
			return res;
		}
		if (ch != '-') {
			res.type = FXMP_TOKEN_ERROR;
			warning("BUILDBOT: readFXmpToken: Expected '-' but got '%c'", ch);
			return res;
		}
		foundComment = true;
	}
	if (foundComment) {
		while (!stream.eos() && ch != '\r') {
			ch = stream.readByte();
		}
		if (stream.eos()) {
			res.type = FXMP_TOKEN_EOF;
			return res;
		}
	}

	if (Common::isAlpha(ch)) {
		res.type = FXMP_TOKEN_WORD;
		do {
			res.str += ch;
			ch = stream.readByte();
		} while (!stream.eos() && Common::isAlpha(ch));
		if (!stream.eos()) {
			stream.seek(-1, SEEK_CUR);
		}
	} else if (Common::isDigit(ch)) {
		res.type = FXMP_TOKEN_INT;
		do {
			res.str += ch;
			ch = stream.readByte();
		} while (!stream.eos() && Common::isDigit(ch));
		if (!stream.eos()) {
			stream.seek(-1, SEEK_CUR);
		}
	} else if (ch == '"') {
		res.type = FXMP_TOKEN_STRING;
		ch = stream.readByte();
		do {
			res.str += ch;
			ch = stream.readByte();
		} while (!stream.eos() && ch != '"');
		if (stream.eos()) {
			res.type = FXMP_TOKEN_ERROR;
			warning("BUILDBOT: readFXmpToken: Expected '\"' but got EOF");
		}
	} else if (ch == ':') {
		res.type = FXMP_TOKEN_COLON;
		res.str += ch;
	} else if (ch == '=') {
		res.str += ch;
		ch = stream.readByte();
		if (stream.eos()) {
			res.type = FXMP_TOKEN_ERROR;
			warning("BUILDBOT: readFXmpToken: Expected '>' but got EOF");
		} else {
			res.str += ch;
			if (ch == '>') {
				res.type = FXMP_TOKEN_ARROW;
			} else {
				res.type = FXMP_TOKEN_ERROR;
				warning("BUILDBOT: readFXmpToken: Expected '>' but got '%c'", ch);
			}
		}
	} else if (ch == '\r') {
		res.type = FXMP_TOKEN_NEWLINE;
		res.str += ch;
		ch = stream.readByte();
		if (!stream.eos()) {
			if (ch == '\n') {
				res.str += ch;
			} else {
				stream.seek(-1, SEEK_CUR);
			}
		}
	} else {
		res.type = FXMP_TOKEN_ERROR;
		warning("BUILDBOT: readFXmpToken: Unexpected '%c'", ch);
	}

	return res;
}

void Cast::loadFXmp(Common::SeekableReadStreamEndian &stream) {
	debugC(2, kDebugLoading, "****** Loading cross-platform font map FXmp");
	while (readFXmpLine(stream)) {}
}

bool Cast::readFXmpLine(Common::SeekableReadStreamEndian &stream) {
	// return true to keep reading after this line, false to stop

	FXmpToken tok = readFXmpToken(stream);
	if (tok.type == FXMP_TOKEN_NEWLINE) {
		return true;
	}
	if (tok.type == FXMP_TOKEN_EOF) {
		return false;
	}

	// from
	Common::Platform fromPlatform;
	if (tok.type != FXMP_TOKEN_WORD) {
		warning("BUILDBOT: Cast::readFXmpLine: Expected WORD, got %s", FXmpTokenTypeStrings[tok.type]);
		return false;
	}
	if (tok.str.equalsIgnoreCase("Mac")) {
		fromPlatform = Common::kPlatformMacintosh;
	} else if (tok.str.equalsIgnoreCase("Win")) {
		fromPlatform = Common::kPlatformWindows;
	} else {
		warning("BUILDBOT: Cast::readFXmpLine: Expected 'Mac' or 'Win', got '%s'", tok.str.c_str());
		return false;
	}

	tok = readFXmpToken(stream);
	if (tok.type != FXMP_TOKEN_COLON) {
		warning("BUILDBOT: Cast::readFXmpLine: Expected COLON, got %s", FXmpTokenTypeStrings[tok.type]);
		return false;
	}

	Common::String fromFont;
	tok = readFXmpToken(stream);
	if (tok.type == FXMP_TOKEN_WORD || tok.type == FXMP_TOKEN_STRING) {
		fromFont = tok.str;
		tok = readFXmpToken(stream);
	}

	// arrow
	if (tok.type != FXMP_TOKEN_ARROW) {
		warning("BUILDBOT: Cast::readFXmpLine: Expected ARROW, got %s", FXmpTokenTypeStrings[tok.type]);
		return false;
	}

	// to
	tok = readFXmpToken(stream);
	if (tok.type != FXMP_TOKEN_WORD) {
		warning("BUILDBOT: Cast::readFXmpLine: Expected WORD, got %s", FXmpTokenTypeStrings[tok.type]);
		return false;
	}
	if (fromPlatform == Common::kPlatformMacintosh && !tok.str.equalsIgnoreCase("Win")) {
		warning("BUILDBOT: Cast::readFXmpLine: Expected 'Win', got '%s'", tok.str.c_str());
		return false;
	}
	if (fromPlatform == Common::kPlatformWindows && !tok.str.equalsIgnoreCase("Mac")) {
		warning("BUILDBOT: Cast::readFXmpLine: Expected 'Mac', got '%s'", tok.str.c_str());
		return false;
	}

	tok = readFXmpToken(stream);
	if (tok.type != FXMP_TOKEN_COLON) {
		warning("BUILDBOT: Cast::readFXmpLine: Expected COLON, got %s", FXmpTokenTypeStrings[tok.type]);
		return false;
	}

	if (fromFont.empty()) {
		// character mappings
		tok = readFXmpToken(stream);
		while (tok.type != FXMP_TOKEN_NEWLINE && tok.type != FXMP_TOKEN_EOF) {
			if (tok.type != FXMP_TOKEN_INT) {
				warning("BUILDBOT: Cast::readFXmpLine: Expected INT, got %s", FXmpTokenTypeStrings[tok.type]);
				return false;
			}
			byte fromChar = atoi(tok.str.c_str());

			tok = readFXmpToken(stream);
			if (tok.type != FXMP_TOKEN_ARROW) {
				warning("BUILDBOT: Cast::readFXmpLine: Expected ARROW, got %s", FXmpTokenTypeStrings[tok.type]);
				return false;
			}

			tok = readFXmpToken(stream);
			if (tok.type != FXMP_TOKEN_INT) {
				warning("BUILDBOT: Cast::readFXmpLine: Expected INT, got %s", FXmpTokenTypeStrings[tok.type]);
				return false;
			}
			byte toChar = atoi(tok.str.c_str());

			if (fromPlatform == Common::kPlatformMacintosh) {
				_macCharsToWin[fromChar] = toChar;
				debugC(8, kDebugLoading, "Cast::readFXmpLine: Mapping Mac char %d to Win char %d", fromChar, toChar);
			} else {
				_winCharsToMac[fromChar] = toChar;
				debugC(8, kDebugLoading, "Cast::readFXmpLine: Mapping Win char %d to Mac char %d", fromChar, toChar);
			}

			tok = readFXmpToken(stream);
		}
	} else {
		// font mapping
		FontXPlatformInfo *info = new FontXPlatformInfo;

		// to font
		tok = readFXmpToken(stream);
		if (tok.type != FXMP_TOKEN_WORD && tok.type != FXMP_TOKEN_STRING) {
			warning("BUILDBOT: Cast::readFXmpLine: Expected WORD or STRING, got %s", FXmpTokenTypeStrings[tok.type]);
			delete info;
			return false;
		}
		info->toFont = tok.str;

		tok = readFXmpToken(stream);

		// remap characters?
		info->remapChars = true;
		if (tok.type == FXMP_TOKEN_WORD) {
			if (!tok.str.equalsIgnoreCase("Map")) {
				warning("BUILDBOT: Cast::readFXmpLine: Expected 'Map', got '%s'", tok.str.c_str());
				delete info;
				return false;
			}

			tok = readFXmpToken(stream);
			if (tok.str.equalsIgnoreCase("All")) {
				info->remapChars = true;
			} else if (tok.str.equalsIgnoreCase("None")) {
				info->remapChars = false;
			} else {
				warning("BUILDBOT: Cast::readFXmpLine: Expected 'All' or 'None', got '%s'", tok.str.c_str());
				delete info;
				return false;
			}

			tok = readFXmpToken(stream);
		}

		// size mappings
		while (tok.type != FXMP_TOKEN_NEWLINE && tok.type != FXMP_TOKEN_EOF) {
			if (tok.type != FXMP_TOKEN_INT) {
				warning("BUILDBOT: Cast::readFXmpLine: Expected INT, got %s", FXmpTokenTypeStrings[tok.type]);
				delete info;
				return false;
			}
			uint16 fromSize = atoi(tok.str.c_str());

			tok = readFXmpToken(stream);
			if (tok.type != FXMP_TOKEN_ARROW) {
				warning("BUILDBOT: Cast::readFXmpLine: Expected ARROW, got %s", FXmpTokenTypeStrings[tok.type]);
				delete info;
				return false;
			}

			tok = readFXmpToken(stream);
			if (tok.type != FXMP_TOKEN_INT) {
				warning("BUILDBOT: Cast::readFXmpLine: Expected INT, got %s", FXmpTokenTypeStrings[tok.type]);
				delete info;
				return false;
			}
			uint16 toSize = atoi(tok.str.c_str());

			info->sizeMap[fromSize] = toSize;

			tok = readFXmpToken(stream);
		}

		// A Windows font we have no stand-in for is drawn in the Mac font
		// of the Win => Mac mappings, on both platforms.
		// We only handle one fontmap per fromFont (happens in Clone Ranger)
		if (fromPlatform == Common::kPlatformWindows) {
			if (_fontXPlatformMap.contains(fromFont)) {
				warning("Cast::readFxmpLine: Skip second map for font '%s'", fromFont.c_str());
				delete info;
			} else {
				_fontXPlatformMap[fromFont] = info;
				debugC(3, kDebugLoading, "Cast::readFXmpLine: Mapping Win font '%s' to Mac font '%s'", fromFont.c_str(), info->toFont.c_str());
				debugC(4, kDebugLoading, "  Remap characters: %d", info->remapChars);
				for (auto &it : info->sizeMap) {
					debugC(4, kDebugLoading, "  Mapping size %d to %d", it._key, it._value);
				}
			}
		} else if (!_macFontsToWin.contains(fromFont)) {
			_macFontsToWin[fromFont] = info;
			debugC(3, kDebugLoading, "Cast::readFXmpLine: Mapping Mac font '%s' to Win font '%s'", fromFont.c_str(), info->toFont.c_str());
		} else {
			delete info;
		}
	}

	return true;
}

} // End of namespace Director
