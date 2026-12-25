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

#ifndef DIRECTOR_CASTMEMBER_TEXT_H
#define DIRECTOR_CASTMEMBER_TEXT_H

#include "director/castmember/castmember.h"

namespace Common {
struct KeyState;
}

namespace Graphics {
class MacText;
}

namespace Director {

class TextCastMember : public CastMember {
public:
	TextCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version, uint8 flags1 = 0, bool asButton = false);
	TextCastMember(Cast *cast, uint16 castId, TextCastMember &source);
	TextCastMember(Cast *cast, uint16 castId);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new TextCastMember(cast, castId, *this)); }

	void setColors(uint32 *fgcolor, uint32 *bgcolor) override;

	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	Graphics::MacText *getWidget();
	bool dropsTypedKey(Graphics::MacText *widget, const Common::KeyState &kbd);

	CollisionTest isWithin(const Common::Rect &bbox, const Common::Point &pos, InkType ink) override;

	bool isEditable() override { return _editable; }
	void setEditable(bool editable) override { _editable = editable; }
	// The original gives the selStart and the selEnd to the field that
	// gets the focus, except when the member itself is editable and has
	// no auto tab: then the field keeps its own selection, which starts
	// as an insertion point before the text. A field that is editable
	// through its sprite always gets them (Director 4 for Mac at
	// 0x42c84, Director 6 for Mac FUN_100bbdc4; T_TYPE01 and T_SEL01).
	bool keepsOwnSelection() const { return _editable && !(_textFlags & kTextFlagAutoTab); }
	bool hasAutoTab() const { return _textFlags & kTextFlagAutoTab; }
	void updateFromWidget(Graphics::MacWidget *widget, bool spriteEditable) override;
	Graphics::TextAlign getAlignment();

	uint32 getBackColor() override;
	void setBackColor(uint32 bgCol) override;
	uint32 getForeColor() override;
	uint32 getForeColor(int start, int end);
	void setForeColor(uint32 fgCol) override;
	void setForeColor(uint32 fgCol, int start, int end);

	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;

	bool hasChunkField(int field) override;
	Datum getChunkField(int field, int start, int end) override;
	bool setChunkField(int field, int start, int end, const Datum &value) override;

	int getLineCount();
	int getLineHeight(int line);
	bool getCharLoc(int charNum, Common::Point &loc) override;

	int getTextHeight();
	bool growsWithText() const;
	bool takesSpriteSize() const;
	Common::Point getFixedFieldSize();
	int getFixedLineHeight() const;
	int getInterLinear() const;
	Graphics::MacText *layOutText();
	int getLaidOutHeight();
	int getLocChar(const Common::Point &loc);

	Common::String getTextFont();
	Common::String getTextFont(int start, int end);
	void setTextFont(const Common::String &fontName);
	void setTextFont(const Common::String &fontName, int start, int end);

	int getTextSize();
	int getTextSize(int start, int end);
	void setTextSize(int textSize);
	void setTextSize(int textSize, int start, int end);

	Common::String getTextStyle();
	Common::String getTextStyle(int start, int end);
	void setTextStyle(const Common::String &textStyle);
	void setTextStyle(const Common::String &textStyle, int start, int end);

	// The member keeps the scroll position, for all of its sprites. As in the
	// projectors, it isn't limited to the length of the text.
	void setScrollTop(int pos);
	void scrollByLine(int count) override;
	void scrollByPage(int count) override;
	int linePosToLocV(int line);
	int locVToLinePos(int locV);

	Common::String formatInfo() override;

	void load() override;
	void unload() override;

	void writeCastData(Common::SeekableWriteStream *writeStream) override;
	uint32 getCastDataSize() override;			// This is the size of the data in the 'CASt' resource
	bool canWriteCastData() override;

	uint32 getSTXTResourceSize();
	uint32 writeSTXTResource(Common::SeekableWriteStream *writeStream, uint32 offset);
	uint8 getFormattingCount();

	// D7: every sprite of the member shows its selection and shares its
	// insertion point, see Score::syncFieldFocus()
	int _selStart = 0;
	int _selEnd = 0;
	int _caretPos = 0;

	uint8 _borderSize;
	uint8 _gutterSize;
	uint8 _boxShadow;
	uint16 _maxHeight;
	uint16 _textHeight;

	uint32 _fontId;
	uint16 _height;
	uint16 _ascent;
	uint16 _fontSize;
	TextType _textType;
	TextAlignType _textAlign;
	uint8 _textShadow;
	int16 _scroll;
	// Setting the wordWrap keeps the height that the text had, -1 if not set
	int _keptHeight = -1;
	byte _textSlant;
	byte _textFlags;
	uint16 _bgpalinfo1, _bgpalinfo2, _bgpalinfo3;
	uint16 _fgpalinfo1, _fgpalinfo2, _fgpalinfo3;
	ButtonType _buttonType;
	bool _editable;
	int _lineSpacing;

	Common::U32String _ftext;
	Common::U32String _ptext;
	Common::String _rtext;
	void importStxt(const Stxt *stxt);
	void importRTE(byte *text);

	Common::U32String getText();
	Common::String getRawText();
	void setRawText(const Common::String &text, bool keepStyles = false, bool isPut = false);
	bool replaceStyledText(const Common::U32String &oldText, const Common::U32String &newText);
	void setTextRunsColor(uint32 color);
	void redrawSpritesNow();

private:
	// The width of a scrolling field's scroll bar in the D3 to D6 projectors
	static const int kFieldScrollBarWidth = 16;
	static const int kFieldScrollBarMinHeight = 31;

	Common::Rect computeFieldDims(const Common::Rect &bbox);
	Graphics::MacWidget *createWindowOrWidget(Common::Rect &bbox, Common::Rect dims, Graphics::MacFont *macFont);

	uint32 _bgcolor;
	uint32 _fgcolor;
	bool _fgColorFromStxt = false; // match the text's color when it is used
	// D4: the colour the end of the text kept when the whole field was given a new one
	bool _endColorKept = false;
	uint16 _endpalinfo1 = 0, _endpalinfo2 = 0, _endpalinfo3 = 0;
	bool _bgColorSet;
};

} // End of namespace Director

#endif
