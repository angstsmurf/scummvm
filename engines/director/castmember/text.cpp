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

#include "common/events.h"
#include "common/memstream.h"

#include "graphics/macgui/macbutton.h"
#include "graphics/macgui/macwindow.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/castmember/text.h"
#include "director/lingo/lingo-the.h"

namespace Director {

TextCastMember::TextCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version, uint8 flags1, bool asButton)
		: CastMember(cast, castId, stream) {
	_type = kCastText;

	_borderSize = 0;
	_gutterSize = 0;
	_boxShadow = 0;
	_buttonType = kTypeButton;
	_editable = false;
	_maxHeight = _textHeight = 0;

	_bgcolor = 0;
	_fgcolor = 0xff;
	_bgColorSet = false;

	_textFlags = 0;
	_scroll = 0;
	_fontId = 1;
	_fontSize = 12;
	_textType = kTextTypeFixed;
	_textAlign = kTextAlignLeft;
	_textShadow = 0;
	_textSlant = 0;
	_bgpalinfo1 = _bgpalinfo2 = _bgpalinfo3 = 0;
	_fgpalinfo1 = _fgpalinfo2 = _fgpalinfo3 = 0xff;

	// seems like the line spacing is default to 1 in D4
	_lineSpacing = g_director->getVersion() >= 400 ? 1 : 0;

	if (debugChannelSet(4, kDebugLoading)) {
		stream.hexdump(stream.size());
	}

	if (version < kFileVer400) {
		_flags1 = flags1; // region: 0 - auto, 1 - matte, 2 - disabled
		_borderSize = stream.readByte();
		_gutterSize = stream.readByte();
		_boxShadow = stream.readByte();
		_textType = static_cast<TextType>(stream.readByte());
		_textAlign = static_cast<TextAlignType>(stream.readSint16()); // right is -1
		_bgpalinfo1 = stream.readUint16();
		_bgpalinfo2 = stream.readUint16();
		_bgpalinfo3 = stream.readUint16();

		uint32 pad2;
		uint16 pad3;
		uint16 pad4 = 0;
		uint16 totalTextHeight;

		if (version < kFileVer300) {
			pad2 = stream.readUint16();
			if (pad2 != 0) { // In D2 there are values
				warning("TextCastMember: pad2: %x", pad2);
			}

			_initialRect = Movie::readRect(stream);
			pad3 = stream.readUint16();

			_textShadow = stream.readByte();
			_textFlags = stream.readByte();
			if (_textFlags & 0xf8)
				warning("Unprocessed text cast flags: %x", _textFlags & 0xf8);

			totalTextHeight = stream.readUint16();
		} else {
			_scroll = stream.readSint16();
			pad2 = _scroll;
			_initialRect = Movie::readRect(stream);
			// The D3 projector takes the height of a fixed or scrolling
			// field from this word, as D4 does from the one after its rect.
			_maxHeight = stream.readUint16();
			pad3 = _maxHeight;
			_textShadow = stream.readByte();
			_textFlags = stream.readByte(); // 1: editable, 2: auto tab, 4: don't wrap
			_editable = _textFlags & 0x1;
			totalTextHeight = stream.readUint16();
		}

		debugC(2, kDebugLoading, "TextCastMember(): flags1: %d, border: %d gutter: %d shadow: %d textType: %d align: %04x",
				_flags1, _borderSize, _gutterSize, _boxShadow, _textType, _textAlign);
		debugC(2, kDebugLoading, "TextCastMember(): background rgb: 0x%04x 0x%04x 0x%04x, pad2: %x pad3: %d pad4: %d shadow: %d flags: %d totHeight: %d",
				_bgpalinfo1, _bgpalinfo2, _bgpalinfo3, pad2, pad3, pad4, _textShadow, _textFlags, totalTextHeight);
		if (debugChannelSet(2, kDebugLoading)) {
			_initialRect.debugPrint(2, "TextCastMember(): rect:");
		}
	} else if (version >= kFileVer400 && version < kFileVer1200) {
		_flags1 = flags1;
		_borderSize = stream.readByte();
		_gutterSize = stream.readByte();
		_boxShadow = stream.readByte();
		_textType = static_cast<TextType>(stream.readByte());
		_textAlign = static_cast<TextAlignType>(stream.readSint16()); // this is because 'right' is -1? or should that be 255?
		_bgpalinfo1 = stream.readUint16();
		_bgpalinfo2 = stream.readUint16();
		_bgpalinfo3 = stream.readUint16();
		_scroll = stream.readSint16();

		_fontId = 1; // this is in STXT

		_initialRect = Movie::readRect(stream);
		_maxHeight = stream.readUint16();
		_textShadow = stream.readByte();
		_textFlags = stream.readByte(); // 1: editable, 2: auto tab 4: don't wrap
		_editable = _textFlags & 0x1;

		_textHeight = stream.readUint16();
		_textSlant = 0;
		debugC(2, kDebugLoading, "TextCastMember(): flags1: %d, border: %d gutter: %d shadow: %d textType: %d align: %04x",
				_flags1, _borderSize, _gutterSize, _boxShadow, _textType, _textAlign);
		debugC(2, kDebugLoading, "TextCastMember(): background rgb: 0x%04x 0x%04x 0x%04x, shadow: %d flags: %d textHeight: %d",
				_bgpalinfo1, _bgpalinfo2, _bgpalinfo3, _textShadow, _textFlags, _textHeight);
		debugC(2, kDebugLoading, "TextCastMember(): rect: [%s]", _initialRect.toString().c_str());
	} else {
		warning("STUB: Text/ButtonCastMember: Text not yet supported for version v%d (%d)", humanVersion(_cast->_version), _cast->_version);
	}

	if (asButton) {
		_type = kCastButton;
		_buttonType = static_cast<ButtonType>(stream.readUint16BE() - 1);
	}

	// _bgcolor is derived lazily in getBackColor(); keep only _bgpalinfo here.

	_modified = true;
}

TextCastMember::TextCastMember(Cast *cast, uint16 castId, TextCastMember &source)
	: CastMember(cast, castId) {
	_type = source._type;	// kCastText or kCastButton
	// force a load so we can copy the cast resource information
	source.load();
	_loaded = true;

	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	if (cast == source._cast)
		_children = source._children;

	_borderSize = source._borderSize;
	_gutterSize = source._gutterSize;
	_boxShadow = source._boxShadow;
	_maxHeight = source._maxHeight;
	_textHeight = source._textHeight;

	_fontId = source._fontId;
	_fontSize = source._fontSize;
	_textType = source._textType;
	_textAlign = source._textAlign;
	_textShadow = source._textShadow;
	_scroll = source._scroll;
	_textSlant = source._textSlant;
	_textFlags = source._textFlags;
	_bgpalinfo1 = source._bgpalinfo1;
	_bgpalinfo2 = source._bgpalinfo2;
	_bgpalinfo3 = source._bgpalinfo3;
	_fgpalinfo1 = source._fgpalinfo1;
	_fgpalinfo2 = source._fgpalinfo2;
	_fgpalinfo3 = source._fgpalinfo3;
	_buttonType = source._buttonType;
	_editable = source._editable;
	_lineSpacing = source._lineSpacing;

	_keptHeight = source._keptHeight;
	_ftext = source._ftext;
	_ptext = source._ptext;
	_rtext = source._rtext;

	_bgcolor = source._bgcolor;
	_bgColorSet = source._bgColorSet;
	_fgcolor = source._fgcolor;
	_fgColorFromStxt = source._fgColorFromStxt;
	_endColorKept = source._endColorKept;
	_endpalinfo1 = source._endpalinfo1;
	_endpalinfo2 = source._endpalinfo2;
	_endpalinfo3 = source._endpalinfo3;
}

// An empty field, as new(#field) makes it. Director 8.5 for Windows gives
// it a white 200 pixel wide adjust-to-fit box without border or margin,
// 12 point Arial, word wrap on and not editable (measured in real 8.5,
// and the same in the 'CASt' data it saves).
TextCastMember::TextCastMember(Cast *cast, uint16 castId)
	: CastMember(cast, castId) {
	_type = kCastText;
	_loaded = true;

	_borderSize = 0;
	_gutterSize = 0;
	_boxShadow = 0;
	_buttonType = kTypeButton;
	_editable = false;
	_maxHeight = _textHeight = 0;

	_bgcolor = 0;
	_fgcolor = 0xff;
	_bgColorSet = false;

	_textFlags = 0;
	_scroll = 0;
	_fontSize = 12;
	_textType = kTextTypeAdjustToFit;
	_textAlign = kTextAlignLeft;
	_textShadow = 0;
	_textSlant = 0;
	_height = _ascent = 0;
	_bgpalinfo1 = _bgpalinfo2 = _bgpalinfo3 = 0xffff;
	_fgpalinfo1 = _fgpalinfo2 = _fgpalinfo3 = 0;
	_lineSpacing = g_director->getVersion() >= 400 ? 1 : 0;

	_fontId = cast->getFontIdByName(cast->_platform == Common::kPlatformWindows ? "Arial" : "Geneva");
	Graphics::MacFont macFont(_fontId, _fontSize, _textSlant);
	g_director->_wm->_fontMan->getFont(&macFont);
	_fontId = macFont.getId();
	// The empty text still has its one style run, as one read from a file
	_ftext = Common::String::format("\001\016%04x%02x%04x%04x%04x%04x", _fontId, _textSlant, _fontSize, _fgpalinfo1, _fgpalinfo2, _fgpalinfo3);

	_initialRect = Common::Rect(0, 0, 200, 16);
	_boundingRect = _initialRect;
}

// Every run of the text takes the new colour: the member's formatting is
// where the field's widget reads it from when it is built again
void TextCastMember::setTextRunsColor(uint32 color) {
	byte r, g, b;
	if (g_director->_wm->_pixelformat.isCLUT8())
		g_director->_wm->getPaletteEntry(color, r, g, b);
	else
		g_director->_wm->_pixelformat.colorToRGB(color, r, g, b);
	_fgpalinfo1 = (r << 8) | r;
	_fgpalinfo2 = (g << 8) | g;
	_fgpalinfo3 = (b << 8) | b;

	// \001\016 + font id (4), slant (2), size (4), then the colour (3 x 4)
	Common::String rgb = Common::String::format("%04x%04x%04x", _fgpalinfo1, _fgpalinfo2, _fgpalinfo3);
	for (uint i = 0; i + 1 < _ftext.size(); i++) {
		if (_ftext[i] != '\001')
			continue;
		if (_ftext[i + 1] != '\016') {
			i++;	// an escaped \001
			continue;
		}
		uint32 c = (i + 2 < _ftext.size()) ? _ftext[i + 2] : 0;
		bool isHex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
		if (!isHex || i + 24 > _ftext.size())
			continue;
		for (uint j = 0; j < 12; j++)
			_ftext.setChar(rgb[j], i + 12 + j);
		i += 23;
	}
}

// T_FCOL01: real Windows D4 draws a field again as soon as Lingo sets
// the foreColor or the text of its member, without an updateStage.
// Operation: Weather Disaster flashes its feedback text that way.
void TextCastMember::redrawSpritesNow() {
	if (g_director->getVersion() < 400 || g_director->getVersion() >= 500)
		return;
	Movie *movie = g_director->getCurrentMovie();
	if (!movie)
		return;
	Score *score = movie->getScore();
	// Before the first draw of a frame, the frame draw shows it
	if (!score || score->_frameLoadedNotDrawn)
		return;

	bool shown = false;
	for (auto &channel : score->_channels) {
		if (channel->_sprite && channel->_sprite->_cast == this) {
			channel->_contentChanged = true;
			channel->replaceWidget();
			channel->setNeedsDraw();
			shown = true;
		}
	}
	if (!shown)
		return;
	if (movie->getWindow()->render())
		g_director->draw();
}

void TextCastMember::setColors(uint32 *fgcolor, uint32 *bgcolor) {
	if (fgcolor) {
		_fgcolor = *fgcolor;
		_fgColorFromStxt = false;
		// Real D4 gives the new colour to the characters of the field, but
		// not to the end of its text. That keeps the old colour, and so
		// does whatever "put" adds there or puts in place of the whole
		// text afterwards. "set the text" keeps the new colour (T_TRLF01).
		if (g_director->getVersion() >= 400 && g_director->getVersion() < 500 &&
				!_endColorKept && !_ptext.empty()) {
			_endColorKept = true;
			_endpalinfo1 = _fgpalinfo1;
			_endpalinfo2 = _fgpalinfo2;
			_endpalinfo3 = _fgpalinfo3;
		}
		setTextRunsColor(_fgcolor);
	}

	if (bgcolor) {
		_bgcolor = *bgcolor;
		_bgColorSet = true;
	}

	// if we want to keep the format unchanged, then we need to modify _ftext as well
	Graphics::MacText *target = getWidget();
	if (target) {
		target->setColors(_fgcolor, _bgcolor);
	}
	setModified(true);
	redrawSpritesNow();
}

Graphics::TextAlign TextCastMember::getAlignment() {
	switch (_textAlign) {
	case kTextAlignRight:
		return Graphics::kTextAlignRight;
	case kTextAlignCenter:
		return Graphics::kTextAlignCenter;
	case kTextAlignLeft:
	default:
		return Graphics::kTextAlignLeft;
	}
}

void TextCastMember::setBackColor(uint32 bgCol) {
	_bgcolor = bgCol;
	_bgColorSet = true;
	setModified(true);
}

uint32 TextCastMember::getBackColor() {
	if (!_bgColorSet)
		_bgcolor = g_director->_wm->findTextColor(_bgpalinfo1 >> 8, _bgpalinfo2 >> 8, _bgpalinfo3 >> 8);
	return _bgcolor;
}

uint32 TextCastMember::getForeColor() {
	if (_fgColorFromStxt)
		_fgcolor = g_director->_wm->findTextColor(_fgpalinfo1 >> 8, _fgpalinfo2 >> 8, _fgpalinfo3 >> 8);
	return _fgcolor;
}

uint32 TextCastMember::getForeColor(int start, int end) {
	Graphics::MacText *target = getWidget();
	if (target) {
		return target->getTextColor(start, end);
	}
	return getForeColor();
}

void TextCastMember::setForeColor(uint32 fgCol) {
	_fgcolor = fgCol;
	_fgColorFromStxt = false;
	setModified(true);
}

void TextCastMember::setForeColor(uint32 fgCol, int start, int end) {
	Graphics::MacText *target = getWidget();
	if (target) {
		if (target->_wm->_pixelformat.isCLUT8()) {
			byte r, g, b;
			target->_wm->getPaletteEntry(fgCol, r, g, b);
			fgCol = target->_wm->findBestColor(r, g, b);
		}

		return target->setTextColor(fgCol, start, end);
	}
	setModified(true);
}


void TextCastMember::importStxt(const Stxt *stxt) {
	_fontId = stxt->_style.fontId;
	_height = stxt->_style.height;
	_ascent = stxt->_style.ascent;
	_textSlant = stxt->_style.textSlant;
	_fontSize = stxt->_style.fontSize;
	_fgpalinfo1 = stxt->_style.r;
	_fgpalinfo2 = stxt->_style.g;
	_fgpalinfo3 = stxt->_style.b;
	// The color of the first run overrides the fgcolor. In D4 and D5 an empty
	// text has the default style instead, see Stxt::Stxt()
	// The movie's palette may not be loaded yet
	_fgColorFromStxt = true;
	_ftext = stxt->_ftext;
	_ptext = stxt->_ptext;
	_rtext = stxt->_rtext;

	// Rectifying _fontId in case of a fallback font
	Graphics::MacFont macFont(_fontId, _fontSize, _textSlant);
	g_director->_wm->_fontMan->getFont(&macFont);
	_fontId = macFont.getId();

	// If the text is empty, that means we ignored the font and now
	// set the text height to a minimal one.
	//
	// This fixes `number of chars` in Lingo Workshop
	if (growsWithText() && _ftext.empty())
		_initialRect.setHeight(macFont.getSize() + (2 * _borderSize) + _gutterSize + _boxShadow);
}

// Whether the field's box follows the height of its text. The D2
// projector (Spaceship Warlock) measures the text but never resizes the
// member, so there every field keeps the member rect. D3 resizes adjust
// fields (L-Zone FUN_0002e828), as D4 and later do.
bool TextCastMember::growsWithText() const {
	return _textType == kTextTypeAdjustToFit && g_director->getVersion() >= 300;
}

// MacroMind's player for VideoWorks II movies (Adobe Illustrator 88 demo)
// sets both the destRect and the viewRect of the text to the rect of the
// sprite, so the text wraps at its width and is cut off at its height.
bool TextCastMember::takesSpriteSize() const {
	return _cast && _cast->getArchive() && _cast->getArchive()->isVideoWorks();
}

// The text for a MacText. It leaves out the empty last line after a final
// carriage return, but not after a newline. Director counts that line
// in the height of the field (D4 for Windows: one line for "a", two for
// "a" & RETURN).
static Common::U32String widgetText(Common::U32String text) {
	// All of them: \r\n would be one line break
	for (uint i = text.size(); i > 0 && text[i - 1] == '\r'; i--)
		text.setChar('\n', i - 1);
	return text;
}

// A push button as the Windows players frame it: FrameRoundRect with
// corners of 9 by 9 through Director's own round rectangle code (Director 5
// for Windows FUN_00418f70; T_TEXT04 in Director 4, 5 and 6). The Mac
// players call QuickDraw's FrameRoundRect with 10 by 10.
class WindowsButton : public Graphics::MacButton {
public:
	using Graphics::MacButton::MacButton;

protected:
	void drawRoundFrame(const Common::Rect &r, Graphics::MacPlotData &pd) override {
		drawWindowsRoundRect(_wm->getDrawPrimitives(), Common::Rect(r.left, r.top, r.right + 1, r.bottom + 1), 9, 9, 1, _wm->_colorBlack, &pd);
	}
	// T_TEXT07: a circle of 11 by 11 pixels with a dot of 5 by 5
	void drawOval(const Common::Rect &r, bool filled, uint32 color, Graphics::MacPlotData &pd) override {
		drawWindowsOval(_wm->getDrawPrimitives(), r, 1, filled, color, &pd);
	}
};

// A button as the Mac players draw it. The circle and dot of a radio button are
// QuickDraw's FrameOval of 12 by 12 and PaintOval of 6 by 6 (3.1.3 0x42b6a)
class QuickDrawButton : public Graphics::MacButton {
public:
	using Graphics::MacButton::MacButton;

protected:
	void drawOval(const Common::Rect &r, bool filled, uint32 color, Graphics::MacPlotData &pd) override {
		drawMacOval(_wm->getDrawPrimitives(), r, filled, color, &pd);
	}
};

// The player for VideoWorks II movies uses corners of 12 by 12 (version 2.2,
// 0x86ae). The boxes are one pixel further right in version 3.8 (0x190e0),
// but not in 1.00 (0x6b24).
class VideoWorksButton : public QuickDrawButton {
public:
	using QuickDrawButton::QuickDrawButton;

protected:
	void drawRoundFrame(const Common::Rect &r, Graphics::MacPlotData &pd) override {
		_wm->getDrawPrimitives().drawRoundRect1(r, 6, _wm->_colorBlack, false, &pd);
	}
	Common::Point getBoxOffset() const override { return Common::Point(_boxLeft, 2); }

public:
	int _boxLeft = 0;
};

bool textWindowCallback(Graphics::WindowClick click, Common::Event &event, void *ptr) {
	return g_director->getCurrentMovie()->processSysEvent(event);
}

Graphics::MacWidget *TextCastMember::createWindowOrWidget(Common::Rect &bbox, Common::Rect dims, Graphics::MacFont *macFont) {
	Graphics::MacText *widget = nullptr;

	// The D2-D6 projectors wrap the text to the width of the member's rect,
	// whatever the size of the sprite. MacText takes the outer width and
	// subtracts the border, gutter and shadow from it.
	int maxWidth = (takesSpriteSize() ? dims.width() : _initialRect.width()) + _borderSize * 2 + _gutterSize * 2 + _boxShadow;

	widget = new Graphics::MacText(g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, dims.width(), dims.height(), g_director->_wm, widgetText(_ftext), macFont, getForeColor(), getBackColor(), maxWidth, getAlignment(), getInterLinear(), _borderSize, _gutterSize, _boxShadow, !growsWithText() || _keptHeight >= 0, _textType == kTextTypeScrolling);
	widget->setScrollBarTextHeight(_keptHeight);
	widget->setPacedScrolling(g_director->getVersion() >= 400);
	widget->setFixedLineHeight(getFixedLineHeight());
	widget->setWordWrap(!(_textFlags & kTextFlagDoNotWrap));
	widget->setWindowsLayout(g_director->getPlatform() == Common::kPlatformWindows);
	// Window::inkBlitFrom() draws the insertion point
	widget->setCursorOnDestination(true);
	// From D7 on, the score applies the selection of the member
	bool isD7 = g_director->getVersion() >= 700;
	widget->setMarkOnActivate(isD7);
	if (isD7 || keepsOwnSelection())
		widget->setSelRange(0, 0);
	else
		widget->setSelRange(g_director->getCurrentMovie()->_selStart, g_director->getCurrentMovie()->_selEnd);
	// The default border colour is a palette index
	if (g_director->_wm->_pixelformat.bytesPerPixel != 1)
		widget->setBorderColor(g_director->_wm->_colorBlack);
	widget->draw();

	return widget;
}

// The box of a field's text, before the border, gutter and shadow go
// around it
Common::Rect TextCastMember::computeFieldDims(const Common::Rect &bbox) {
	Common::Rect dims(bbox);

	if (takesSpriteSize())
		return dims;

	// TODO: The Mac projectors (D2-D6) inset the text rect by
	// gutter / 2 at the top and bottom, i.e. 2 * (gutter / 2) in total,
	// while MacWidget adds gutter. The two differ for odd gutter sizes.
	// The Windows D3.1 projector insets the top by gutter / 2 and the
	// bottom by gutter - gutter / 2, so there the total is gutter.

	// An adjust-to-fit field grows with its text, so start it no larger
	// than the member rect
	if (growsWithText()) {
		dims.right = MIN<int>(dims.right, dims.left + _initialRect.width());
		dims.bottom = MIN<int>(dims.bottom, dims.top + _initialRect.height());
		if (_keptHeight >= 0)
			dims.bottom = dims.top + _keptHeight;
	} else {
		// Fixed, scrolling and limit fields, and every D2 field. The
		// projectors only check for adjust to fit, so a limit field gets
		// the same box as a fixed one.
		if (g_director->getVersion() < 300) {
			// The D2 projector ignores the size of the sprite in the
			// score and takes the box from the member rect. It has no
			// maximum height and no scroll bar.
			dims.right = dims.left + _initialRect.width();
			dims.bottom = dims.top + _initialRect.height();
		} else {
			// The D3 to D6 projectors ignore the size of the sprite in
			// the score and take the box from the member. The content
			// is the member rect's width, plus the scroll bar of a
			// scrolling field, by _maxHeight; the border, gutter and
			// shadow go around that.
			// The Daedalus Encounter has a 193 pixel wide sprite for
			// its 147 pixel translation field, which would cover the
			// SAVE button.
			dims.right = dims.left + _initialRect.width() + (_textType == kTextTypeScrolling ? kFieldScrollBarWidth : 0);
			dims.bottom = dims.top + _maxHeight;
			// The arrows of the scroll bar always fit (T_TEXT10, real D5)
			if (_textType == kTextTypeScrolling && g_director->getVersion() >= 500)
				dims.bottom = MAX<int>(dims.bottom, dims.top + kFieldScrollBarMinHeight);
		}
	}

	return dims;
}

// The outer size of a field that does not grow with its text: the box
// from computeFieldDims() with the border, gutter and shadow around it,
// as MacWidget adds them. The projectors take it from the member and
// never from the sprite in the score. Total Distortion's control panel
// has a 10 pixel high score sprite for its 12 pixel high Male field,
// which cut off the bottom of the word.
Common::Point TextCastMember::getFixedFieldSize() {
	Common::Rect dims = computeFieldDims(Common::Rect());
	return Common::Point(dims.width() + 2 * _borderSize + 2 * _gutterSize + _boxShadow,
		dims.height() + 2 * _borderSize + _gutterSize + _boxShadow);
}

Graphics::MacWidget *TextCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	Graphics::MacFont *macFont = new Graphics::MacFont(_fontId, _fontSize, _textSlant);
	Graphics::MacWidget *widget = nullptr;
	Common::Rect dims(bbox);

	CastType type = _type;
	ButtonType buttonType = _buttonType;

	// WORKAROUND: In D2/D3 there can be text casts that have button
	// information set in the sprite.
	if (type == kCastText && isButtonSprite(spriteType)) {
		type = kCastButton;
		buttonType = ButtonType(spriteType - 8);
	}

	switch (type) {
	case kCastText:
		dims = computeFieldDims(bbox);
		widget = createWindowOrWidget(bbox, dims, macFont);
		((Graphics::MacText *)widget)->setScrollPos(_scroll);
		if (_textType != kTextTypeScrolling) {
			((Graphics::MacText *)widget)->setEditable(channel->_sprite->_editable || _editable);
		}

		// since we disable the ability of setActive in setEdtiable, then we need to set active widget manually
		// (from D7 on, Score::autoFocusField() does that)
		if (g_director->getVersion() < 700 && (channel->_sprite->_editable || _editable)) {
			Graphics::MacWidget *activeWidget = g_director->_wm->getActiveWidget();
			if (activeWidget == nullptr || !activeWidget->isEditable())
				g_director->_wm->setActiveWidget(widget);
		}
		break;

	case kCastButton:
		// note that we use _initialRect for the dimensions of the button;
		// the values provided in the sprite bounding box are ignored,
		// except in VideoWorks II movies. MacButton adds its frame or box to
		// that size, but there the sprite has room for both (version 2.2,
		// 0x862e and 0x866e).
		if (takesSpriteSize()) {
			const bool push = buttonType == kTypeButton;
			dims.setWidth(MAX(dims.width() - (push ? 4 : 16), 1));
			dims.setHeight(MAX(dims.height() - (push ? 4 : 0), 1));
		} else {
			dims.setWidth(_initialRect.width());
			dims.setHeight(_initialRect.height());
		}
		if (takesSpriteSize()) {
			VideoWorksButton *button = new VideoWorksButton(Graphics::MacButtonType(buttonType), getAlignment(), g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, dims.width(), dims.height(), g_director->_wm, _ftext, macFont, getForeColor(), getBackColor());
			if (_cast->getArchive()->getVideoWorksVersion() == kVWVersionTour38)
				button->_boxLeft = 1;
			widget = button;
		} else if (g_director->getPlatform() == Common::kPlatformWindows)
			widget = new WindowsButton(Graphics::MacButtonType(buttonType), getAlignment(), g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, dims.width(), dims.height(), g_director->_wm, _ftext, macFont, getForeColor(), getBackColor());
		else
			widget = new QuickDrawButton(Graphics::MacButtonType(buttonType), getAlignment(), g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, dims.width(), dims.height(), g_director->_wm, _ftext, macFont, getForeColor(), getBackColor());
		widget->_focusable = true;
		((Graphics::MacText *)widget)->setWordWrap(!(_textFlags & kTextFlagDoNotWrap));
		((Graphics::MacText *)widget)->setWindowsLayout(g_director->getPlatform() == Common::kPlatformWindows);

		// Window::inkBlitFrom() inverts a pressed button
		((Graphics::MacButton *)widget)->setInvertOnDestination(true);
		((Graphics::MacButton *)widget)->setHilite(_hilite);
		((Graphics::MacButton *)widget)->setCheckBoxType(g_director->getCurrentMovie()->_checkBoxType);
		((Graphics::MacButton *)widget)->draw();
		break;

	default:
		break;
	}

	delete macFont;
	return widget;
}

// A "limit to field size" field stops taking keys once its text fills one
// line. The D4 projector checks this right before it hands a key to
// TextEdit (in the Mac player, after the keyDown scripts have passed the
// key on). With no selection, any key but backspace
// is dropped if the width of the whole text, plus the width of an "n" and
// 6 pixels, is more than the width of the member's rect. It measures in the
// style of the first character and doesn't look at the key itself, so a full
// field drops arrow keys and Return as well. Tab never gets this far: it
// moves to the next editable field.
bool TextCastMember::dropsTypedKey(Graphics::MacText *widget, const Common::KeyState &kbd) {
	if (_type != kCastText || _textType != kTextTypeLimit || !widget || !widget->isEditable())
		return false;

	if (kbd.keycode == Common::KEYCODE_BACKSPACE || kbd.keycode == Common::KEYCODE_TAB)
		return false;

	// Leave ScummVM's own cut, copy and paste shortcuts alone.
	if (kbd.flags & (Common::KBD_ALT | Common::KBD_CTRL | Common::KBD_META))
		return false;

	if (widget->hasSelection())
		return false;

	Graphics::MacFont macFont(widget->getTextFont(0, 0), widget->getTextSize(0, 0), widget->getTextSlant(0, 0));
	const Graphics::Font *font = g_director->_wm->_fontMan->getFont(macFont);
	if (!font)
		return false;

	int textWidth = font->getStringWidth(widget->getPlainText());
	bool full = textWidth + font->getCharWidth('n') + 6 > _initialRect.width();
	debugC(3, kDebugEvents, "TextCastMember::dropsTypedKey(): text width %d, 'n' width %d, field width %d: %s",
		textWidth, font->getCharWidth('n'), _initialRect.width(), full ? "dropped" : "kept");
	return full;
}

Graphics::MacText *TextCastMember::getWidget() {
	// FIXME: The cast member should be the source of truth for the widget.
	// You don't have the issue you have with e.g. bitmaps where the channel
	// can stretch: all sprites of the cast member have the same dimensions.
	// There is technically a small window between typing something in and hitting
	// enter/defocusing where other copies of the widget are out of sync,
	// but they will resync pretty quickly.
	Channel *toEdit = nullptr;
	Common::Array<Channel *> channels = g_director->getCurrentMovie()->getScore()->_channels;
	for (uint i = 0; i < channels.size(); i++) {
		if (channels[i]->_sprite->_cast == this) {
			toEdit = channels[i];
			break;
		}
	}
	if (toEdit) {
		Common::Rect bbox = toEdit->getBbox();
		if (!toEdit->_widget)
			toEdit->_widget = createWidget(bbox, toEdit, toEdit->_sprite->getMemberType());
		return (Graphics::MacText *)toEdit->_widget;
	}
	return (Graphics::MacText *)_widget;
}

CollisionTest TextCastMember::isWithin(const Common::Rect &bbox, const Common::Point &pos, InkType ink) {
	if (!bbox.contains(pos))
		return kCollisionNo;

	Graphics::MacText *target = getWidget();
	if (!target)
		return kCollisionYes;

	Graphics::MacWindowConstants::WindowClick result = target->isInScrollBar(pos.x, pos.y);
	if (result == Graphics::MacWindowConstants::kBorderScrollDown ||
			result == Graphics::MacWindowConstants::kBorderScrollUp)
		return kCollisionHole;

	return kCollisionYes;
}

void TextCastMember::importRTE(byte *text) {
	//assert(rteList.size() == 3);
	//child0 is probably font data.
	//child1 is the raw text.
	_rtext = _ptext = _ftext = Common::String((char*)text);
	//child2 is positional?
}

// T_TEXT09: in real Windows D4, text that "put" adds to a field or puts into
// a part of it takes the style of the character at that place, or of the last
// one at the end. The rest of the text keeps its styles. Returns false if the
// formatted text isn't the old text.
bool TextCastMember::replaceStyledText(const Common::U32String &oldText, const Common::U32String &newText) {
	static const uint kFormatSize = 24;	// see setTextRunsColor()

	Common::Array<Common::U32String> formats;
	Common::Array<uint> styles;	// for each character, an index into formats
	for (uint i = 0; i < _ftext.size(); i++) {
		uint32 c = _ftext[i];
		if (c == '\001' && i + 1 < _ftext.size()) {
			if (_ftext[i + 1] == '\016') {
				if (i + kFormatSize > _ftext.size())
					return false;
				formats.push_back(_ftext.substr(i, kFormatSize));
				i += kFormatSize - 1;
				continue;
			}
			i++;	// an escaped \001
		}
		uint pos = styles.size();
		if (c == '\n')
			c = '\r';
		if (formats.empty() || pos >= oldText.size() || c != oldText[pos])
			return false;
		styles.push_back(formats.size() - 1);
	}
	if (styles.empty() || styles.size() != oldText.size())
		return false;

	// What changed is between the common start and the common end
	uint shorter = MIN(oldText.size(), newText.size());
	uint start = 0;
	while (start < shorter && oldText[start] == newText[start])
		start++;
	uint end = 0;
	while (end < shorter - start && oldText[oldText.size() - 1 - end] == newText[newText.size() - 1 - end])
		end++;
	uint insertedStyle = styles[MIN<uint>(start, styles.size() - 1)];
	if (_endColorKept && start >= styles.size()) {
		// Text added at the end takes the colour the end of the text kept
		Common::U32String format = formats[insertedStyle];
		Common::String rgb = Common::String::format("%04x%04x%04x", _endpalinfo1, _endpalinfo2, _endpalinfo3);
		for (uint j = 0; j < 12; j++)
			format.setChar(rgb[j], 12 + j);
		formats.push_back(format);
		insertedStyle = formats.size() - 1;
	}

	Common::U32String result;
	int current = -1;
	for (uint i = 0; i < newText.size(); i++) {
		uint style = insertedStyle;
		if (i < start)
			style = styles[i];
		else if (i >= newText.size() - end)
			style = styles[oldText.size() - (newText.size() - i)];
		if ((int)style != current) {
			result += formats[style];
			current = style;
		}
		if (newText[i] == '\001')
			result += '\001';
		result += newText[i];
	}
	_ftext = result;
	return true;
}

void TextCastMember::setRawText(const Common::String &text, bool keepStyles, bool isPut) {
	// Text from a script always goes back to the top (T_SCRL01, and 0x1008aef8
	// in the Mac D5 projector)
	setScrollTop(0);

	// A "put" of the whole text takes the colour kept at the end of the
	// text, even when the text is the same as before
	bool endColor = isPut && _endColorKept;
	// Do nothing if text did not change
	if (_ptext.equals(Common::U32String(text)) && (!endColor || keepStyles))
		return;

	_keptHeight = -1;
	Common::U32String oldText = _ptext;
	_ptext = Common::U32String(text);
	if (g_director->getVersion() >= 700) {
		// The selection stays, as far as the new text goes (T_FOCP01)
		Movie *movie = g_director->getCurrentMovie();
		if (movie && movie->getScore())
			movie->getScore()->holdFieldSelection();
		int size = _ptext.size();
		_selStart = MIN(_selStart, size);
		_selEnd = MIN(_selEnd, size);
		_caretPos = MIN(_caretPos, size);
	}
	// Keep the raw text in the field's native encoding, as loaded from STXT
	_rtext = _ptext.encode(detectFontEncoding(_cast->_platform, _fontId));

	if (!keepStyles || _ptext.empty() || !replaceStyledText(oldText, _ptext)) {
		if (endColor) {
			_fgpalinfo1 = _endpalinfo1;
			_fgpalinfo2 = _endpalinfo2;
			_fgpalinfo3 = _endpalinfo3;
			_fgColorFromStxt = true;
		}
		_endColorKept = false;
		// All of a new text gets the cached style, which is that of the last run in the STXT
		Common::U32String formatting = Common::String::format("\001\016%04x%02x%04x%04x%04x%04x", _fontId, _textSlant, _fontSize, _fgpalinfo1, _fgpalinfo2, _fgpalinfo3);
		_ftext = formatting + _ptext;
	}
	setModified(true);

	Graphics::MacText *target = getWidget();
	if (target) {
		// T_TEXT08: in Windows D4 the field that is being typed in keeps its
		// insertion point and selection when a script changes the text
		bool keepPosition = target->_active && target->isEditable() &&
			g_director->getVersion() >= 400 && g_director->getVersion() < 500 &&
			g_director->getPlatform() == Common::kPlatformWindows;
		Graphics::MacText::EditPosition position;
		if (keepPosition)
			position = target->getEditPosition();
		target->setText(widgetText(_ftext));
		if (keepPosition)
			target->setEditPosition(position);
	}
	redrawSpritesNow();
}

int TextCastMember::getLineCount() {
	Graphics::MacText *target = getWidget();
	if (target) {
		return target->getRowCount();
	}
	warning("TextCastMember::getLineCount(): no widget available, returning 0");
	return 0;
}

// T_CPOS01 (real D7): the left edge of the character on its line's
// baseline, measured from the line's start even in a centred field (a
// #text member adds the centring). D5 adds it for fields as well, and keeps
// the spaces at the end of a wrapped line inside the field (T_TEXT10). 0 counts as 1, the place after the
// last character is valid and anything further out gives point(0, 0)
bool TextCastMember::getCharLoc(int charNum, Common::Point &loc) {
	Graphics::MacText *text = layOutText();
	bool aligned = g_director->getVersion() < 600;
	bool found = text->getCharPos(MAX(charNum, 1) - 1, loc, aligned);
	if (aligned)
		loc.x = MIN<int>(loc.x, _initialRect.width() - 1);
	delete text;
	if (!found)
		loc = Common::Point(0, 0);
	return true;
}

// The character at a place in the text, scrolled off or not (T_WRAP01)
int TextCastMember::getLocChar(const Common::Point &loc) {
	Graphics::MacText *text = layOutText();
	const int pos = text->getCharAt(loc.x, loc.y);
	delete text;
	return pos;
}

int TextCastMember::getLineHeight(int line) {
	Graphics::MacText *target = getWidget();
	if (target) {
		return target->getLineHeight(line);
	}
	warning("TextCastMember::getLineHeight(): no widget available, returning 0");
	return 0;
}

// D4 dictionary book said this is line spacing
int TextCastMember::getTextHeight() {
	Graphics::MacText *target = getWidget();
	if (target) {
		return target->getLineSpacing();
	}
	return _lineSpacing;
}

Common::String TextCastMember::getTextFont() {
	Graphics::MacText *target = getWidget();
	if (target) {
		int fontId = target->getTextFont();
		return g_director->_wm->_fontMan->getFontName(fontId);
	}
	return g_director->_wm->_fontMan->getFontName(_fontId);
}

Common::String TextCastMember::getTextFont(int start, int end) {
	Graphics::MacText *target = getWidget();
	if (target) {
		int fontId = target->getTextFont(start, end);
		return g_director->_wm->_fontMan->getFontName(fontId);
	}
	return g_director->_wm->_fontMan->getFontName(_fontId);
}

void TextCastMember::setTextFont(const Common::String &fontName) {
	int fontId = _cast->getFontIdByName(fontName);
	Graphics::MacText *target = getWidget();
	_fontId = fontId;
	if (!target)
		return;
	target->enforceTextFont((uint16)fontId);
	_ftext = target->getTextChunk(0, 0, -1, -1, true);
	_keptHeight = -1;
	setModified(true);
	redrawSpritesNow();
}

void TextCastMember::setTextFont(const Common::String &fontName, int start, int end) {
	Graphics::MacText *target = getWidget();
	if (!target)
		return;
	target->setTextFont((uint16) _cast->getFontIdByName(fontName), start, end);
	_ftext = target->getTextChunk(0, 0, -1, -1, true);
	_keptHeight = -1;
	setModified(true);
	redrawSpritesNow();
}

Common::U32String TextCastMember::getText() {
	return _ptext;
}

Common::String TextCastMember::getRawText() {
	return _rtext;
}

int TextCastMember::getTextSize() {
	Graphics::MacText *target = getWidget();
	if (target) {
		return target->getTextSize();
	}

	return _fontSize;
}

int TextCastMember::getTextSize(int start, int end) {
	Graphics::MacText *target = getWidget();
	if (target) {
		return target->getTextSize(start, end);
	}

	return _fontSize;
}

void TextCastMember::setTextSize(int textSize) {
	Graphics::MacText *target = getWidget();
	if (target) {
		target->setTextSize(textSize);
		_ftext = target->getTextChunk(0, 0, -1, -1, true);
		_keptHeight = -1;
		target->draw();
	}
	_fontSize = textSize;
	setModified(true);
	redrawSpritesNow();
}

void TextCastMember::setTextSize(int textSize, int start, int end) {
	Graphics::MacText *target = getWidget();
	if (target) {
		target->setTextSize(textSize, start, end);
		_ftext = target->getTextChunk(0, 0, -1, -1, true);
		_keptHeight = -1;
		target->draw();
	}
	setModified(true);
	redrawSpritesNow();
}

Common::String TextCastMember::getTextStyle() {
	int slantVal = _textSlant;
	Graphics::MacText *target = getWidget();
	if (target) {
		slantVal = target->getTextSlant();
	}
	return g_director->_wm->_fontMan->getNameFromSlant(slantVal);
}

Common::String TextCastMember::getTextStyle(int start, int end) {
	int slantVal = _textSlant;
	Graphics::MacText *target = getWidget();
	if (target) {
		slantVal = target->getTextSlant(start, end);
	}
	return g_director->_wm->_fontMan->getNameFromSlant(slantVal);
}

void TextCastMember::setTextStyle(const Common::String &textStyle) {
	Graphics::MacText *target = getWidget();
	int slant = g_director->_wm->_fontMan->parseSlantFromName(textStyle);
	if (target) {
		target->enforceTextSlant(slant);
		_ftext = target->getTextChunk(0, 0, -1, -1, true);
		_keptHeight = -1;
		target->draw();
	}
	_textSlant = slant;
	setModified(true);
	redrawSpritesNow();
}

void TextCastMember::setScrollTop(int pos) {
	_scroll = (int16)pos;

	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (!score)
		return;
	for (auto &channel : score->_channels) {
		if (!channel || !channel->_sprite || channel->_sprite->_cast != this || !channel->_widget)
			continue;
		((Graphics::MacText *)channel->_widget)->setScrollPos(_scroll);
		channel->setNeedsDraw();
	}
}

// scrollByLine, scrollByPage, linePosToLocV and locVToLinePos were measured in
// real Windows D5, see T_SCRL01 in D5-unit.
//
// scrollByLine makes a line the first one, counted from the line that is there
// now. Without such a line, it does nothing.
void TextCastMember::scrollByLine(int count) {
	const int locV = linePosToLocV(locVToLinePos(_scroll) + count);
	if (locV >= 0)
		setScrollTop(locV);
}

// scrollByPage goes on by the height of the text area, and then back to the
// top of the line there. It does nothing if that is below the text.
void TextCastMember::scrollByPage(int count) {
	Graphics::MacText *text = getWidget();
	const int page = text ? text->getViewRect().height() : _initialRect.height();
	const int locV = linePosToLocV(locVToLinePos(_scroll + count * page));
	if (locV >= 0)
		setScrollTop(locV);
}

// The distance from the top of the text to a line, the first of which is 1.
// Returns -1 if there is no such line.
int TextCastMember::linePosToLocV(int line) {
	Graphics::MacText *text = layOutText();
	const int locV = (line >= 1 && line <= text->getLineCount()) ? text->getLineTop(line - 1) : -1;
	delete text;
	return locV;
}

// The line at a distance from the top of the text. Above the text that is the
// first line, below it one more than the number of lines.
int TextCastMember::locVToLinePos(int locV) {
	Graphics::MacText *text = layOutText();
	const int count = text->getLineCount();
	int line = 1;
	while (line <= count && locV >= text->getLineTop(line - 1) + text->getLineHeight(line - 1))
		line++;
	delete text;
	return line;
}

void TextCastMember::setTextStyle(const Common::String &textStyle, int start, int end) {
	Graphics::MacText *target = getWidget();
	int slant = g_director->_wm->_fontMan->parseSlantFromName(textStyle);
	if (target) {
		target->setTextSlant(slant, start, end);
		_ftext = target->getTextChunk(0, 0, -1, -1, true);
		_keptHeight = -1;
		target->draw();
	}
	setModified(true);
	redrawSpritesNow();
}

void TextCastMember::updateFromWidget(Graphics::MacWidget *widget, bool spriteEditable) {
	if (widget && (spriteEditable || _editable)) {
		Common::String content = ((Graphics::MacText *)widget)->getEditedString();
		content.replace('\n', '\r');
		// Text typed by the user is a change the movie save must keep
		if (!_ptext.equals(Common::U32String(content)))
			_isChanged = true;
		_ptext = content;

		// This string will be formatted with the default formatting
		Common::String format = Common::String::format("\001\016%04x%02x%04x%04x%04x%04x", _fontId, _textSlant, _fontSize, _fgpalinfo1, _fgpalinfo2, _fgpalinfo3);
		_ftext = format;
		_ftext += _ptext;
	}
}

Common::String TextCastMember::formatInfo() {
	// need to pull the data from the STXT resource before the
	// debug output will be visible
	load();
	Common::String format = formatStringForDump(_ptext.encode());

	return Common::String::format(
		"initialRect: %dx%d@%d,%d, boundingRect: %dx%d@%d,%d, foreColor: %d, backColor: %d, editable: %d, text: \"%s\"",
		_initialRect.width(), _initialRect.height(),
		_initialRect.left, _initialRect.top,
		_boundingRect.width(), _boundingRect.height(),
		_boundingRect.left, _boundingRect.top,
		getForeColor(), getBackColor(),
		_editable, formatStringForDump(format).c_str()
	);
}

void TextCastMember::load() {
	if (_loaded)
		return;

	uint stxtid = 0;
	if (_cast->_version >= kFileVer400) {
		for (auto &it : _children) {
			if (it.tag == MKTAG('S', 'T', 'X', 'T')) {
				stxtid = it.index;
				break;
			}
		}
		if (!stxtid) {
			warning("TextCastMember::load(): No STXT resource found in %d children", _children.size());
		}
	} else {
		stxtid = _castId;
	}

	if (_cast->_loadedStxts.contains(stxtid)) {
		const Stxt *stxt = _cast->_loadedStxts.getVal(stxtid);
		importStxt(stxt);
		_size = stxt->_size;
	} else {
		warning("TextCastMember::load(): stxtid %i isn't loaded", stxtid);
	}

	_loaded = true;
}

void TextCastMember::unload() {
	// No unload necessary.
}

bool TextCastMember::hasField(int field) {
	switch (field) {
	case kTheText:
	case kTheTextAlign:
	case kTheTextFont:
	case kTheTextHeight:
	case kTheTextSize:
	case kTheTextStyle:
		return true;
	case kTheAutoTab:
	case kTheBorder:
	case kTheBoxDropShadow:
	case kTheBoxType:
	case kTheDropShadow:
	case kTheEditable:
	case kTheLineCount:
	case kTheMargin:
	case kThePageHeight:
	case kTheScrollTop:
	case kTheWordWrap:
		return _type == kCastText;
	case kTheButtonType:
		return _type == kCastButton;
	default:
		break;
	}
	return CastMember::hasField(field);
}

// The text laid out as the field shows it, without a window
Graphics::MacText *TextCastMember::layOutText() {
	Graphics::MacFont macFont(_fontId, _fontSize, _textSlant);
	Graphics::MacText *text = new Graphics::MacText(widgetText(_ftext), g_director->_wm, &macFont, getForeColor(), getBackColor(),
		_initialRect.width(), getAlignment(), getInterLinear());
	text->setFixedLineHeight(getFixedLineHeight());
	text->setWordWrap(!(_textFlags & kTextFlagDoNotWrap));
	text->setWindowsLayout(g_director->getPlatform() == Common::kPlatformWindows);
	return text;
}

// D2 and D3 keep a field's text in a TextEdit record, and set textHeight
// writes its lineHeight (L-Zone FUN_000262d6), which makes every line
// that tall, whatever its fonts: TextEdit's TEGetHeight then gives
// lines x textHeight, so an adjust-to-fit field follows it. 0 is unset.
// The player for VideoWorks II movies sets it to the height of the member's
// font without a style (version 2.2, 0x85b2).
int TextCastMember::getFixedLineHeight() const {
	if (takesSpriteSize()) {
		const Graphics::Font *font = g_director->_wm->_fontMan->getFont(Graphics::MacFont(_fontId, _fontSize, 0));
		return font ? font->getFontHeight() : 0;
	}
	return g_director->getVersion() < 400 ? _lineSpacing : 0;
}

// From D4 on, the line spacing is the least height of a line
int TextCastMember::getInterLinear() const {
	return g_director->getVersion() < 400 ? 0 : _lineSpacing;
}

// The height of the whole text as laid out in the member's width, one
// line for an empty text (DIRAPI FUN_68094d83)
int TextCastMember::getLaidOutHeight() {
	if (_keptHeight >= 0)
		return _keptHeight;

	Graphics::MacText *text = layOutText();
	int height = text->getTextHeight();
	if (_ftext.empty() || height <= 0)
		height = text->getLineHeight(0);
	delete text;
	if (height <= 0) {
		Graphics::MacFont macFont(_fontId, _fontSize, _textSlant);
		height = g_director->_wm->_fontMan->getFont(macFont)->getFontHeight();
	}
	return height;
}

Datum TextCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheText:
		d = getText().encode(Common::kUtf8);
		break;
	case kTheTextAlign:
		d.type = STRING;
		switch (_textAlign) {
		case kTextAlignLeft:
			d.u.s = new Common::String("left");
			break;
		case kTextAlignCenter:
			d.u.s = new Common::String("center");
			break;
		case kTextAlignRight:
			d.u.s = new Common::String("right");
			break;
		default:
			warning("TextCastMember::getField(): Invalid text align spec");
			break;
		}
		break;
	case kTheTextFont:
		d = getTextFont();
		break;
	case kTheTextHeight:
		// The height of a line of the text, called the lineHeight from D5
		// on (T_FLDH01 in D4 and D5). D3 gives TEGetStyle's line height
		// of the first character (L-Zone FUN_000262d6). That comes from
		// the style run, so presumably not from a fixed height set with
		// textHeight, though this is not verified.
		if (g_director->getVersion() >= 300 && _type == kCastText) {
			Graphics::MacText *text = layOutText();
			d = text->getLineHeight(0);
			if (g_director->getVersion() >= 400)
				d = MAX(d.asInt(), (int)_lineSpacing);
			delete text;
		} else {
			d = getTextHeight();
		}
		break;
	case kTheHeight:
	case kTheRect:
		// D4 to D7 give a field or button the height of its laid-out text,
		// at least one line, whatever its box type and without border,
		// margin or shadow (T_FLDH01 in each; D7 DIRAPI FUN_68064504,
		// property 5). The width stays as stored. Egypt places its page
		// numbers by it.
		if (_type == kCastText || _type == kCastButton) {
			int height = getLaidOutHeight();
			if (field == kTheHeight)
				d = height;
			else
				d = Datum(Common::Rect(_initialRect.width(), height));
		} else {
			d = CastMember::getField(field);
		}
		break;
	case kTheTextSize:
		d = getTextSize();
		break;
	case kTheTextStyle:
		d = getTextStyle();
		break;
	case kTheAutoTab:
		d = hasAutoTab() ? 1 : 0;
		break;
	case kTheBorder:
		d = _borderSize;
		break;
	case kTheBoxDropShadow:
		d = _boxShadow;
		break;
	case kTheBoxType:
		d = Common::String(textType2str(_textType));
		d.type = SYMBOL;
		break;
	case kTheDropShadow:
		d = _textShadow;
		break;
	case kTheEditable:
		d = (int)_editable;
		break;
	case kTheLineCount:
		d = getLineCount();
		break;
	case kTheMargin:
		d = _gutterSize;
		break;
	case kThePageHeight:
		warning("STUB: TextCastMember::getField(): pageHeight not implemented");
		d = 0;
		break;
	case kTheScrollTop:
		d = _scroll;
		break;
	case kTheWordWrap:
		d = (_textFlags & kTextFlagDoNotWrap) ? 0 : 1;
		break;
	case kTheButtonType:
		switch (_buttonType) {
		case kTypeCheckBox:
			d = Datum("checkBox");
			d.type = SYMBOL;
			break;
		case kTypeRadio:
			d = Datum("radioButton");
			d.type = SYMBOL;
			break;
		case kTypeButton:
		default:
			d = Datum("pushButton");
			d.type = SYMBOL;
			break;
		}
		break;
	default:
		d = CastMember::getField(field);
	}

	return d;
}

void TextCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheBackColor:
		{
			uint32 color = g_director->transformColor(d.asInt());
			setColors(nullptr, &color);
		}
		return;
	case kTheForeColor:
		{
			uint32 color = g_director->transformColor(d.asInt());
			setColors(&color, nullptr);
		}
		return;
	case kTheText:
		setRawText(d.asString());
		return;
	case kTheTextAlign:
		{
			Common::String select = d.asString();
			TextAlignType align;
			if (select.equalsIgnoreCase("left")) {
				align = kTextAlignLeft;
			} else if (select.equalsIgnoreCase("center")) {
				align = kTextAlignCenter;
			} else if (select.equalsIgnoreCase("right")) {
				align = kTextAlignRight;
			} else {
				warning("TextCastMember::setField(): Unknown text align spec: %s", d.asString(true).c_str());
				break;
			}

			_textAlign = align;
			setModified(true);
		}
		return;
	case kTheTextFont:
		setTextFont(d.asString());
		return;
	case kTheTextHeight:
		_lineSpacing = d.asInt();
		setModified(true);
		return;
	case kTheTextSize:
		setTextSize(d.asInt());
		return;
	case kTheTextStyle:
		setTextStyle(d.asString());
		return;
	case kTheAutoTab:
		if (d.asInt())
			_textFlags |= kTextFlagAutoTab;
		else
			_textFlags &= ~kTextFlagAutoTab;
		_isChanged = true;
		return;
	case kTheBorder:
		_borderSize = d.asInt();
		setModified(true);
		return;
	case kTheBoxDropShadow:
		_boxShadow = d.asInt();
		setModified(true);
		return;
	case kTheBoxType:
		{
			// The possible values are #adjust, #scroll, #fixed, and #limit.
			if (!str2textType(d.asString(), _textType)) {
				warning("TextCastMember::setField(): Unknown boxType %s", d.asString(true).c_str());
				return;
			}
			setModified(true);
		}
		return;
	case kTheDropShadow:
		_textShadow = d.asInt();
		setModified(true);
		return;
	case kTheEditable:
		_editable = d.asInt();
		setModified(true);
		return;
	case kTheLineCount:
		warning("BUILDBOT: TextCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheMargin:
		_gutterSize = d.asInt();
		setModified(true);
		return;
	case kThePageHeight:
		warning("BUILDBOT: TextCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheRect:
		// T_TEXT10 (real D5): the position is dropped, the text is wrapped to
		// the new width, and the height only counts for a field which does
		// not grow with its text
		if (g_director->getVersion() >= 500 && (_type == kCastText || _type == kCastButton) &&
				(d.type == RECT || (d.type == ARRAY && d.u.farr->arr.size() >= 4))) {
			const DatumArray &rect = d.u.farr->arr;
			if (_type == kCastText)
				_maxHeight = MAX(rect[3].asInt() - rect[1].asInt(), 0);
			_initialRect.setWidth(MAX(rect[2].asInt() - rect[0].asInt(), 0));
			_keptHeight = -1;
			_initialRect.setHeight(getLaidOutHeight());
			setModified(true);
			// The rects of its sprites follow at once, before they are drawn
			if (g_director->getVersion() < 700 && (_type == kCastButton || growsWithText())) {
				Common::Point size(_initialRect.width() + 2 * _borderSize + 2 * _gutterSize + _boxShadow,
					_initialRect.height() + 2 * _borderSize + _gutterSize + _boxShadow);
				if (_type == kCastButton)
					size = Common::Point(_initialRect.width() + (_buttonType == kTypeButton ? 4 : 16),
						_initialRect.height() + (_buttonType == kTypeButton ? 4 : 0));
				for (Channel *channel : g_director->getCurrentMovie()->getScore()->_channels) {
					if (channel->_sprite->_cast == this) {
						channel->_sprite->_width = size.x;
						channel->_sprite->_height = size.y;
					}
				}
			}
			return;
		}
		break;
	case kTheScrollTop:
		setScrollTop(d.asInt());
		_isChanged = true;
		return;
	case kTheWordWrap:
		// The text gets new lines, but only a new text or rect gets a new
		// height (T_WRAP01, real D5)
		if (_type == kCastText)
			_keptHeight = getLaidOutHeight();
		if (d.asInt())
			_textFlags &= ~kTextFlagDoNotWrap;
		else
			_textFlags |= kTextFlagDoNotWrap;
		if (Graphics::MacText *target = getWidget())
			target->setWordWrap(!(_textFlags & kTextFlagDoNotWrap));
		setModified(true);
		return;
	case kTheButtonType:
		if (d.type == SYMBOL) {
			if (d.u.s->equalsIgnoreCase("pushButton")) {
				_buttonType = kTypeButton;
				setModified(true);
				return;
			} else if (d.u.s->equalsIgnoreCase("radioButton")) {
				_buttonType = kTypeRadio;
				setModified(true);
				return;
			} else if (d.u.s->equalsIgnoreCase("checkBox")) {
				_buttonType = kTypeCheckBox;
				setModified(true);
				return;
			}
		}
		warning("TextCastMember: invalid button type %s", d.asString(true).c_str());
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

// This isn't documented particularly well by the Lingo Dictionary;
// as well as letting you read/write properties on the cast member,
// Director allows you to read/write some properties to a subset of the text
// within the cast member defined by a chunk expression, e.g.:
//
// set the textStyle of char 2 to 4 of field "Pudge" to "bold"

bool TextCastMember::hasChunkField(int field) {
	switch (field) {
	case kTheForeColor:
	case kTheTextFont:
	case kTheTextHeight:
	case kTheTextSize:
	case kTheTextStyle:
		return true;
	default:
		break;
	}
	return false;
}

Datum TextCastMember::getChunkField(int field, int start, int end) {
	Datum d;

	switch (field) {
	case kTheForeColor:
		d = (int)getForeColor(start, end);
		break;
	case kTheTextFont:
		d = getTextFont(start, end);
		break;
	case kTheTextHeight:
		warning("TextCastMember::getChunkField(): getting text height(line spacing) is not implemented yet, returning the default one");
		d = (int)_lineSpacing;
		break;
	case kTheTextSize:
		d = getTextSize(start, end);
		break;
	case kTheTextStyle:
		d = getTextStyle(start, end);
		break;
	default:
		break;
	}

	return d;
}

bool TextCastMember::setChunkField(int field, int start, int end, const Datum &d) {

	switch (field) {
	case kTheForeColor:
		setForeColor(d.asInt(), start, end);
		return true;
	case kTheTextFont:
		setTextFont(d.asString(), start, end);
		return true;
	case kTheTextHeight:
		warning("TextCastMember::setChunkField(): setting text height(line spacing) is not implemented yet");
		return false;
	case kTheTextSize:
		setTextSize(d.asInt(), start, end);
		return true;
	case kTheTextStyle:
		setTextStyle(d.asString(), start, end);
		return true;
	default:
		break;
	}

	return false;
}

void TextCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	writeStream->writeByte(_borderSize);	// 1 byte
	writeStream->writeByte(_gutterSize);	// 2 bytes
	writeStream->writeByte(_boxShadow);		// 3 bytes
	writeStream->writeByte(_textType);		// 4 bytes
	writeStream->writeSint16BE(_textAlign);		// 6 bytes
	writeStream->writeUint16BE(_bgpalinfo1);	// 8 bytes
	writeStream->writeUint16BE(_bgpalinfo2);	// 10 bytes
	writeStream->writeUint16BE(_bgpalinfo3);	// 12 bytes
	writeStream->writeSint16BE(_scroll);		// 14 bytes

	Movie::writeRect(writeStream, _initialRect);	// (+8) 22 bytes
	writeStream->writeUint16BE(_maxHeight);			// 24 bytes
	writeStream->writeByte(_textShadow);			// 25 bytes
	writeStream->writeByte(_textFlags);				// 26 bytes

	writeStream->writeUint16BE(_textHeight);		// 28 bytes

	if (_type == kCastButton) {
		writeStream->writeUint16BE(_buttonType + 1);		// 30 bytes
	}
}

bool TextCastMember::canWriteCastData() {
	// writeCastData() is version-agnostic beyond the D4 header difference
	return _cast->_version >= kFileVer400;
}

uint32 TextCastMember::getCastDataSize() {
	// In total 30 bytes for text and 28 for button
	uint32 size = (_type == kCastButton) ? 30 : 28;

	// See Cast::loadCastData
	size += (_cast->_version >= kFileVer400 && _cast->_version < kFileVer500) ? 2 : 0;
	return size;
}

uint32 TextCastMember::writeSTXTResource(Common::SeekableWriteStream *writeStream, uint32 offset) {
	// Load it before writing
	if (!_loaded) {
		load();
	}

	debugC(3, kDebugSaving, "writeSTXTResource(): _ptext: %s\n_ftext = %s\n_rtext: %s",
		_ptext.encode().c_str(), Common::toPrintable(_ftext).encode().c_str(), Common::toPrintable(_rtext).c_str());

	uint32 stxtSize = getSTXTResourceSize() + 8;

	writeStream->seek(offset);

	writeStream->writeUint32LE(MKTAG('S', 'T', 'X', 'T'));
	writeStream->writeUint32LE(getSTXTResourceSize());						// Size of the STXT resource without the header and size

	writeStream->writeUint32BE(12);							// This is the offset, if it's not 12, we throw an error, other offsets are not handled

	int8 formatting = getFormattingCount();

	writeStream->writeUint32BE(_ptext.size());		// Length of the string
	// Encode only in one format, original may be encoded in multiple formats
	// Size of one Font Style is 20 + The number of encodings takes 2 bytes
	writeStream->writeUint32BE(20 * formatting + 2);				// Data Length

	uint64 textPos = writeStream->pos();
	writeStream->seek(_ptext.size(), SEEK_CUR);
	writeStream->writeUint16BE(formatting);

	FontStyle style;
	Common::String rawText;

	uint32 it = 0;
	uint32 pIndex = 0;

	if (!_ftext.empty()) {
		while (it < _ftext.size() - 1) {
			if (_ftext[it] == '\001' && _ftext[it + 1] == '\016') {
				// Styling header found
				debugC(3, kDebugSaving, "Format start offset: %d, text: %s", style.formatStartOffset,
					Common::toPrintable(_ptext.substr(style.formatStartOffset, pIndex - style.formatStartOffset)).encode().c_str());

				Common::CodePage encoding = detectFontEncoding(_cast->_platform, style.fontId);
				rawText += _ptext.substr(style.formatStartOffset, pIndex - style.formatStartOffset).encode(encoding);

				debugC(3, kDebugSaving, "Formatting: %s", Common::toPrintable(_ftext.substr(it, 22)).encode().c_str());
				it += 2;

				if (it + 22 > _ftext.size()) {
					warning("TextCastMember::writeSTXTResource: incorrect format sequence");
					break;
				}

				// Ignoring height and ascent for now from FontStyle
				uint16 temp;
				style.formatStartOffset = pIndex;
				Common::U32String data = _ftext.substr(it, 22);
				const Common::u32char_type_t *s = data.c_str();

				s = Graphics::readHex(&style.fontId, s, 4);
				s = Graphics::readHex(&temp, s, 2);
				s = Graphics::readHex(&style.fontSize, s, 4);
				s = Graphics::readHex(&style.r, s, 4);
				s = Graphics::readHex(&style.g, s, 4);
				s = Graphics::readHex(&style.b, s, 4);
				style.textSlant = temp;
				style.height = _height;
				style.ascent = _ascent;

				style.write(writeStream);
				it += 22;
				continue;
			}

			pIndex += 1;
			it++;
		}
		// Because we iterate over _ftext.size() - 1
		pIndex += 1;
	} else {
		pIndex = _ptext.size() - 1;
	}

	debugC(3, kDebugSaving, "format start offset: %d, text: %s", style.formatStartOffset,
		Common::toPrintable(_ptext.substr(style.formatStartOffset, pIndex - style.formatStartOffset)).encode().c_str());

	Common::CodePage encoding = detectFontEncoding(_cast->_platform, style.fontId);
	_ptext.substr(style.formatStartOffset, pIndex - style.formatStartOffset).encode(encoding);
	rawText += _ptext.substr(style.formatStartOffset, pIndex - style.formatStartOffset).encode(encoding);

	uint64 currentPos = writeStream->pos();
	writeStream->seek(textPos);
	writeStream->writeString(rawText);
	writeStream->seek(currentPos);

	// FIXME: can't dereference SeekableWriteStream
	/*if (debugChannelSet(7, kDebugSaving)) {
		byte *dumpData = nullptr;
		dumpData = (byte *)calloc(stxtSize, sizeof(byte));
		Common::MemoryWriteStream *dumpStream = new Common::SeekableMemoryWriteStream(dumpData, stxtSize);

		currentPos = writeStream->pos();
		writeStream->seek(offset);
		dumpStream->write(writeStream, stxtSize);
		writeStream->seek(currentPos);

		dumpFile("TextData", _castId, MKTAG('S', 'T', 'X', 'T'), dumpData, getSTXTResourceSize() + 8);
		free(dumpData);
		delete dumpStream;
	}*/

	return stxtSize + 8;
}

uint32 TextCastMember::getSTXTResourceSize() {
	// Header (offset, string length, data length) + text string + data (FontStyle)
	return 12 + _ptext.size() + getFormattingCount() * 20 + 2;
}

uint8 TextCastMember::getFormattingCount() {
	if (_ftext.c_str() == nullptr) {
		warning("TextCastMember::getFormattingCount(): The Text cast member has invalid formatted text");
		return 0;
	}

	if (_ftext.empty()) {
		return 0;
	}

	uint8 count = 0;
	for (uint32 i = 0; i < _ftext.size() - 1; i++) {
		if (_ftext[i] == '\001' && _ftext[i + 1] == '\016') {
			count++;
		}
	}
	return count;
}

}	// End of namespace Director
