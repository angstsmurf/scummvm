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

#ifndef GRAPHICS_MACGUI_MACFONTMANAGER_H
#define GRAPHICS_MACGUI_MACFONTMANAGER_H

#include "common/language.h"
#include "graphics/fonts/bdf.h"
#include "graphics/fontman.h"

#ifdef USE_FREETYPE2
#include "graphics/fonts/ttf.h"
#endif

namespace Common {
	class SeekableReadStream;
	class MacResManager;
}

namespace Graphics {

struct TTFMap {
	const char *ttfName;
	uint16 slant;
};

class MacFONTFont;
class MacFontFamily;

enum {
	kMacFontNonStandard = -1,
	kMacFontSystem = 0,
	kMacFontApplication = 1,

	kMacFontNewYork = 2,
	kMacFontGeneva = 3,
	kMacFontMonaco = 4,
	kMacFontVenice = 5,
	kMacFontLondon = 6,
	kMacFontAthens = 7,
	kMacFontSanFrancisco = 8,
	kMacFontToronto = 9,
	kMacFontCairo = 11,
	kMacFontLosAngeles = 12,
	kMacFontZapfDingbats = 13,
	kMacFontBookman = 14,
	kMacFontHelveticaNarrow = 15,
	kMacFontPalatino = 16,
	kMacFontZapfChancery = 18,
	kMacFontTimes = 20,
	kMacFontHelvetica = 21,
	kMacFontCourier = 22,
	kMacFontSymbol = 23,
	kMacFontTaliesin = 24,
	kMacFontAvantGarde = 33,
	kMacFontNewCenturySchoolbook = 34,
	kMacFontChicago = 16383,

	kMacFontOsaka = 16384,
	kMacFontBookMinchoM = 16396,
	kMacFontMonoGothic = 16433,
	kMacFontMonoMing = 16435,
	kMacFontOsakaMono = 16436,
	kMacFontMediumGothic = 16640,
	kMacFontMing = 16641,
	kMacFontHeiseiMincho = 16700,
	kMacFontHeiseiKakuGothic = 16701
};

enum {
	kMacFontRegular,
	kMacFontBold = 1,
	kMacFontItalic = 2,
	kMacFontUnderline = 4,
	kMacFontOutline = 8,
	kMacFontShadow = 16,
	kMacFontCondense = 32,
	kMacFontExtend = 64
};

class Font;

struct FontInfo {
	Common::Language lang;
	Common::CodePage encoding;
	int aliasForId;
	Common::String name;

	FontInfo() : lang(Common::UNK_LANG), encoding(Common::kCodePageInvalid), aliasForId(-1) {}
};

class MacFont {
public:
	MacFont(int id = kMacFontSystem, int size = 12, int slant = kMacFontRegular) {
		_id = id;
		_size = size ? size : 12;
		_slant = slant;
		_fallback = FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont);
		_fallbackName = Common::String(((const BdfFont *)_fallback)->getFamilyName());
		_generated = false;
		_truetype = false;
		_font = NULL;
	}

	int getId() const { return _id; };
	void setId(int id) { _id = id; }
	int getSize() const { return _size; }
	int getSlant() const { return _slant; }
	Common::String getName() const { return _name; }
	void setName(Common::String &name) { setName(name.c_str()); }
	void setName(const char *name);
	const Graphics::Font *getFallback() const { return _fallback; }
	bool isGenerated() const { return _generated; }
	void setGenerated(bool gen) { _generated = gen; }
	bool isTrueType() const { return _truetype; }
	Font *getFont() const { return _font; }
	void setFont(Font *font, bool truetype) { _font = font; _truetype = truetype; }
	void setFallback(const Font *font, Common::String name = "");
	Common::String getFallbackName() const { return _fallbackName; }

private:
	int _id;
	int _size;
	int _slant;
	bool _truetype;
	Common::String _name;
	const Graphics::Font *_fallback;
	Common::String _fallbackName;

	bool _generated;
	Font *_font;
};

class MacFontManager {
public:
	MacFontManager(uint32 mode, Common::Language language);
	~MacFontManager();

	void setLocalizedFonts();

	/**
	 * Accessor method to check the presence of built-in fonts.
	 * @return True if there are bult-in fonts.
	 */
	bool hasBuiltInFonts() { return _builtInFonts; }
	/**
	 * Retrieve a font from the available ones.
	 * @param name Name of the desired font.
	 * @param fallback Fallback policy in case the desired font isn't there.
	 * @return The requested font or the fallback.
	 */
	const Font *getFont(MacFont *macFont);
	const Font *getFont(MacFont macFont);

	/**
	 * Return font name from standard ID
	 * @param id ID of the font
	 * @param size size of the font
	 * @return the font name or NULL if ID goes beyond the mapping
	 */
	const Common::String getFontName(uint16 id, int size, int slant = kMacFontRegular, bool tryGen = false);
	const Common::String getFontName(const MacFont &font);
	int getFontIdByName(Common::String name);

	Common::Language getFontLanguage(uint16 id);
	Common::CodePage getFontEncoding(uint16 id);
	bool isUnicodeFont(const Font *font) const;

	/**
	 * Get a font whose characters are some pixels further apart, or closer
	 * together. The manager owns it.
	 * @param font the font to draw with, one of this manager's
	 * @param spacing the pixels to add to the width of each character
	 */
	const Font *getSpacedFont(const Font *font, int spacing);
	int getFontAliasForId(uint16 id);
	Common::String getFontName(uint16 id);

	void loadFonts(Common::SeekableReadStream *stream);
	void loadFonts(const Common::Path &fileName);
	void loadMacFont(Common::MacResManager *fontFile, const Common::String &family, Common::SeekableReadStream *fond);
	void loadFonts(Common::MacResManager *fontFile);
	void loadWindowsFont(const Common::Path &fileName);

	/**
	 * Register a font name if it doesn't already exist.
	 * @param name name of the font
	 * @return the font's ID
	 */
	int registerFontName(Common::String name, int preferredId = -1);

	/**
	 * Give a font name TrueType data, e.g. a font that a game embeds.
	 * The manager takes the stream; it is dropped if the name has some.
	 * @param name name of the font
	 * @param slant the style the data draws, for a family that has a
	 *        file for each of bold and italic
	 * @return true if the data was taken into use
	 */
	bool registerTTFData(const Common::String &name, Common::SeekableReadStream *stream, int slant = kMacFontRegular);

	void forceBuiltinFonts() { _builtInFonts = true; }
	int parseSlantFromName(const Common::String &name);
	Common::String getNameFromSlant(int slantVal);

	const Common::Array<MacFontFamily *> &getFontFamilies() { return _fontFamilies; }

	void printFontRegistry(int debugLevel, uint32 channel);

	int registerTTFFont(const Graphics::TTFMap ttfList[]);

	int getFamilyId(int newId, int newSlant);

	/**
	 * Give the lines of text in a font the heights another system lays them
	 * out with, such as the heights of the Windows fonts a Mac font stands in
	 * for. Sizes past the end of the table, and sizes with a height of 0,
	 * keep the font's own height.
	 * @param id the font's ID
	 * @param heights the line height for each size, from size 0
	 * @param count the number of sizes in the table
	 * @param slant the style the heights are for, bold and italic only: a
	 *        table for one style comes before the one for all styles, set
	 *        with -1
	 * @param ascents optionally, how far below the top of a line its text
	 *        stands for each size, in place of the font's own ascent
	 */
	void setLineHeights(int id, const byte *heights, uint count, int slant = -1, const byte *ascents = nullptr);

	/**
	 * @return the line height set for a font size with setLineHeights,
	 *         or 0 if there is none
	 */
	int getLineHeight(int id, int size, int slant = kMacFontRegular) const;

	/**
	 * @return the ascent set for a font size with setLineHeights, or 0 if
	 *         there is none
	 */
	int getLineAscent(int id, int size, int slant = kMacFontRegular) const;

	/**
	 * Draw the sizes of a font at other sizes, as another system does: the
	 * Windows player of Director 3 gives its fonts more pixels than points.
	 * The size a font is asked for stays its size everywhere else, such as
	 * in getLineHeight. Sizes past the end of the table, and sizes of 0,
	 * keep their own size.
	 * @param id the font's ID
	 * @param sizes the size to draw each size at, from size 0
	 * @param count the number of sizes in the table
	 */
	void setDrawSizes(int id, const byte *sizes, uint count);

#ifdef USE_FREETYPE2
	/**
	 * Set the TTF rendering mode used when loading TTF fonts.
	 * Defaults to kTTFRenderModeMonochrome for classic Mac look.
	 * Set to kTTFRenderModeLight for anti-aliased text.
	 */
	void setTTFRenderMode(TTFRenderMode mode) { _ttfRenderMode = mode; }
	TTFRenderMode getTTFRenderMode() const { return _ttfRenderMode; }
#endif

private:
	void loadFontsBDF();
	void loadFonts();
	void loadJapaneseFonts();

	void generateFontSubstitute(MacFont &macFont);
	void generateFONTFont(MacFont &toFont, MacFont &fromFont);

#ifdef USE_FREETYPE2
	void generateTTFFont(MacFont &toFront, Common::SeekableReadStream *stream);
	TTFRenderMode _ttfRenderMode = Graphics::kTTFRenderModeMonochrome;
#endif

private:
	bool _builtInFonts;
	bool _japaneseFontsLoaded;
	uint32 _mode;
	Common::Language _language;
	Common::HashMap<Common::String, Graphics::Font *, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _winFontRegistry; // Windows ignores the case of font names
	Common::HashMap<Common::String, MacFont *> _fontRegistry;
	Common::Array<MacFontFamily *> _fontFamilies;

	struct SpacedFontEntry {
		const Font *font;
		int spacing;
		Font *spaced;
	};
	Common::Array<SpacedFontEntry> _spacedFonts;

	Common::HashMap<int, FontInfo *> _fontInfo;
	Common::HashMap<Common::String, int> _fontIds;

	struct SizeTable {
		const byte *values;
		uint count;
		const byte *ascents;

		int get(int size) const {
			return (size >= 0 && (uint)size < count) ? values[size] : 0;
		}
		int getAscent(int size) const {
			return (ascents && size >= 0 && (uint)size < count) ? ascents[size] : 0;
		}
	};
	const SizeTable *findLineHeights(int id, int size, int slant) const;
	// Line heights by font ID, for all styles (key id * 8 + 4) or for one
	// of bold and italic (key id * 8 + style)
	Common::HashMap<int, SizeTable> _lineHeights;
	Common::HashMap<int, SizeTable> _drawSizes;

	const Font *getFontAtSize(MacFont *macFont);

	int parseFontSlant(Common::String slant);

	/* Unicode font */
	Common::HashMap<Common::String, const Graphics::Font *> _uniFontRegistry;

	Common::HashMap<Common::String, Common::SeekableReadStream *> _ttfData;
};

} // End of namespace Graphics

#endif
