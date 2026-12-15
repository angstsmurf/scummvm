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

static void setWinFontLineHeights(const Common::String &name, int fontId) {
	const WinFontLineHeights *font = findWinFontLineHeights(name);
	if (font)
		g_director->_wm->_fontMan->setLineHeights(fontId, font->heights, ARRAYSIZE(font->heights));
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
	Common::Array<uint16> ids = _castArchive->getResourceIDList(MKTAG('X', 'M', 'E', 'D'));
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

// A name ending in " *" is a font cast member (Font Asset Xtra). Its own
// outlines are used when loadEmbeddedFonts could convert them (this needs
// FreeType); otherwise draw with the font it was made from, or else a Mac
// font of the same kind. Left to itself the font manager
// falls back to a Latin-1 GUI font, which draws the Mac Roman text it is
// given wrongly: F13's Evil Genius types in "QuickType Mono *", and its
// curly quotes came out as Ò and Ó
Common::String substituteFontMember(const Common::String &name) {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	if (!name.hasSuffix(" *") || fontMan->getFontFamilies().empty() || hasFontData(fontMan, name))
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
		if ((platform == Common::kPlatformWindows || _vm->getPlatform() == Common::kPlatformWindows) &&
				_fontXPlatformMap.contains(name)) {
			FontXPlatformInfo *xinfo = _fontXPlatformMap[name];
			entry->toFont = _vm->_wm->_fontMan->registerFontName(xinfo->toFont, id);
			entry->remapChars = xinfo->remapChars;
			entry->sizeMap = xinfo->sizeMap;
		} else {
			entry->toFont = _vm->_wm->_fontMan->registerFontName(substituteFontMember(name), id);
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

	if (_vm->getPlatform() == Common::kPlatformWindows && _fontXPlatformMap.contains(name)) {
		int id = fontMan->registerFontName(_fontXPlatformMap[name]->toFont);
		setWinFontLineHeights(name, id);
		return id;
	}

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

		// TODO: We should fill _fontXPlatformMap with mappings matching the current platform.
		// We only have Mac fonts right now, though, so we'll always use the Win => Mac mappings.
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
		} else {
			delete info;
		}
	}

	return true;
}

} // End of namespace Director
