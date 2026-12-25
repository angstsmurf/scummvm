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
 */

#include "common/archive.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/compression/unzip.h"
#include "common/macresman.h"
#include "common/tokenizer.h"
#include "graphics/fonts/bdf.h"
#include "graphics/fonts/macfont.h"
#include "graphics/fonts/winfont.h"
#include "graphics/fonts/ttf.h"

#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/macfontmanager.h"

namespace Graphics {

// Source: Apple IIGS Technical Note #41, "Font Family Numbers"
// https://web.archive.org/web/20221006211144/www.1000bit.it/support/manuali/apple/technotes/iigs/tn.iigs.041.html
static const struct FontProto {
	int id;
	Common::Language lang;
	Common::CodePage encoding;
	const char *name;
} defaultFonts[] = {
	{ kMacFontNewYork,		Common::UNK_LANG,	Common::kMacRoman,	"New York" },
	{ kMacFontGeneva,		Common::UNK_LANG,	Common::kMacRoman,	"Geneva" },
	{ kMacFontMonaco,		Common::UNK_LANG,	Common::kMacRoman,	"Monaco" },
	{ kMacFontVenice,		Common::UNK_LANG,	Common::kMacRoman,	"Venice" },
	{ kMacFontLondon,		Common::UNK_LANG,	Common::kMacRoman,	"London" },
	{ kMacFontAthens,		Common::UNK_LANG,	Common::kMacRoman,	"Athens" },
	{ kMacFontSanFrancisco,		Common::UNK_LANG,	Common::kMacRoman,	"San Francisco" },
	{ kMacFontToronto,		Common::UNK_LANG,	Common::kMacRoman,	"Toronto" },
	{ kMacFontCairo,		Common::UNK_LANG,	Common::kMacRoman,	"Cairo" },
	{ kMacFontLosAngeles,		Common::UNK_LANG,	Common::kMacRoman,	"Los Angeles" },
	{ kMacFontZapfDingbats,		Common::UNK_LANG,	Common::kMacRoman,	"Zapf Dingbats" },
	{ kMacFontBookman,		Common::UNK_LANG,	Common::kMacRoman,	"Bookman" },
	{ kMacFontHelveticaNarrow,	Common::UNK_LANG,	Common::kMacRoman,	"Helvetica Narrow" },
	{ kMacFontPalatino,		Common::UNK_LANG,	Common::kMacRoman,	"Palatino" },
	{ kMacFontZapfChancery,		Common::UNK_LANG,	Common::kMacRoman,	"Zapf Chancery" },
	{ kMacFontTimes,		Common::UNK_LANG,	Common::kMacRoman,	"Times" },
	{ kMacFontHelvetica,		Common::UNK_LANG,	Common::kMacRoman,	"Helvetica" },
	{ kMacFontCourier,		Common::UNK_LANG,	Common::kMacRoman,	"Courier" },
	{ kMacFontSymbol,		Common::UNK_LANG,	Common::kMacRoman,	"Symbol" },
	{ kMacFontTaliesin,		Common::UNK_LANG,	Common::kMacRoman,	"Taliesin" }, // mobile?
	{ kMacFontAvantGarde,		Common::UNK_LANG,	Common::kMacRoman,	"Avant Garde" },
	{ kMacFontNewCenturySchoolbook,	Common::UNK_LANG,	Common::kMacRoman,	"New Century Schoolbook" },
	{ kMacFontChicago,		Common::UNK_LANG,	Common::kMacRoman,	"Chicago" },

	// Japanese (names are Shift JIS encoded)
	{ kMacFontOsaka,		Common::JA_JPN,		Common::kUtf8,		"Osaka" },
	{ kMacFontOsakaMono,		Common::JA_JPN,		Common::kUtf8,		"Osaka\x81\x7C\x93\x99\x95\x9D" },

	{ kMacFontNonStandard,		Common::UNK_LANG,	Common::kCodePageInvalid,	NULL }
};

struct AliasProto {
	int id;
	int aliasForId;
	const char *name;
};

static const AliasProto defaultAliases[] = {
	// English names for Japanese fonts
	{ kMacFontOsakaMono,		kMacFontOsakaMono,	"OsakaMono" },

	// Missing Japanese fonts
	// These technically should be separate fonts, not just aliases for Osaka.
	// However, we don't have a free source for these right now.
	{ kMacFontBookMinchoM,		kMacFontOsaka,		"\x96\x7B\x96\xBE\x92\xA9\x81\x7C\x82\x6C" }, // Book Mincho - M
	{ kMacFontMonoGothic,		kMacFontOsakaMono,	"\x93\x99\x95\x9D\x83\x53\x83\x56\x83\x62\x83\x4E" }, // Mono Gothic
	{ kMacFontMonoMing,		kMacFontOsakaMono,	"\x93\x99\x95\x9D\x96\xBE\x92\xA9" }, // Mono Ming
	{ kMacFontMediumGothic,		kMacFontOsaka,		"\x92\x86\x83\x53\x83\x56\x83\x62\x83\x4E\x91\xCC" }, // Medium Gothic
	{ kMacFontMing,			kMacFontOsaka,		"\x8D\xD7\x96\xBE\x92\xA9\x91\xCC" }, // Ming
	{ kMacFontHeiseiMincho,		kMacFontOsaka,		"\x95\xBD\x90\xAC\x96\xBE\x92\xA9" }, // Heisei Mincho
	{ kMacFontHeiseiKakuGothic,	kMacFontOsaka,		"\x95\xBD\x90\xAC\x8A\x70\x83\x53\x83\x56\x83\x62\x83\x4E" }, // Heisei Kaku Gothic

	{ kMacFontNonStandard,		kMacFontNonStandard,	NULL }
};

static const AliasProto latinModeAliases[] = {
	{ kMacFontSystem,		kMacFontChicago,	"System" },
	{ kMacFontApplication,		kMacFontGeneva,		"Application" },

	{ kMacFontNonStandard,		kMacFontNonStandard,	NULL }
};

static const AliasProto japaneseModeAliases[] = {
	{ kMacFontSystem,		kMacFontOsaka,		"System" },
	{ kMacFontApplication,		kMacFontOsaka,		"Application" },

	{ kMacFontNonStandard,		kMacFontNonStandard,	NULL }
};

static const char *const fontStyleSuffixes[] = {
	"Regular",
	"Bold",
	"Italic",
	"Underline",
	"Outline",
	"Shadow",
	"Condense",
	"Extend"
};

// Looks for a style as a word of its own: "Condensed" is part of the name of a
// typeface, not the style Condense
static const char *findStyleSuffix(const char *fontname, const char *suffix) {
	const char *pos = fontname;
	while ((pos = strstr(pos, suffix))) {
		pos += strlen(suffix);
		if (!Common::isLower(*pos))
			return pos - strlen(suffix);
	}

	return nullptr;
}

int parseSlant(const Common::String &fontname) {
	int res = 0;

	for (int i = 1; i < 7; i++)
		if (findStyleSuffix(fontname.c_str(), fontStyleSuffixes[i]))
			res |= (1 << (i - 1));

	return res;
}

Common::String cleanFontName(const Common::String &fontname) {
	const char *pos;
	Common::String f = fontname;
	for (int i = 0; i < 7; i++) {
		if ((pos = findStyleSuffix(f.c_str(), fontStyleSuffixes[i]))) {
			while (pos > f.c_str() && *(pos - 1) == '-')
				pos--;

			f = Common::String(f.c_str(), pos);
		}
	}
	f.trim();

	return f;
}

MacFontManager::MacFontManager(uint32 mode, Common::Language language) : _mode(mode),
	_language(language), _japaneseFontsLoaded(false) {
	for (const FontProto *font = defaultFonts; font->name; font++) {
		if (!_fontInfo.contains(font->id)) {
			FontInfo *info = new FontInfo;
			info->lang = font->lang;
			info->encoding = font->encoding;
			info->name = font->name;
			_fontInfo[font->id] = info;
		}
		if (!_fontIds.contains(font->name)) {
			_fontIds[font->name] = font->id;
		}
	}
	for (const AliasProto *alias = defaultAliases; alias->name; alias++) {
		if (!_fontInfo.contains(alias->id)) {
			FontInfo *info = new FontInfo;
			info->aliasForId = alias->aliasForId;
			info->name = alias->name;
			_fontInfo[alias->id] = info;
		}
		if (!_fontIds.contains(alias->name)) {
			_fontIds[alias->name] = alias->id;
		}
	}
	setLocalizedFonts();

	if (_mode & MacGUIConstants::kWMModeForceBuiltinFonts) {
		_builtInFonts = true;
	} else {
		loadFonts();
	}
}

MacFontManager::~MacFontManager() {
	for (auto &it: _fontInfo)
		delete it._value;
	for (auto &it: _uniFontRegistry)
		delete it._value;
	for (auto &it: _ttfData)
		delete it._value;
	for (auto &it: _fontRegistry)
		delete it._value;
	for (auto &it: _winFontRegistry)
		delete it._value;
	for (auto &it: _fontFamilies)
		delete it;
	for (auto &it: _spacedFonts)
		delete it.spaced;
}

namespace {

// Another font with its characters further apart or closer together
class SpacedFont : public Font {
public:
	SpacedFont(const Font *font, int spacing) : _font(font), _spacing(spacing) {}

	int getFontHeight() const override { return _font->getFontHeight(); }
	Common::String getFontName() const override { return _font->getFontName(); }
	int getFontAscent() const override { return _font->getFontAscent(); }
	int getFontDescent() const override { return _font->getFontDescent(); }
	int getFontLeading() const override { return _font->getFontLeading(); }
	int getMaxCharWidth() const override { return MAX(0, _font->getMaxCharWidth() + _spacing); }
	int getCharWidth(uint32 chr) const override {
		const int width = _font->getCharWidth(chr);
		return width ? MAX(0, width + _spacing) : 0;
	}
	int getKerningOffset(uint32 left, uint32 right) const override { return _font->getKerningOffset(left, right); }
	Common::Rect getBoundingBox(uint32 chr) const override { return _font->getBoundingBox(chr); }
	void drawChar(Surface *dst, uint32 chr, int x, int y, uint32 color) const override { _font->drawChar(dst, chr, x, y, color); }
	void drawChar(ManagedSurface *dst, uint32 chr, int x, int y, uint32 color) const override { _font->drawChar(dst, chr, x, y, color); }
	void drawAlphaChar(Surface *dst, uint32 chr, int x, int y, uint32 color) const override { _font->drawAlphaChar(dst, chr, x, y, color); }
	void drawAlphaChar(ManagedSurface *dst, uint32 chr, int x, int y, uint32 color) const override { _font->drawAlphaChar(dst, chr, x, y, color); }

private:
	const Font *_font;
	int _spacing;
};

} // End of anonymous namespace

const Font *MacFontManager::getSpacedFont(const Font *font, int spacing) {
	if (!font || !spacing)
		return font;
	for (auto &it : _spacedFonts)
		if (it.font == font && it.spacing == spacing)
			return it.spaced;
	SpacedFontEntry entry = { font, spacing, new SpacedFont(font, spacing) };
	_spacedFonts.push_back(entry);
	return entry.spaced;
}

void MacFontManager::setLocalizedFonts() {
	const AliasProto *aliases = latinModeAliases;
	if (_language == Common::JA_JPN) {
		aliases = japaneseModeAliases;
		loadJapaneseFonts();
	}
	for (const AliasProto *alias = aliases; alias->name; alias++) {
		if (_fontInfo.contains(alias->id)) {
			// Overwrite the font info that's already registered in case
			// we're switching languages or something.
			delete _fontInfo[alias->id];
		}
		FontInfo *info = new FontInfo;
		info->aliasForId = alias->aliasForId;
		info->name = alias->name;
		_fontInfo[alias->id] = info;
		_fontIds[alias->name] = alias->id;
	}
}

void MacFontManager::loadFontsBDF() {
	Common::Archive *dat;

	dat = Common::makeZipArchive("classicmacfonts.dat");

	if (!dat) {
		warning("Could not find classicmacfonts.dat. Falling back to built-in fonts");
		_builtInFonts = true;

		return;
	}

	Common::ArchiveMemberList list;
	dat->listMembers(list);

	for (auto &archive : list) {
		Common::SeekableReadStream *stream = dat->createReadStreamForMember(archive->getPathInArchive());

		Graphics::BdfFont *font = Graphics::BdfFont::loadFont(*stream);

		delete stream;

		Common::String fontName;
		MacFont *macfont;

		if (font->getFamilyName() && *font->getFamilyName()) {
			fontName = Common::String::format("%s-%s-%d", font->getFamilyName(), font->getFontSlant(), font->getFontSize());

			macfont = new MacFont(_fontIds.getValOrDefault(font->getFamilyName(), kMacFontNonStandard), font->getFontSize(), parseFontSlant(font->getFontSlant()));
		} else { // Get it from the file name
			fontName = archive->getName();

			// Trim the .bdf extension
			for (int i = fontName.size() - 1; i >= 0; --i) {
				if (fontName[i] == '.') {
					while ((uint)i < fontName.size()) {
						fontName.deleteLastChar();
					}
					break;
				}
			}

			macfont = new MacFont(kMacFontNonStandard);
			macfont->setName(fontName);
		}

		FontMan.assignFontToName(fontName, font);
		//macfont->setFont(font);
		_fontRegistry.setVal(fontName, macfont);

		debugC(5, kDebugLevelMacGUI, " %s", fontName.c_str());
	}

	_builtInFonts = false;

	delete dat;
}

void MacFontManager::loadFonts() {
	Common::Archive *dat;

	dat = Common::makeZipArchive("classicmacfonts.dat");

	if (!dat) {
		warning("Could not find classicmacfonts.dat. Falling back to built-in fonts");
		_builtInFonts = true;

		return;
	}

	Common::ArchiveMemberList list;
	dat->listMembers(list);

	for (auto &archive : list) {
		Common::SeekableReadStream *stream = dat->createReadStreamForMember(archive->getPathInArchive());

		loadFonts(stream);
	}

	_builtInFonts = false;

	delete dat;
}

#ifdef USE_FREETYPE2
/**
 * Find the table of glyphs for full-width kana in a Mac TrueType font: for each
 * glyph, the number of the one to draw in its place. It has to be a plain array.
 *
 * @return offset in the file, or 0 if there is none
 */
static uint32 findFullWidthKana(const byte *data, uint32 morx, uint32 morxSize, uint numGlyphs) {
	const uint kKanaSpacing = 25, kFullWidthKana = 0, kNonContextual = 4;

	// Only the first chain. Its header comes after that of the table
	if (morxSize < 24)
		return 0;
	const byte *chain = data + morx + 8;
	const uint32 numFeatures = READ_BE_UINT32(chain + 8), numSubtables = READ_BE_UINT32(chain + 12);
	if (numFeatures > (morxSize - 24) / 12)
		return 0;

	uint32 flags = 0;
	for (uint32 i = 0; i < numFeatures; i++) {
		const byte *feature = chain + 16 + 12 * i;
		if (READ_BE_UINT16(feature) == kKanaSpacing && READ_BE_UINT16(feature + 2) == kFullWidthKana)
			flags |= READ_BE_UINT32(feature + 4);
	}

	uint32 pos = 24 + 12 * numFeatures;
	for (uint32 i = 0; i < numSubtables && morxSize - pos >= 14; i++) {
		const byte *subtable = data + morx + pos;
		const uint32 length = READ_BE_UINT32(subtable);
		if (length < 14 || length > morxSize - pos)
			break;
		if ((READ_BE_UINT32(subtable + 8) & flags) && (READ_BE_UINT32(subtable + 4) & 0xff) == kNonContextual &&
				READ_BE_UINT16(subtable + 12) == 0 && length >= 14 + 2 * numGlyphs)
			return morx + pos + 14;
		pos += length;
	}

	return 0;
}

/**
 * Let the characters of a Mac TrueType font lead to the full-width glyphs.
 */
static void useFullWidthKana(byte *data, uint32 cmap, uint32 cmapSize, const byte *fullWidth, uint numGlyphs) {
	const uint numTables = cmapSize >= 4 ? READ_BE_UINT16(data + cmap + 2) : 0;
	for (uint i = 0; i < numTables && 12 + 8 * i <= cmapSize; i++) {
		const uint32 offset = READ_BE_UINT32(data + cmap + 8 + 8 * i);
		if (offset >= cmapSize || cmapSize - offset < 16 || READ_BE_UINT16(data + cmap + offset) != 4)
			continue;

		byte *table = data + cmap + offset;
		const uint32 size = cmapSize - offset;
		const uint segX2 = READ_BE_UINT16(table + 6) & ~1;
		if (16 + 4 * segX2 > size)
			continue;

		for (uint seg = 0; seg < segX2; seg += 2) {
			const uint last = READ_BE_UINT16(table + 14 + seg), first = READ_BE_UINT16(table + 16 + segX2 + seg);
			byte *deltaPtr = table + 16 + 2 * segX2 + seg;
			const uint16 delta = READ_BE_UINT16(deltaPtr);
			const uint32 rangePos = 16 + 3 * segX2 + seg;
			const uint range = READ_BE_UINT16(table + rangePos);
			if (last < first || first == 0xffff)
				continue;

			if (range == 0) {
				// The glyphs follow each other, and in Osaka so do the full-width ones
				const uint16 glyph = first + delta;
				if (glyph < numGlyphs)
					WRITE_BE_UINT16(deltaPtr, READ_BE_UINT16(fullWidth + 2 * glyph) - first);
				continue;
			}

			for (uint chr = first; chr <= last; chr++) {
				const uint32 pos = rangePos + range + 2 * (chr - first);
				if (pos + 2 > size)
					break;
				const uint16 value = READ_BE_UINT16(table + pos);
				const uint16 glyph = value + delta;
				if (value && glyph < numGlyphs)
					WRITE_BE_UINT16(table + pos, READ_BE_UINT16(fullWidth + 2 * glyph) - delta);
			}
		}
	}
}

/**
 * Read a TrueType font of the Mac into memory, and make its bitmaps readable for
 * FreeType.
 *
 * The rows of the bitmaps in Osaka follow each other without a gap, and each
 * glyph is filled up to an even number of bytes. If that happens to be the size
 * that the glyph would have with rows of whole bytes, FreeType takes it for such
 * a glyph (see tt_sbit_decoder_load_bitmap()) and garbles it. Store these with
 * rows of whole bytes, and a width that is a multiple of eight, so that there is
 * only one way to read them.
 *
 * Kana and punctuation are proportional in the current Osaka. That of the classic
 * Mac OS had them as wide as kanji, which the font still contains.
 */
static Common::SeekableReadStream *readMacTTF(Common::SeekableReadStream &stream) {
	const uint32 size = stream.size();
	byte *data = (byte *)malloc(size);
	stream.seek(0);
	if (!data || stream.read(data, size) != size) {
		free(data);
		return nullptr;
	}

	uint32 bloc = 0, blocSize = 0, bdat = 0, bdatSize = 0;
	uint32 cmap = 0, cmapSize = 0, morx = 0, morxSize = 0, maxp = 0;
	const uint numTables = size >= 12 ? READ_BE_UINT16(data + 4) : 0;
	for (uint i = 0; i < numTables && 28 + 16 * i <= size; i++) {
		const byte *entry = data + 12 + 16 * i;
		const uint32 tag = READ_BE_UINT32(entry);
		const uint32 offset = READ_BE_UINT32(entry + 8), length = READ_BE_UINT32(entry + 12);
		if (offset > size || length > size - offset)
			continue;
		if (tag == MKTAG('b', 'l', 'o', 'c')) {
			bloc = offset;
			blocSize = length;
		} else if (tag == MKTAG('b', 'd', 'a', 't')) {
			bdat = offset;
			bdatSize = length;
		} else if (tag == MKTAG('c', 'm', 'a', 'p')) {
			cmap = offset;
			cmapSize = length;
		} else if (tag == MKTAG('m', 'o', 'r', 'x')) {
			morx = offset;
			morxSize = length;
		} else if (tag == MKTAG('m', 'a', 'x', 'p') && length >= 6) {
			maxp = offset;
		}
	}

	const uint numGlyphs = maxp ? READ_BE_UINT16(data + maxp + 4) : 0;
	const uint32 fullWidth = morx ? findFullWidthKana(data, morx, morxSize, numGlyphs) : 0;
	if (cmap && fullWidth)
		useFullWidthKana(data, cmap, cmapSize, data + fullWidth, numGlyphs);

	const uint numStrikes = bloc && bdat && blocSize >= 8 ? READ_BE_UINT32(data + bloc + 4) : 0;
	for (uint i = 0; i < numStrikes && 56 + 48 * i <= blocSize; i++) {
		const byte *strike = data + bloc + 8 + 48 * i;
		const uint32 tables = READ_BE_UINT32(strike), numTablesInStrike = READ_BE_UINT32(strike + 8);
		if (strike[46] != 1)
			continue;

		Common::Array<byte *> unclear;
		bool packed = false;

		for (uint32 j = 0; j < numTablesInStrike && tables < blocSize && (j + 1) * 8 <= blocSize - tables; j++) {
			const byte *range = data + bloc + tables + 8 * j;
			const uint first = READ_BE_UINT16(range), last = READ_BE_UINT16(range + 2);
			const uint32 additional = READ_BE_UINT32(range + 4);
			if (last < first || additional >= blocSize || tables + additional + 8 > blocSize)
				continue;

			const byte *index = data + bloc + tables + additional;
			const uint indexFormat = READ_BE_UINT16(index), imageFormat = READ_BE_UINT16(index + 2);
			const uint32 images = READ_BE_UINT32(index + 4);
			const uint entrySize = indexFormat == 1 ? 4 : 2;
			if ((indexFormat != 1 && indexFormat != 3) || imageFormat != 7 ||
					tables + additional + 8 + (last - first + 2) * entrySize > blocSize)
				continue;

			for (uint glyph = 0; glyph <= last - first; glyph++) {
				const byte *entry = index + 8 + glyph * entrySize;
				const uint32 start = images + (entrySize == 4 ? READ_BE_UINT32(entry) : READ_BE_UINT16(entry));
				const uint32 end = images + (entrySize == 4 ? READ_BE_UINT32(entry + 4) : READ_BE_UINT16(entry + 2));
				if (end > bdatSize || start > end || end - start < 8)
					continue;

				// The big metrics (height, width, ...) come first
				byte *image = data + bdat + start;
				const uint height = image[0], width = image[1];
				const uint32 packedSize = (height * width + 7) / 8, unpackedSize = height * ((width + 7) / 8);
				if (width % 8 == 0 || packedSize > end - start - 8)
					continue;
				if (end - start - 8 < unpackedSize)
					packed = true;
				else if (end - start - 8 == unpackedSize)
					unclear.push_back(image);
			}
		}

		// Other fonts do have rows of whole bytes in this format
		if (!packed)
			continue;

		for (byte *image : unclear) {
			const uint height = image[0], width = image[1], pitch = (width + 7) / 8;
			// Glyphs may share an image
			if (width % 8 == 0)
				continue;

			Common::Array<byte> rows(height * pitch, 0);
			for (uint bit = 0; bit < height * width; bit++) {
				if (image[8 + bit / 8] & (0x80 >> (bit % 8)))
					rows[bit / width * pitch + bit % width / 8] |= 0x80 >> (bit % width % 8);
			}
			Common::copy(rows.begin(), rows.end(), image + 8);
			image[1] = pitch * 8;
		}
	}

	return new Common::MemoryReadStream(data, size, DisposeAfterUse::YES);
}
#endif

void MacFontManager::loadJapaneseFonts() {
	if (_japaneseFontsLoaded)
		return;

#ifdef USE_FREETYPE2
	Common::Archive *dat;

	dat = Common::makeZipArchive("japanesemacfonts.dat");

	if (!dat) {
		// Don't look for it again each time a Japanese font is drawn
		_japaneseFontsLoaded = true;

		// Draw Osaka in the font that comes with ScummVM
		Common::SeekableReadStream *cjk = SearchMan.createReadStreamForMember("fonts-cjk.dat");
		dat = cjk ? Common::makeZipArchive(cjk) : nullptr;
		for (int id : { (int)kMacFontOsaka, (int)kMacFontOsakaMono }) {
			Common::SeekableReadStream *file = dat ? dat->createReadStreamForMember("VL-Gothic-Regular.ttf") : nullptr;
			const Common::String key = getFontName(id, 0, kMacFontRegular);
			if (file && !_ttfData.contains(key))
				_ttfData[key] = file->readStream(file->size());
			delete file;
		}
		if (dat)
			warning("Could not find japanesemacfonts.dat, using VL Gothic");
		else
			warning("Could not find japanesemacfonts.dat or fonts-cjk.dat, Japanese text will not show");
		delete dat;
		return;
	}

	Common::ArchiveMemberList list;
	dat->listMembers(list);

	for (auto &archive : list) {
		Common::ScopedPtr<Common::SeekableReadStream> file(dat->createReadStreamForMember(archive->getPathInArchive()));
		Common::SeekableReadStream *stream = file ? readMacTTF(*file) : nullptr;
		if (!stream)
			continue;

		Common::String fontName = archive->getName();

		// Trim the .ttf extension
		for (int i = fontName.size() - 1; i >= 0; --i) {
			if (fontName[i] == '.') {
				while ((uint)i < fontName.size()) {
					fontName.deleteLastChar();
				}
				break;
			}
		}

		// The file of the fixed-width Osaka has the font's English name
		if (_fontIds.contains(fontName))
			fontName = getFontName(_fontIds[fontName]);

		_ttfData[fontName + "-0-0"] = stream;
	}

	delete dat;
#else
	warning("Japanese fonts require FreeType");
#endif

	// Set this to true even if we don't have FreeType so we don't spam warnings.
	_japaneseFontsLoaded = true;
}

void MacFontManager::loadFonts(Common::SeekableReadStream *stream) {
	Common::MacResManager fontFile;

	if (!fontFile.loadFromMacBinary(stream))
		return;

	loadFonts(&fontFile);
}

void MacFontManager::loadFonts(const Common::Path &fileName) {
	Common::MacResManager fontFile;

	if (!fontFile.open(fileName))
		return;

	loadFonts(&fontFile);
}

void MacFontManager::loadMacFont(Common::MacResManager *fontFile, const Common::String &family, Common::SeekableReadStream *fond) {
	int familySlant = parseSlant(family);

	Common::String familyName = cleanFontName(family);

	Graphics::MacFontFamily *fontFamily = new MacFontFamily(familyName);
	fontFamily->load(*fond);

	Common::Array<Graphics::MacFontFamily::AsscEntry> *assoc = fontFamily->getAssocTable();

	bool fontFamilyUsed = false;

	for (uint i = 0; i < assoc->size(); i++) {
		debugC(5, kDebugLevelMacGUI, "size: %d style: %d id: %d", (*assoc)[i]._fontSize, (*assoc)[i]._fontStyle | familySlant,
								(*assoc)[i]._fontID);

		Common::SeekableReadStream *fontstream;
		MacFont *macfont;
		Graphics::MacFONTFont *font;

		fontstream = fontFile->getResource(MKTAG('N', 'F', 'N', 'T'), (*assoc)[i]._fontID);

		if (!fontstream)
			fontstream = fontFile->getResource(MKTAG('F', 'O', 'N', 'T'), (*assoc)[i]._fontID);

#ifdef USE_FREETYPE2
		if (!fontstream) {
			// The sfnt resource should be just a copy of a TTF
			fontstream = fontFile->getResource(MKTAG('s', 'f', 'n', 't'), (*assoc)[i]._fontID);
			Common::String fontName = Common::String::format("%s-%d-0", familyName.c_str(), (*assoc)[i]._fontStyle | familySlant);
			_ttfData[fontName] = fontstream;
			continue;
		}
#endif

		if (!fontstream) {
			if ((*assoc)[i]._fontSize == 0) {
				warning("MacFontManager: Detected possible TrueType FontID %d, but no TrueType support detected", (*assoc)[i]._fontID);
			} else {
				warning("MacFontManager: Unknown FontId: %d", (*assoc)[i]._fontID);
			}
			continue;
		}

		fontFamilyUsed = true;

		font = new Graphics::MacFONTFont;
		font->loadFont(*fontstream, fontFamily, (*assoc)[i]._fontSize, (*assoc)[i]._fontStyle | familySlant);

		delete fontstream;

		Common::String name = fontFamily->getName();

		if (!_fontIds.contains(name)) {
			int id = fontFamily->getFontFamilyId();

			FontInfo *info = new FontInfo;
			info->name = fontFamily->getName();
			if (id >= 0x4000) {
				info->lang = Common::JA_JPN;
				info->encoding = Common::kMacJapanese;
			} else {
				info->encoding = Common::kMacRoman;
			}

			_fontIds[name] = id;
			_fontInfo[id] = info;
		}

		Common::String fontName = Common::String::format("%s-%d-%d", familyName.c_str(), (*assoc)[i]._fontStyle | familySlant, (*assoc)[i]._fontSize);

		macfont = new MacFont(_fontIds.getValOrDefault(familyName, kMacFontNonStandard), (*assoc)[i]._fontSize, (*assoc)[i]._fontStyle | familySlant);
		macfont->setName(fontName);

		FontMan.assignFontToName(fontName, font);
		macfont->setFont(font, false);
		if (_fontRegistry.contains(fontName)) {
			warning("MacFontManager: Overwriting font %s", fontName.c_str());
			delete _fontRegistry.getVal(fontName);
		}
		_fontRegistry.setVal(fontName, macfont);

		debugC(5, kDebugLevelMacGUI, " %s", fontName.c_str());
	}

	if (fontFamilyUsed)
		_fontFamilies.push_back(fontFamily);
	else
		delete fontFamily;
}

void MacFontManager::loadFonts(Common::MacResManager *fontFile) {
	Common::MacResIDArray fonts = fontFile->getResIDArray(MKTAG('F', 'O', 'N', 'D'));
	if (fonts.size() > 0) {
		for (auto &curFont : fonts) {
			Common::SeekableReadStream *fond = fontFile->getResource(MKTAG('F', 'O', 'N', 'D'), curFont);

			Common::String family = fontFile->getResName(MKTAG('F', 'O', 'N', 'D'), curFont);
			loadMacFont(fontFile, family, fond);
			delete fond;
		}
	}
}

void MacFontManager::loadWindowsFont(const Common::Path &fileName) {
	Graphics::WinFont *winFont = new Graphics::WinFont();
	bool isLoaded = winFont->loadFromFON(fileName);

	if (!isLoaded) {
		warning("MacFontManager::loadWindowsFont(): Windows Font data from file %s not loaded",
				fileName.toString(Common::Path::kNativeSeparator).c_str());
		delete winFont;
		return;
	}

	Common::String fontName = winFont->getName();
	_winFontRegistry.setVal(fontName, winFont);
	MacFont *font = new MacFont();
	Common::String fullName = Common::String::format("%s-%d-%d", fontName.c_str(), winFont->getStyle(), winFont->getFontSizeInPointsAtDPI(72));
	font->setName(fullName);
	font->setFont(winFont, false);
	_fontRegistry.setVal(font->getName(), font);

	debugC(1, kDebugLevelMacGUI, "MacFontManager::loadWindowsFont(): Loaded font %s", fullName.c_str());
}

const Font *MacFontManager::getFont(MacFont *macFont) {
	if (_drawSizes.contains(macFont->getId())) {
		int size = _drawSizes.getVal(macFont->getId()).get(macFont->getSize());
		if (size && size != macFont->getSize()) {
			MacFont drawn(macFont->getId(), size, macFont->getSlant());
			const Font *font = getFontAtSize(&drawn);
			macFont->setId(drawn.getId());
			return font;
		}
	}

	return getFontAtSize(macFont);
}

const Font *MacFontManager::getFontAtSize(MacFont *macFont) {
	Common::String name;
	const Font *font = 0;

	debugC(2, kDebugLevelMacGUI, "MacFontManager::getFont(%s), id: %d", getFontName(macFont->getId(), macFont->getSize(), macFont->getSlant(), 0).c_str(), macFont->getId());

	int aliasForId = getFontAliasForId(macFont->getId());
	if (aliasForId > -1) {
		macFont->setId(aliasForId);
	}

	printFontRegistry(3, kDebugLevelMacGUI);

	if (!_builtInFonts) {
		Common::Language lang = getFontLanguage(macFont->getId());
		if (lang == Common::JA_JPN && !_japaneseFontsLoaded) {
			loadJapaneseFonts();
		}
	}

	if (macFont->getName().empty()) {
		name = getFontName(macFont->getId(), macFont->getSize(), macFont->getSlant());
		macFont->setName(name);
	}

	if (_fontRegistry.contains(macFont->getName()))
		return _fontRegistry[macFont->getName()]->getFont();

	if (!_fontRegistry.contains(macFont->getName())) {
		int id = macFont->getId();

		if (_fontInfo.contains(id) && _winFontRegistry.contains(_fontInfo.getVal(id)->name)) {
			font = _winFontRegistry.getVal(_fontInfo.getVal(id)->name);
			const Graphics::WinFont *winfont = (const Graphics::WinFont *)font;

			if (winfont->getFontSizeInPointsAtDPI(72) != macFont->getSize() && winfont->getEmHeight() != macFont->getSize()) {
				Common::String fullFontName = Common::String::format("%s-%d-%d", winfont->getName().c_str(), winfont->getStyle(), winfont->getFontSizeInPointsAtDPI(72));

				if (_winFontRegistry.contains(fullFontName)) {
					font = _winFontRegistry.getVal(fullFontName);
				} else {
					// Generate a scaledFont
					Graphics::WinFont *scaledWinFont = WinFont::scaleFont(winfont, macFont->getSize());
					if (scaledWinFont) {
						debugC(1, kDebugLevelMacGUI, "MacFontManager::getFont(): Generated scaled winFont %s", fullFontName.c_str());

						// register font generated for reuse
						_winFontRegistry.setVal(fullFontName, scaledWinFont);

						font = scaledWinFont;
					}
				}
			}
		}
	}

	if (!font) {
		if (!_fontRegistry.contains(macFont->getName())) {
			// Let's try to generate name
			if (macFont->getSlant() != kMacFontRegular) {
				name = getFontName(macFont->getId(), macFont->getSize(), macFont->getSlant(), true);
				macFont->setName(name);
			}

			if (!_fontRegistry.contains(macFont->getName()))
				generateFontSubstitute(*macFont);
		}

		font = FontMan.getFontByName(macFont->getName());
	}

	if (!font) {
		debugC(1, kDebugLevelMacGUI, "Cannot load font '%s'", macFont->getName().c_str());

		font = FontMan.getFontByName(MacFont(kMacFontSystem, 12).getName());
	}

#ifdef USE_FREETYPE2
	if (!font && !(_mode & MacGUIConstants::kWMModeForceMacFonts)) {

		if (_uniFontRegistry.contains(macFont->getName()) && _uniFontRegistry[macFont->getName()]) {
			return _uniFontRegistry[macFont->getName()];
		}

		// If font is not present in the registry, try to load and store it
		int newId = macFont->getId();
		int newSlant = macFont->getSlant();
		int familyId = getFamilyId(newId, newSlant);

		if (_uniFontRegistry.contains(macFont->getName())) {
			// It is nullptr, meaning that we did not find this font earlier,
			// So skip through all of this and go directly to fallback (next code block)
		} else if ((_mode & kWMModeUnicode) &&
				(((!_fontInfo.contains(familyId))) || (_mode & kWMModeForceMacFontsInWin95))) {
			if (macFont->getSize() <= 0) {
				debugC(1, kDebugLevelMacGUI, "MacFontManager::getFont() - Font size <= 0!");
			}
			font = Graphics::loadTTFFontFromArchive("LiberationSans-Regular.ttf", macFont->getSize(), Graphics::kTTFSizeModeCharacter, 0, 0, _ttfRenderMode);
			_uniFontRegistry.setVal(macFont->getName(), font);
		} else if (_fontInfo.contains(familyId)) {
			font = Graphics::loadTTFFontFromArchive(_fontInfo[familyId]->name, macFont->getSize(), Graphics::kTTFSizeModeCharacter, 0, 0, _ttfRenderMode);

			// We may get nullptr from here, so storing it to avoid multiple tries
			_uniFontRegistry.setVal(macFont->getName(), font);
		} else {
			font = Graphics::loadTTFFontFromArchive("LiberationSans-Regular.ttf", macFont->getSize(), Graphics::kTTFSizeModeCharacter, 0, 0, _ttfRenderMode);
			_uniFontRegistry.setVal(macFont->getName(), font);
		}
	}
#endif

	// We found no font, so switching to a safe fallback
	if (!font) {
		font = macFont->getFallback();

		for (auto &it : _fontInfo) {
			if (it._value->name == macFont->getFallbackName()) {
				macFont->setId(it._key);
			}
		}
	}

	return font;
}

const Font *MacFontManager::getFont(MacFont macFont) {
	return getFont(&macFont);
}

int MacFontManager::parseFontSlant(Common::String slant) {
	slant.toUppercase();
	int slantVal = 0;

	if (slant == "I")
		slantVal |= kMacFontItalic;
	if (slant == "B")
		slantVal |= kMacFontBold;
	if (slant == "R")
		slantVal |= kMacFontRegular;

	return slantVal;
}

int MacFontManager::parseSlantFromName(const Common::String &name) {
	int slantVal = kMacFontRegular; // 0

	Common::StringArray tokens = Common::StringTokenizer(name, " ,").split();
	while (tokens.size()) {
		Common::String subName = tokens.back();
		tokens.pop_back();
		if (subName.equalsIgnoreCase("bold"))
			slantVal |= kMacFontBold;
		if (subName.equalsIgnoreCase("italic"))
			slantVal |= kMacFontItalic;
		if (subName.equalsIgnoreCase("underline"))
			slantVal |= kMacFontUnderline;
		if (subName.equalsIgnoreCase("shadow"))
			slantVal |= kMacFontShadow;
		if (subName.equalsIgnoreCase("outline"))
			slantVal |= kMacFontOutline;
		if (subName.equalsIgnoreCase("condense"))
			slantVal |= kMacFontCondense;
		if (subName.equalsIgnoreCase("extend"))
			slantVal |= kMacFontExtend;
		// If plain is specified at any point, zero out the flags
		if (subName.equalsIgnoreCase("plain"))
			slantVal = kMacFontRegular;
	}
	return slantVal;
}

Common::String MacFontManager::getNameFromSlant(int slantVal) {

	Common::StringArray tokens;
	if (slantVal == kMacFontRegular)
		return Common::String("plain");

	if (slantVal & kMacFontBold)
		tokens.push_back("bold");
	if (slantVal & kMacFontItalic)
		tokens.push_back("italic");
	if (slantVal & kMacFontUnderline)
		tokens.push_back("underline");
	if (slantVal & kMacFontShadow)
		tokens.push_back("shadow");
	if (slantVal & kMacFontOutline)
		tokens.push_back("outline");
	if (slantVal & kMacFontCondense)
		tokens.push_back("condense");
	if (slantVal & kMacFontOutline)
		tokens.push_back("extend");

	if (tokens.begin() == tokens.end())
		return *tokens.begin();

	Common::String result = *tokens.begin();
	for (auto it = tokens.begin() + 1; it != tokens.end(); it++) {
		result += ",";
		result += *it;
	}

	return result;
}

int MacFontManager::registerFontName(Common::String name, int preferredId) {
	// Don't register an empty font name, just return Geneva's ID.
	if (name.empty())
		return 1;

	if (_fontIds.contains(name))
		return _fontIds[name];

	debugC(1, kDebugLevelMacGUI, "MacFontManager::registerFontName('%s', %d)", toPrintable(name).c_str(), preferredId);

	int id;
	if (preferredId > -1 && !_fontInfo.contains(preferredId)) {
		id = preferredId;
	} else {
		// Preferred ID is already registered, find an unused one.
		id = 100;
		while (_fontInfo.contains(id))
			id++;
	}

	FontInfo *info = new FontInfo;
	info->name = name;
	// Mac font IDs from 0x4000 belong to non-Roman scripts. IDs from 0x8000
	// are not Mac script fonts: Windows movies number their font map from
	// there (Egypt's Arial is 0x8001), so only a Japanese game gets Shift JIS
	if ((preferredId >= 0x4000 && preferredId < 0x8000) ||
			(preferredId >= 0x8000 && _language == Common::JA_JPN)) {
		info->lang = Common::JA_JPN;
		info->encoding = (preferredId >= 0x8000) ? Common::kWindows932 : Common::kMacJapanese; // default to Shift JIS
	} else {
		info->encoding = Common::kMacRoman;
	}
	_fontInfo[id] = info;
	_fontIds[name] = id;
	return id;
}

bool MacFontManager::registerTTFData(const Common::String &name, Common::SeekableReadStream *stream, int slant) {
	int id = registerFontName(name);
	Common::String key = getFontName(id, 0, slant);
	if (_ttfData.contains(key)) {
		delete stream;
		return false;
	}
	debugC(1, kDebugLevelMacGUI, "MacFontManager::registerTTFData('%s') as %s", toPrintable(name).c_str(), toPrintable(key).c_str());
	_ttfData[key] = stream;
	return true;
}

void MacFontManager::setLineHeights(int id, const byte *heights, uint count, int slant, const byte *ascents) {
	int key = id * 8 + (slant < 0 ? 4 : slant & (kMacFontBold | kMacFontItalic));
	_lineHeights[key] = SizeTable{heights, count, ascents};
}

const MacFontManager::SizeTable *MacFontManager::findLineHeights(int id, int size, int slant) const {
	int key = id * 8 + (slant & (kMacFontBold | kMacFontItalic));
	if (_lineHeights.contains(key) && _lineHeights.getVal(key).get(size))
		return &_lineHeights.getVal(key);

	key = id * 8 + 4;
	if (_lineHeights.contains(key) && _lineHeights.getVal(key).get(size))
		return &_lineHeights.getVal(key);

	return nullptr;
}

int MacFontManager::getLineHeight(int id, int size, int slant) const {
	const SizeTable *table = findLineHeights(id, size, slant);
	return table ? table->get(size) : 0;
}

int MacFontManager::getLineAscent(int id, int size, int slant) const {
	const SizeTable *table = findLineHeights(id, size, slant);
	return table ? table->getAscent(size) : 0;
}

void MacFontManager::setDrawSizes(int id, const byte *sizes, uint count) {
	_drawSizes[id] = SizeTable{sizes, count, nullptr};
}

int MacFontManager::registerTTFFont(const TTFMap ttfList[]) {
	int defaultValue = 1;
	int realId = 100;
	auto checkId = [&](int id) {
		for (const TTFMap *i = ttfList; i->ttfName; i++) {
			if (_fontInfo.contains(id + i->slant)) {
				return true;
			}
		}
		return false;
	};

	while (checkId(realId))
		realId++;

	for (const TTFMap *i = ttfList; i->ttfName; i++) {
		int id = realId;
		Common::String name = i->ttfName;

		if (name.empty()) {
			if (defaultValue == 1)
				defaultValue = id;
			continue;
		}

		if (_fontIds.contains(name)) {
			if (defaultValue == 1)
				defaultValue = _fontIds[name];
			continue;
		}

		int slant = 0;

		id += slant | i->slant;

		FontInfo *info = new FontInfo;
		info->name = name;
		_fontInfo[id] = info;
		_fontIds[name] = id;
		if (defaultValue == 1)
			defaultValue = id;
	}
	return defaultValue;
}

int MacFontManager::getFamilyId(int newId, int newSlant) {
	if (_fontInfo.contains(newId + newSlant)) {
		return newId + newSlant;
	}
	warning("MacFontManager::getFamilyId(): No font with slant %d found, setting to kMacFontRegular", newSlant);
	return newId;
}

void MacFont::setName(const char *name) {
	_name = name;
}

const Common::String MacFontManager::getFontName(uint16 id, int size, int slant, bool tryGen) {
	Common::String rawName = getFontName(id);
	Common::String n = cleanFontName(rawName);
	int extraSlant = parseFontSlant(rawName);
	// let's try parse slant from name
	if (!extraSlant)
		extraSlant = parseSlantFromName(rawName);

	if (n.empty()) {
		warning("MacFontManager: Requested font ID %d not found. Falling back to Geneva", id);
		n = "Geneva";
	}

	return Common::String::format("%s-%d-%d", n.c_str(), slant | extraSlant, size);
}

const Common::String MacFontManager::getFontName(const MacFont &font) {
	return getFontName(font.getId(), font.getSize(), font.getSlant());
}

int MacFontManager::getFontIdByName(Common::String name) {
	if (_fontIds.contains(name))
		return _fontIds[name];

	for (auto &fontId : _fontIds) {
		if (fontId._key.equalsIgnoreCase(name)) {
			return fontId._value;
		}
	}
	return 1;
}

Common::Language MacFontManager::getFontLanguage(uint16 id) {
	if (!_fontInfo.contains(id)) {
		warning("MacFontManager::getFontLanguage: No _fontInfo entry for font ID %d", id);
		return Common::UNK_LANG;
	}
	if (_fontInfo[id]->aliasForId > -1) {
		return getFontLanguage(_fontInfo[id]->aliasForId);
	}
	return _fontInfo[id]->lang;
}

bool MacFontManager::isUnicodeFont(const Font *font) const {
	if (!font)
		return false;

	// TrueType fonts take Unicode code points, even when the requested
	// family normally uses a legacy bitmap encoding (e.g. Arial fallback).
	for (const auto &entry : _uniFontRegistry) {
		if (entry._value == font)
			return true;
	}
	for (const auto &entry : _fontRegistry) {
		if (entry._value->getFont() == font && entry._value->isTrueType())
			return true;
	}
	return false;
}

Common::CodePage MacFontManager::getFontEncoding(uint16 id) {
	if (!_fontInfo.contains(id)) {
		warning("MacFontManager::getFontEncoding: No _fontInfo entry for font ID %d", id);
		return Common::kCodePageInvalid;
	}
	if (_fontInfo[id]->aliasForId > -1) {
		return getFontEncoding(_fontInfo[id]->aliasForId);
	}
	return _fontInfo[id]->encoding;
}

int MacFontManager::getFontAliasForId(uint16 id) {
	if (!_fontInfo.contains(id)) {
		warning("MacFontManager::getFontAliasForId: No _fontInfo entry for font ID %d", id);
		return -1;
	}
	return _fontInfo[id]->aliasForId;
}

Common::String MacFontManager::getFontName(uint16 id) {
	if (!_fontInfo.contains(id)) {
		warning("MacFontManager::getFontName: No _fontInfo entry for font ID %d", id);
		return "";
	}
	if (_fontInfo[id]->aliasForId > -1) {
		return getFontName(_fontInfo[id]->aliasForId);
	}
	return _fontInfo[id]->name;
}

void MacFontManager::generateFontSubstitute(MacFont &macFont) {
	Common::String name;

	// The Font Manager styles the plain bitmap when the size exists, and only
	// turns to TrueType for other sizes
	if (macFont.getSlant() != kMacFontRegular) {
		name = getFontName(macFont.getId(), macFont.getSize(), kMacFontRegular);

		if (_fontRegistry.contains(name) && !_fontRegistry[name]->isGenerated()) {
			generateFONTFont(macFont, *_fontRegistry[name]);

			return;
		}
	}

#ifdef USE_FREETYPE2
	if (!(_mode & MacGUIConstants::kWMModeForceMacFonts)) {
		// Check if we have TTF data for this font.
		name = getFontName(macFont.getId(), 0, macFont.getSlant());
		if (_ttfData.contains(name)) {
			generateTTFFont(macFont, _ttfData[name]);
			return;
		}
	}
#endif

	// Now try twice the size, then half the size. Fonts seldom have styled
	// versions of their own, so the plain ones count as well: Geneva 36 bold is
	// made from the plain Geneva 18, not from the nearest size (System 6).
	const int slants[2] = { macFont.getSlant(), kMacFontRegular };
	for (int i = 0; i < (macFont.getSlant() == kMacFontRegular ? 1 : 2); i++) {
		for (int size : { macFont.getSize() * 2, macFont.getSize() / 2 }) {
			name = getFontName(macFont.getId(), size, slants[i]);
			if (_fontRegistry.contains(name) && !_fontRegistry[name]->isGenerated()) {
				generateFONTFont(macFont, *_fontRegistry[name]);

				return;
			}
		}
	}

	// No simple substitute was found. Looking for neighborhood fonts

	// First we gather all font sizes for this font
	Common::Array<MacFont *> sizes;
	for (auto &font : _fontRegistry) {
		if (font._value->getId() == macFont.getId() && font._value->getSlant() == macFont.getSlant() && !font._value->isGenerated())
			sizes.push_back(font._value);
	}

	if (sizes.empty()) {
		if (macFont.getSlant() == kMacFontRegular) {
#ifdef USE_FREETYPE2
			// A Japanese font that we don't know is drawn as Osaka
			name = getFontName(kMacFontOsaka, 0, kMacFontRegular);
			if (!(_mode & MacGUIConstants::kWMModeForceMacFonts) && getFontLanguage(macFont.getId()) == Common::JA_JPN &&
					_ttfData.contains(name)) {
				generateTTFFont(macFont, _ttfData[name]);
				return;
			}
#endif
			debugC(1, kDebugLevelMacGUI, "No viable substitute found (1) for font %s", toPrintable(getFontName(macFont)).c_str());
			return;
		}

		// Now let's try to find a regular font
		for (auto &font : _fontRegistry) {
			if (font._value->getId() == macFont.getId() && font._value->getSlant() == kMacFontRegular && !font._value->isGenerated())
				sizes.push_back(font._value);
		}

		if (sizes.empty()) {
#ifdef USE_FREETYPE2
			// A styled font that only has regular TrueType data, such as
			// a font that a game embeds, draws with the regular one
			name = getFontName(macFont.getId(), 0, kMacFontRegular);
			if (!_ttfData.contains(name) && getFontLanguage(macFont.getId()) == Common::JA_JPN)
				name = getFontName(kMacFontOsaka, 0, kMacFontRegular);
			if (!(_mode & MacGUIConstants::kWMModeForceMacFonts) && _ttfData.contains(name)) {
				generateTTFFont(macFont, _ttfData[name]);
				return;
			}
#endif
			debugC(1, kDebugLevelMacGUI, "No viable substitute found (2) for font %s", toPrintable(getFontName(macFont)).c_str());
			return;
		}
	}

	// Now looking for the next larger font, and store the largest one for next check
	MacFont *candidate = nullptr;
	MacFont *maxSize = sizes[0];
	for (uint i = 0; i < sizes.size(); i++) {
		if (sizes[i]->getSize() == macFont.getSize()) { // Same size but regular slant
			candidate = sizes[i];
			break;
		}

		if ((!candidate && sizes[i]->getSize() > macFont.getSize())
				|| (candidate && sizes[i]->getSize() < candidate->getSize()))
			candidate = sizes[i];

		if (sizes[i]->getSize() > maxSize->getSize())
			maxSize = sizes[i];
	}

	if (candidate) {
		generateFONTFont(macFont, *candidate);
		return;
	}

	// Now next smaller font, which is the biggest we have
	generateFONTFont(macFont, *maxSize);
}

#ifdef USE_FREETYPE2
void MacFontManager::generateTTFFont(MacFont &toFont, Common::SeekableReadStream *stream) {
	debugC(1, kDebugLevelMacGUI, "Generating TTF font '%s'", toPrintable(getFontName(toFont)).c_str());

	// TODO: Handle getSlant() flags

	stream->seek(0);
	Font *font = Graphics::loadTTFFont(stream, DisposeAfterUse::NO, toFont.getSize(), Graphics::kTTFSizeModeCharacter, 0, 0, _ttfRenderMode);

	if (!font) {
		warning("Failed to generate font '%s'", toPrintable(getFontName(toFont)).c_str());
		return;
	}

	// The Mac's Osaka has tighter lines than its TrueType version says. These
	// are the line heights in the text members of Japanese Director movies,
	// (9, 12, 14, 24, 30, 36, 48 and 72 points; the others are a guess). The
	// small sizes had bitmaps of their own.
	if (stream == _ttfData.getValOrDefault(getFontName(kMacFontOsaka, 0, kMacFontRegular), nullptr)) {
		const int size = toFont.getSize();
		if (size == 9 || size == 10)
			Graphics::setTTFFontMetrics(font, size + 1, size + 3);
		else if (size == 12)
			Graphics::setTTFFontMetrics(font, 12, 16);
		else
			Graphics::setTTFFontMetrics(font, size, size + size / 4 + size * 43 / 256);
	}

	toFont.setGenerated(true);
	toFont.setFont(font, true);

	FontMan.assignFontToName(getFontName(toFont), font);
	_fontRegistry.setVal(getFontName(toFont), new MacFont(toFont));

	debugC(1, kDebugLevelMacGUI, "Generated font '%s'", toPrintable(getFontName(toFont)).c_str());
}
#endif

void MacFontManager::generateFONTFont(MacFont &toFont, MacFont &fromFont) {
	if (fromFont.isTrueType()) {
		warning("Cannot generate FONT font '%s' from TTF font '%s'", toPrintable(getFontName(toFont)).c_str(), toPrintable(getFontName(fromFont)).c_str());
		return;
	}

	debugC(1, kDebugLevelMacGUI, "Found font substitute for font '%s' as '%s'", toPrintable(getFontName(toFont)).c_str(), toPrintable(getFontName(fromFont)).c_str());

	int slant = kMacFontRegular;
	if (fromFont.getSlant() == kMacFontRegular)
		slant = toFont.getSlant();

	MacFONTFont *fromFONTFont = static_cast<MacFONTFont *>(fromFont.getFont());
	MacFONTFont *font = Graphics::MacFONTFont::scaleFont(fromFONTFont, toFont.getSize(), slant);

	if (!font) {
		warning("Failed to generate font '%s'", toPrintable(getFontName(toFont)).c_str());
		return;
	}

	toFont.setGenerated(true);
	toFont.setFont(font, false);

	FontMan.assignFontToName(getFontName(toFont), font);
	_fontRegistry.setVal(getFontName(toFont), new MacFont(toFont));

	debugC(1, kDebugLevelMacGUI, "Generated font '%s'", toPrintable(getFontName(toFont)).c_str());
}

void MacFont::setFallback(const Font *font, Common::String name) {
	_fallback = font;
	_fallbackName = name;
}

void MacFontManager::printFontRegistry(int debugLevel, uint32 channel) {
		debugC(debugLevel, channel, "Font Registry: %d items", _fontRegistry.size());

		for (auto &font : _fontRegistry) {
			MacFont *f = font._value;
			debugC(debugLevel, channel, "name: '%s' gen:%c ttf:%c ID: %d size: %d slant: %d fallback: '%s'",
				toPrintable(f->getName()).c_str(), f->isGenerated() ? 'y' : 'n', f->isTrueType() ? 'y' : 'n',
				f->getId(), f->getSize(), f->getSlant(), toPrintable(f->getFallbackName()).c_str());
		}
}

} // End of namespace Graphics
