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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_TEXTXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_TEXTXTRA_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"
#include "common/ustr.h"

#include "director/castmember/castmember.h"

namespace Graphics {
class MacText;
struct MacFontRun;
}

namespace Director {

class XtraCastMember;

namespace TextXtra {

// One style run of the authored text: the style applies from offset
// (in text bytes) up to the next run
struct StyleRun {
	uint32 offset = 0;
	Common::String fontName;
	uint16 fontSize = 12;
	byte slant = 0;			// Mac style bits: bold 1, italic 2, underline 4...
	int16 charSpacing = 0;	// pixels added to the width of each character
	uint16 r = 0, g = 0, b = 0;	// 16-bit components
	uint16 bkR = 0xffff, bkG = 0xffff, bkB = 0xffff;
	Common::String link;	// HREF of a hyperlink, empty elsewhere
	bool ownColor = false;	// coloured by Lingo: black stays black
};

// The alignment of the paragraphs from offset up to the next run
struct ParagraphRun {
	uint32 offset = 0;
	int justification = 0;	// Paige: left, center, right, full
	int lineSpace = 0;		// fixed distance between lines, 0 for that of the fonts
	int spaceBefore = 0;
	int spaceAfter = 0;
	Common::Array<int> tabs;	// where the text after each tab starts, in pixels
	int defaultTab = 0;		// distance of the stops after those, 0 for none
};

// What the member does with text that does not fit its box
enum BoxType {
	kBoxAdjust = 0,
	kBoxScroll = 1,
	kBoxFixed = 2
};

struct XMEDDocument {
	Common::String text;
	Common::Array<StyleRun> runs;
	Common::Array<ParagraphRun> parRuns;	// sorted by offset, first at 0
	uint16 bkR = 0xffff, bkG = 0xffff, bkB = 0xffff;	// member background
};

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);
// new(#text)
CastMember *createEmptyCastMember(Cast *cast, uint16 castId);
bool decodeXMED(const Common::Array<byte> &data, XMEDDocument &doc);
Common::Array<byte> encodeXMED(const XMEDDocument &doc);
bool parseXtraData(const Common::Array<byte> &data, Common::Rect &rect);
int getBoxType(const Common::Array<byte> &data);

} // End of namespace TextXtra

// "Text" Asset Xtra cast member (D7+), display-only in the Projector.
// Successor of the RTE rich text pipeline: both serialize Hermes-Paige
// documents (https://github.com/nmatavka/Hermes-Paige), RTE as binary
// chunks, this one as an ASCII-hex encoded 'XMED' child resource.
class TextXtraCastMember : public CastMember {
public:
	TextXtraCastMember(Cast *cast, uint16 castId);
	TextXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	TextXtraCastMember(Cast *cast, uint16 castId, TextXtraCastMember &source);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new TextXtraCastMember(cast, castId, *this)); }

	void load() override;

	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;
	bool hasOwnColors() override { return true; }
	// D7 never scales text: resizing a text sprite resizes the member's box
	bool neverStretches() override { return true; }
	int getScrollBarWidth() override;
	void scrollByLine(int count) override;
	void scrollByPage(int count) override;
	CollisionTest isWithin(const Common::Rect &bbox, const Common::Point &pos, InkType ink) override;
	bool getOwnBackColor(uint32 &color, Channel *channel = nullptr) override;
	// The scroll bar is part of the picture
	bool drawsOnlyText() override { return !getScrollBarWidth(); }

	bool isEditable() override { return _editable; }
	void updateFromWidget(Graphics::MacWidget *widget, bool spriteEditable) override;

	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;

	bool hasChunkField(int field) override;
	Datum getChunkField(int field, int start, int end) override;
	bool setChunkField(int field, int start, int end, const Datum &value) override;

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	Common::String formatInfo() override;

	bool canWriteCastData() override;
	uint32 getCastDataSize() override;
	void writeCastData(Common::SeekableWriteStream *writeStream) override;
	bool canWriteXMED() const override { return true; }
	uint32 getXMEDResourceSize() override;
	void writeXMEDResource(Common::SeekableWriteStream *writeStream, uint32 offset) override;

	// The HREF of the hyperlink under a point of a sprite showing the member
	Common::String getHyperlinkAt(Channel *channel, Common::Point pos) override;
	bool getCharLoc(int charNum, Common::Point &loc) override;
	int getFullHeight(Graphics::MacText *layout) const;

	Common::U32String _text;
	Common::Array<TextXtra::StyleRun> _runs;	// sorted by offset, first at 0
	Common::Array<TextXtra::ParagraphRun> _parRuns;	// sorted by offset, first at 0; empty: all left
	uint16 _bkR = 0xffff, _bkG = 0xffff, _bkB = 0xffff;
	Datum _color;	// COLORREF set by Lingo, VOID until then
	bool _useHypertextStyles = false;
	bool _editable = false;
	int _fixedLineSpace = 0;
	int _scrollTop = 0;
	Common::String _html;	// the HTML of a member linked to an .htm file

private:
	TextXtra::StyleRun &firstRun();
	uint splitRunAt(uint32 offset);
	void setRunColor(const Datum &color, uint from, uint to);
	Common::U32String getFormattedText(uint32 spriteColor);
	void getRunColor(const TextXtra::StyleRun &run, uint32 spriteColor, uint16 &r, uint16 &g, uint16 &b) const;
	uint32 getUnusedColor(uint32 color, uint32 spriteColor);
	void appendTabbed(Common::U32String &result, uint32 start, uint32 end, int &x,
		const TextXtra::ParagraphRun *paragraph, const Common::U32String &format, Graphics::MacFontRun &fontRun);
	void keepFirstParagraphRun();
	Graphics::TextAlign getAlign();
	Graphics::MacText *layOut(int width, uint32 fgColor);
	void setHtml(const Common::String &html);
	Common::String toHtml();
	bool updateHeight();
	void fitHeight();
	bool isAdjusting() const;
	void setScrollTop(int pos);
	int getLineDistance(Graphics::MacText *text, int pos, bool atBottom, bool half) const;
	void scrollByUnits(int count, bool byPage);
	int getMaxScroll(Graphics::MacText *layout) const;
	Common::Array<byte> encode();

	Common::Array<byte> _xtraData;	// as stored; only its box is updated
};

} // End of namespace Director

#endif
