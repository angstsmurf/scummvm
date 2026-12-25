/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.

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

#include "common/file.h"
#include "common/system.h"
#include "common/timer.h"
#include "graphics/font.h"
#include "graphics/macgui/macwindowborder.h"

#include "graphics/macgui/mactext.h"

#include "image/png.h"

namespace Graphics {

enum {
	kConScrollStep = 12,

	kCursorMaxHeight = 100,

	kDoubleClickTime = 500, // ms
	kCursorBlinkTime = 533 // ms. 32 ticks, the Mac's default caret time
};

static void cursorTimerHandler(void *refCon);

// The active editable text, which is the one whose insertion point blinks
static MacText *cursorTimerOwner = nullptr;

#define DEBUG 0

#if DEBUG
#define D(...)  debug(__VA_ARGS__)
#else
#define D(...)  ;
#endif

const Font *MacFontRun::getFont() {
	if (!font) {
		MacFont macFont = MacFont(fontId, fontSize, textSlant);

		font = wm->_fontMan->getFont(macFont);
	}

	return charSpacing ? wm->_fontMan->getSpacedFont(font, charSpacing) : font;
}

const Common::String MacFontRun::toString() {
	Common::String result = Common::String::format("\001\016%04x%02x%04x%04x%04x%04x", fontId, textSlant, fontSize, palinfo1, palinfo2, palinfo3);
	if (charSpacing)
		result += Common::String::format("\001\016k%04x", (uint16)charSpacing);
	return result;
}

bool MacFontRun::equals(MacFontRun &to) {
	return (tabWidth == to.tabWidth && charSpacing == to.charSpacing && fontId == to.fontId && textSlant == to.textSlant
		&& fontSize == to.fontSize && palinfo1 == to.palinfo1
		&& palinfo2 == to.palinfo2 && palinfo3 == to.palinfo3);
}

Common::CodePage MacFontRun::getEncoding() {
	// Resolve the actual font before choosing an encoding. A legacy font
	// family can fall back to a Unicode TrueType font; encoding its text as
	// Mac Roman would turn non-ASCII letters into unrelated glyphs.
	getFont();
	const Font *resolvedFont = font;
	if ((wm->_mode & kWMModeWin95) || wm->_fontMan->isUnicodeFont(resolvedFont))
		return Common::kUtf8;
	return wm->_fontMan->getFontEncoding(fontId);
}

bool MacFontRun::plainByteMode() {
	Common::CodePage encoding = getEncoding();
	// This return statement accounts for utf8, invalid.
	// For future Unicode font compatibility, it should account for all codepages instead.
	return encoding != Common::kUtf8 && encoding != Common::kCodePageInvalid;
}

Common::String MacFontRun::getEncodedText() {
	Common::CodePage encoding = getEncoding();
	return Common::convertFromU32String(text, encoding);
}

uint MacTextLine::getChunkNum(int *col) {
	if (!col)
		return 0;

	int pos = *col;
	uint i;

	if (chunks.empty()) {
		*col = 0;
		return 0;
	}

	for (i = 0; i < chunks.size(); i++) {
		if (pos >= (int)chunks[i].text.size()) {
			pos -= chunks[i].text.size();
		} else {
			break;
		}
	}

	if (i && i == chunks.size()) {
		i--;	// touch the last chunk
		pos = chunks[i].text.size();
	}

	if (pos < 0)
		pos = 0;
	*col = pos;

	return i;
}


MacText::MacText(MacWidget *parent, int x, int y, int w, int h, MacWindowManager *wm, const Common::U32String &s, const MacFont *macFont, uint32 fgcolor, uint32 bgcolor, int maxWidth, TextAlign textAlignment, int interlinear, uint16 border, uint16 gutter, uint16 boxShadow, bool fixedDims, bool scrollBar) :
	MacWidget(parent, x, y, w, h, wm, true, border, gutter, boxShadow),
	_macFont(macFont), _scrollBar(scrollBar) {

	D(6, "MacText::MacText(): fgcolor: %d, bgcolor: %d s: \"%s\"", fgcolor, bgcolor, Common::toPrintable(s.encode()).c_str());

	_str = s;
	_fullRefresh = true;

	_fixedDims = fixedDims;
	_scrollBorder.setWindowManager(wm);
	setScrollBar(scrollBar);
	_wm = wm;
	_scrollBorder.setWindowManager(wm);

	if (macFont) {
		_defaultFormatting = MacFontRun(_wm);
		_defaultFormatting.font = wm->_fontMan->getFont(*macFont);
		byte r, g, b;
		if (_wm->_pixelformat.isCLUT8()) {
			_wm->getPaletteEntry(fgcolor, r, g, b);
		} else {
			_wm->_pixelformat.colorToRGB(fgcolor, r, g, b);
		}
		_defaultFormatting.setValues(_wm, macFont->getId(), macFont->getSlant(), macFont->getSize(), r, g, b);
	} else {
		_defaultFormatting.font = NULL;
	}

	init(fgcolor, bgcolor, maxWidth, textAlignment, interlinear, true);
}

// NOTE: This constructor and the one afterward are for MacText engines that don't use widgets. This is the classic was MacText was constructed.
MacText::MacText(const Common::U32String &s, MacWindowManager *wm, const MacFont *macFont, uint32 fgcolor, uint32 bgcolor, int maxWidth, TextAlign textAlignment, int interlinear, bool fixedDims, bool scrollBar) :
	MacWidget(nullptr, 0, 0, 0, 0, wm, false, 0, 0, 0),
	_macFont(macFont), _scrollBar(scrollBar) {

	_str = s;

	_fixedDims = fixedDims;
	_scrollBorder.setWindowManager(wm);
	setScrollBar(scrollBar);
	_wm = wm;
	_scrollBorder.setWindowManager(wm);

	if (macFont) {
		_defaultFormatting = MacFontRun(_wm, macFont->getId(), macFont->getSlant(), macFont->getSize(), 0, 0, 0);
		_defaultFormatting.font = wm->_fontMan->getFont(*macFont);
		byte r, g, b;
		if (_wm->_pixelformat.isCLUT8()) {
			_wm->getPaletteEntry(fgcolor, r, g, b);
		} else {
			_wm->_pixelformat.colorToRGB(fgcolor, r, g, b);
		}
		_defaultFormatting.setValues(_wm, macFont->getId(), macFont->getSlant(), macFont->getSize(), r, g, b);
	} else {
		_defaultFormatting.font = NULL;
	}

	init(fgcolor, bgcolor, maxWidth, textAlignment, interlinear, true);
}

// Working with plain Font
MacText::MacText(const Common::U32String &s, MacWindowManager *wm, const Font *font, uint32 fgcolor, uint32 bgcolor, int maxWidth, TextAlign textAlignment, int interlinear, bool fixedDims, bool scrollBar) :
	MacWidget(nullptr, 0, 0, 0, 0, wm, false, 0, 0, 0),
	_macFont(nullptr), _scrollBar(scrollBar) {

	_str = s;

	_fixedDims = fixedDims;
	_scrollBorder.setWindowManager(wm);
	setScrollBar(scrollBar);
	_wm = wm;

	if (font) {
		_defaultFormatting = MacFontRun(_wm, font, 0, font->getFontHeight(), 0, 0, 0);
		_defaultFormatting.font = font;
	} else {
		_defaultFormatting.font = NULL;
	}

	init(fgcolor, bgcolor, maxWidth, textAlignment, interlinear, false);
}

void MacText::init(uint32 fgcolor, uint32 bgcolor, int maxWidth, TextAlign textAlignment, int interlinear, bool macFontMode) {
	_fullRefresh = true;

	_canvas._maxWidth = maxWidth - _border * 2 - _gutter * 2 - _shadow;
	_canvas._textAlignment = textAlignment;
	_canvas._interLinear = interlinear;
	_canvas._wm = _wm;
	_canvas._tfgcolor = fgcolor;
	_canvas._tbgcolor = bgcolor;
	_canvas._macFontMode = macFontMode;
	_canvas._macText = this;
	_canvas._textMaxWidth = 0;
	_canvas._textMaxHeight = 0;
	_canvas._surface = nullptr;

	if (!_fixedDims) {
		int right = _dims.right;
		_dims.right = MAX<int>(_dims.right, _dims.left + _canvas._maxWidth + (2 * _border) + (2 * _gutter) + _shadow);
		if (right != _dims.right) {
			delete _composeSurface;
			_composeSurface = new ManagedSurface(_dims.width(), _dims.height(), _wm->_pixelformat);
		}
	}

	_charBoxMaskSurface = new ManagedSurface(_dims.width(), _dims.height(), Graphics::PixelFormat::createFormatCLUT8());
	_charBoxMaskSurface->clear(0);
	_glyphMaskSurface = new ManagedSurface(_dims.width(), _dims.height(), Graphics::PixelFormat::createFormatCLUT8());
	_glyphMaskSurface->clear(0);

	_selEnd = -1;
	_selStart = -1;

	_defaultFormatting.wm = _wm;
	_defaultFormatting.fgcolor = fgcolor;
	_defaultFormatting.fgcolorFromRGB = false;

	_canvas.splitString(_str, -1, _defaultFormatting);
	recalcDims();

	_fullRefresh = true;
	_inTextSelection = false;
	_selectionIsDirty = false;

	_scrollPos = 0;
	_editable = false;
	_selectable = false;

	_addInputPadding = false;

	_editableRow = 0;
	_autoSelect = true;

	_menu = nullptr;

	_cursorX = 0;
	_cursorY = 0;
	_cursorState = false;
	_cursorOff = false;

	_cursorRow = getLineCount() - 1;
	_cursorCol = _canvas.getLineCharWidth(_cursorRow);

	_cursorRect = new Common::Rect(0, 0, 1, 1);

	// currently, we are not using fg color to render text. And we are not passing fg color correctly, thus we read it our self.
	MacFontRun colorFontRun = getFgColor();
	if (!colorFontRun.text.empty()) {
		_canvas._tfgcolor = colorFontRun.fgcolor;
		colorFontRun.text.clear();
		debug(9, "Reading fg color though text, instead of the argument, read %d", _canvas._tfgcolor);
		_defaultFormatting = colorFontRun;
		_defaultFormatting.wm = _wm;
	}

	_currentFormatting = _defaultFormatting;
	_composeSurface->clear(_canvas._tbgcolor);

	_cursorSurface = new ManagedSurface(1, kCursorMaxHeight, _wm->_pixelformat);
	_cursorSurface->clear(_canvas._tfgcolor);
	_cursorSurface2 = new ManagedSurface(1, kCursorMaxHeight, _wm->_pixelformat);
	_cursorSurface2->clear(_canvas._tbgcolor);

	_canvas.reallocSurface();
	setAlignOffset(_canvas._textAlignment);
	updateCursorPos();
	render();
}

MacText::~MacText() {
	if (_wm->getActiveWidget() == this)
		_wm->setActiveWidget(nullptr);

	// Leaves the timer of another text alone
	stopCursorTimer();

	_borderSurface.free();
	_borderMaskSurface.free();
	_charBoxMaskSurface->free();
	_glyphMaskSurface->free();

	delete _cursorRect;
	delete _cursorSurface;
	delete _cursorSurface2;
	delete _charBoxMaskSurface;
	delete _glyphMaskSurface;
}

// The width of the scroll bar with its frame
static const int kScrollBarWidth = 16;
// The height of an arrow box with one of its lines, and of the thumb
static const int kScrollArrowHeight = 16;

WindowClick MacText::isInScrollBar(int x, int y) const {
	Common::Rect bar(getScrollBarRect());
	bar.translate(_dims.left, _dims.top);
	if (!bar.contains(x, y))
		return kBorderBorder;

	return y >= (bar.top + bar.bottom) / 2 ? kBorderScrollDown : kBorderScrollUp;
}

Common::Rect MacText::getViewRect() const {
	int left = _border + _gutter;
	int top = _border + _gutter / 2;
	int right = _dims.width() - _shadow - _border - _gutter;
	if (_canvas._maxWidth > 0)
		right = MIN<int>(right, left + _canvas._maxWidth);
	return Common::Rect(left, top, MAX(left, right), MAX<int>(top, _dims.height() - _shadow - _border - (_gutter - _gutter / 2)));
}

// The scroll bar sits inside the border and the box shadow, see
// resizeScrollBar()
Common::Rect MacText::getScrollBarRect() const {
	int right = _dims.width() - _shadow - _border;
	int bottom = _dims.height() - _shadow - _border;
	return Common::Rect(MAX(0, right - kScrollBarWidth), _border, MAX(0, right), MAX<int>(_border, bottom));
}

Common::Rect MacText::getArrowRect(ScrollPart part) const {
	Common::Rect bar(getScrollBarRect());
	if (part == kScrollPartLineUp)
		return Common::Rect(bar.left + 1, bar.top + 2, bar.left + 13, bar.top + 12);
	return Common::Rect(bar.left + 1, bar.bottom - 13, bar.left + 13, bar.bottom - 3);
}

// How far the thumb is dragged from its place, with the mouse where it is
int MacText::getThumbOffset() const {
	return _scrollMouse.y - _scrollMouseStart.y;
}

// Like TextEdit, without the empty line after a final return
int MacText::getScrollLineCount() {
	int count = _canvas._text.size();
	if (count > 1 && _canvas.getLineCharWidth(count - 1) == 0)
		count--;
	return count;
}

int MacText::getScrollTextHeight() {
	int count = getScrollLineCount();
	return count < (int)_canvas._text.size() ? getLineTop(count) : getTextHeight();
}

int MacText::getLineAt(int pos) {
	int line = 0;
	int count = getScrollLineCount();
	while (line + 1 < count && _canvas._text[line + 1].y <= pos)
		line++;
	return line;
}

Common::Rect MacText::getThumbRect() {
	const Common::Rect bar(getScrollBarRect());
	const int viewHeight = getViewRect().height();
	const int range = (_scrollBarTextHeight >= 0 ? _scrollBarTextHeight : getScrollTextHeight()) - viewHeight;
	const int trackTop = bar.top + kScrollArrowHeight;
	const int travel = bar.bottom - 2 * kScrollArrowHeight - trackTop;
	if (range <= 0 || viewHeight <= 2 * kScrollArrowHeight || travel < 0)
		return Common::Rect();

	int top = trackTop + (MIN(_scrollPos, range) * travel + range / 2) / range;
	return Common::Rect(bar.left + 1, top, bar.right - 1, top + kScrollArrowHeight);
}

void MacText::scrollToLineAt(int pos) {
	if (!_canvas._text.empty())
		setScrollPos(getLineTop(getLineAt(pos)));
}

MacText::ScrollPart MacText::getScrollPart(const Common::Point &pos) {
	Common::Rect bar(getScrollBarRect());
	if (!bar.contains(pos))
		return kScrollPartNone;

	Common::Rect thumb(getThumbRect());
	if (pos.y < bar.top + kScrollArrowHeight - 1)
		return kScrollPartLineUp;
	if (!thumb.isEmpty() && pos.y < thumb.top)
		return kScrollPartPageUp;
	if (!thumb.isEmpty() && pos.y < thumb.bottom)
		return kScrollPartThumb;
	if (pos.y >= bar.bottom - kScrollArrowHeight)
		return kScrollPartLineDown;
	return thumb.isEmpty() ? kScrollPartNone : kScrollPartPageDown;
}

static uint32 getScrollTicks() {
	return (uint32)((uint64)g_system->getMillis() * 60 / 1000);
}

void MacText::startScrolling(const Common::Point &mouse) {
	_scrollPart = getScrollPart(mouse);
	if (_scrollPart == kScrollPartNone)
		return;

	_wm->setScrollingWidget(this);
	_scrollMouse = _scrollMouseStart = mouse;
	_scrollDelay = 12;
	_scrollWaitFor = getScrollTicks();
	_scrollUntil = _scrollWaitFor + _scrollDelay;
	_scrollArrowPressed = false;
	trackScrolling(mouse);
	if (_scrollPart != kScrollPartThumb)
		scrollOnce();
}

void MacText::trackScrolling(const Common::Point &mouse) {
	_scrollMouse = mouse;

	bool pressed = false;
	if (_scrollPart == kScrollPartLineUp || _scrollPart == kScrollPartLineDown) {
		// The button may also go down beside the arrow
		Common::Rect arrow(getArrowRect(_scrollPart));
		arrow.grow(2);
		pressed = arrow.contains(mouse);
	}

	if (pressed != _scrollArrowPressed || _scrollPart == kScrollPartThumb)
		_contentIsDirty = true;
	_scrollArrowPressed = pressed;
}

void MacText::stepScrollBar() {
	if (_scrollPart != kScrollPartNone && _scrollPart != kScrollPartThumb && (int32)(getScrollTicks() - _scrollWaitFor) >= 0)
		scrollOnce();
}

void MacText::scrollOnce() {
	// The Director 3 projector scrolls as fast as the Mac draws
	const int kUnpacedTicks = 2;

	uint32 now = getScrollTicks();
	if (_canvas._text.empty())
		return;

	const Common::Rect thumb(getThumbRect());
	const int page = getViewRect().height();
	switch (_scrollPart) {
	case kScrollPartLineUp:
		if (!_scrollArrowPressed)
			return;
		scrollToLineAt(_scrollPos - 1);
		break;
	case kScrollPartLineDown: {
		if (!_scrollArrowPressed)
			return;
		int next = MIN(getLineAt(_scrollPos) + 1, getScrollLineCount() - 1);
		setScrollPos(getLineTop(next));
		break;
	}
	case kScrollPartPageUp:
		if (!_pacedScrolling && thumb.top <= _scrollMouse.y)
			return;
		scrollToLineAt(_scrollPos - page);
		break;
	case kScrollPartPageDown:
		if (!_pacedScrolling && thumb.bottom >= _scrollMouse.y)
			return;
		scrollToLineAt(_scrollPos + page);
		break;
	default:
		return;
	}

	if (!_pacedScrolling) {
		_scrollWaitFor = now + kUnpacedTicks;
		return;
	}

	// Each step waits for the time that was set at the one before it
	_scrollWaitFor = _scrollUntil;
	_scrollUntil = now + _scrollDelay;
	if (_scrollDelay > 4)
		_scrollDelay -= 2;
}

// The mouse can leave the track by this much before the thumb jumps back
static const int kScrollThumbSlop = 32;

void MacText::stopScrolling(const Common::Point &mouse) {
	trackScrolling(mouse);

	if (_scrollPart == kScrollPartThumb) {
		const Common::Rect bar(getScrollBarRect());
		Common::Rect slop(bar.left, bar.top + kScrollArrowHeight, bar.right, bar.bottom - kScrollArrowHeight);
		const int travel = slop.height() - kScrollArrowHeight;
		const int range = getScrollTextHeight() - getViewRect().height();
		const int trackTop = slop.top;
		slop.grow(kScrollThumbSlop);
		if (slop.contains(mouse) && travel > 0 && range > 0 && getThumbOffset()) {
			int offset = CLIP<int>(getThumbRect().top + getThumbOffset() - trackTop, 0, travel);
			scrollToLineAt((offset * range + travel / 2) / travel);
		}
	}

	_scrollPart = kScrollPartNone;
	_scrollArrowPressed = false;
	_contentIsDirty = true;
}

void MacText::setScrollBar(bool enable) {
	if (enable && _fixedDims) {
		_scrollBorder.setBorderType(kWindowBorderMacOSNoBorderScrollbar);
		_scrollBorder.loadInternalBorder(kWindowBorderScrollbar | kWindowBorderActive);
		resizeScrollBar(_dims.width(), _dims.height());
	} else {
		_scrollBorder.disableBorder();
	}
}

void MacText::resizeScrollBar(int w, int h) {
	// Like in the Director 3-6 projectors, the scroll bar runs down the right
	// of the area inside the border, left of the box shadow, and the text
	// gutter lies between the text and the scroll bar. The scroll bar
	// border only draws the bar, at its right edge.
	w = MAX<int>(1, w - _shadow - _border);
	h = MAX<int>(1, h - _shadow - 2 * _border);

	// The bitmap has 16 pixels for each arrow. In a bar of 31 pixels, the
	// lowest one Director makes, the arrows share the line between them: draw
	// one more row and leave it out (T_TEXT10).
	const int kArrowsHeight = 32;
	const bool shareLine = h == kArrowsHeight - 1;
	const int barHeight = shareLine ? kArrowsHeight : h;

	_borderSurface.free();
	_borderSurface.create(w, barHeight, _wm->_pixelformat);
	if (_wm->_pixelformat.isCLUT8()) {
		_borderSurface.clear(_wm->_colorGreen);
	}
	_borderSurfaceKey = _wm->_colorGreen;
	_scrollBorder.blitBorderInto(_borderSurface, kWindowBorderScrollbar | kWindowBorderActive);

	_borderMaskSurface.free();
	_borderMaskSurface.create(w, barHeight, Graphics::PixelFormat::createFormatCLUT8());
	_borderMaskSurface.clear(0);

	_scrollBorder.blitBorderInto(_borderMaskSurface, kWindowBorderScrollbar | kWindowBorderActive, true, kMaskFrame);

	if (shareLine) {
		for (ManagedSurface *surface : { &_borderSurface, &_borderMaskSurface }) {
			for (int y = kArrowsHeight / 2; y < h; y++)
				memcpy(surface->getBasePtr(0, y), surface->getBasePtr(0, y + 1), surface->w * surface->format.bytesPerPixel);
			surface->h = h;
		}
	}
}

// this func returns the fg color of the first character we met in text
MacFontRun MacText::getFgColor() {
	if (_canvas._text.empty())
		return MacFontRun();
	for (uint i = 0; i < _canvas._text.size(); i++) {
		for (uint j = 0; j < _canvas._text[i].chunks.size(); j++) {
			if (!_canvas._text[i].chunks[j].text.empty())
				return _canvas._text[i].chunks[j];
		}
	}
	return MacFontRun();
}

// we are doing this because we may need to dealing with the plain byte. See ctor of mactext which contains String str instead of U32String str
// thus, if we are passing the str, meaning we are using plainByteMode. And when we calculate the string width. we need to convert it to it's original state first;
int getStringWidth(MacFontRun &format, const Common::U32String &str) {
	if (format.plainByteMode())
		return (str.empty() ? 0 : format.tabWidth) + format.getFont()->getStringWidth(Common::convertFromU32String(str, format.getEncoding()));
	else
		return (str.empty() ? 0 : format.tabWidth) + format.getFont()->getStringWidth(str);
}

void MacText::setMaxWidth(int maxWidth) {
	maxWidth = maxWidth - _border * 2 - _gutter * 2 - _shadow;

	if (maxWidth == _canvas._maxWidth)
		return;

	if (maxWidth < 0) {
		warning("trying to set maxWidth to %d", maxWidth);
		return;
	}

	for (uint i = 0; i < _canvas._text.size(); i++) {
		if (_canvas._text[i].table) {
			// TODO
			debug(0, "MacText::setMaxWidth(): Skipping resize for MacText with tables");
			return;
		}
	}

	int absoluteCharOffset = 0;
	for (int i = 0; i < _cursorRow; ++i)
		absoluteCharOffset += _canvas.getLineCharWidth(i);
	absoluteCharOffset += _cursorCol;
	_canvas.setMaxWidth(maxWidth, _defaultFormatting);

	// restore the cursor pos
	_cursorRow = 0;
	while (_cursorRow < (int)_canvas._text.size() - 1) {
		int lineWidth = _canvas.getLineCharWidth(_cursorRow, true);
		if (absoluteCharOffset <= lineWidth)
			break;

		absoluteCharOffset -= lineWidth;
		++_cursorRow;
	}

	int ppos = 0;
	if (absoluteCharOffset > _canvas.getLineCharWidth(_cursorRow, true))
		ppos = _canvas.getLineCharWidth(_cursorRow, true);
	else
		ppos = absoluteCharOffset;

	_cursorCol = ppos;

	// after we set maxWidth, we reset the selection
	_selectedText.endY = -1;

	recalcDims();
	updateCursorPos();

	_fullRefresh = true;
	_contentIsDirty = true;
}

void MacText::setColors(uint32 fg, uint32 bg) {
	_canvas._tbgcolor = bg;
	_canvas._tfgcolor = fg;
	// also set the cursor color
	_cursorSurface->clear(_canvas._tfgcolor);
	_cursorSurface2->clear(_canvas._tbgcolor);
	for (uint i = 0; i < _canvas._text.size(); i++)
		setTextColor(fg, i);

	_fullRefresh = true;
	render();
	_contentIsDirty = true;
}

void MacText::enforceTextFont(uint16 fontId) {
	for (uint i = 0; i < _canvas._text.size(); i++) {
		for (uint j = 0; j < _canvas._text[i].chunks.size(); j++) {
			_canvas._text[i].chunks[j].fontId = fontId;
			_canvas._text[i].chunks[j].font = nullptr;
			_canvas._text[i].chunks[j].getFont();
		}
	}

	// getTextFont() answers this one
	_defaultFormatting.fontId = fontId;
	_defaultFormatting.font = nullptr;
	_defaultFormatting.getFont();

	// The runs measure differently in the new font
	_canvas.reflow();
	recalcDims();
	_fullRefresh = true;
	render();
	_contentIsDirty = true;
}

void MacText::setTextSize(int textSize) {
	for (uint i = 0; i < _canvas._text.size(); i++) {
		for (uint j = 0; j < _canvas._text[i].chunks.size(); j++) {
			_canvas._text[i].chunks[j].fontSize = textSize;
		}
	}

	_defaultFormatting.fontSize = textSize;
	_defaultFormatting.font = nullptr;
	_defaultFormatting.getFont();

	// The runs measure differently in the new font
	_canvas.reflow();
	recalcDims();
	_fullRefresh = true;
	render();
	_contentIsDirty = true;
}

void MacText::setTextColor(uint32 color, uint32 line) {
	if (line >= _canvas._text.size()) {
		warning("MacText::setTextColor(): line %d is out of bounds", line);
		return;
	}

	for (uint j = 0; j < _canvas._text[line].chunks.size(); j++) {
		_canvas._text[line].chunks[j].fgcolor = color;
		_canvas._text[line].chunks[j].fgcolorFromRGB = false;
	}

	// if we are calling this func separately, then here need a refresh
}

static bool lookupRunColor(MacWindowManager *wm, MacFontRun &run) {
	if (!run.fgcolorFromRGB)
		return false;

	uint32 color = wm->findTextColor(run.palinfo1 >> 8, run.palinfo2 >> 8, run.palinfo3 >> 8);
	if (color == run.fgcolor)
		return false;

	run.fgcolor = color;
	return true;
}

bool MacText::refreshTextColors(uint32 bgcolor) {
	bool changed = false;

	if (_canvas._tbgcolor != bgcolor) {
		_bgcolor = bgcolor;
		_canvas._tbgcolor = bgcolor;
		_cursorSurface2->clear(bgcolor);
		changed = true;
	}

	if (_defaultFormatting.fgcolorFromRGB && _canvas._tfgcolor == _defaultFormatting.fgcolor &&
			lookupRunColor(_wm, _defaultFormatting)) {
		_canvas._tfgcolor = _defaultFormatting.fgcolor;
		_cursorSurface->clear(_canvas._tfgcolor);
		changed = true;
	}
	lookupRunColor(_wm, _currentFormatting);

	for (uint i = 0; i < _canvas._text.size(); i++) {
		for (uint j = 0; j < _canvas._text[i].chunks.size(); j++)
			changed |= lookupRunColor(_wm, _canvas._text[i].chunks[j]);
	}

	if (changed) {
		_fullRefresh = true;
		render();
		_contentIsDirty = true;
	}
	return changed;
}

void MacText::getChunkPosFromIndex(int index, uint &lineNum, uint &chunkNum, uint &offset) {
	if (_canvas._text.empty()) {
		lineNum = chunkNum = offset = 0;
		return;
	}
	for (uint i = 0; i < _canvas._text.size(); i++) {
		if (_canvas.getLineCharWidth(i) <= index) {
			// include carriage return
			index -= _canvas.getLineSpan(i);
		} else {
			lineNum = i;
			chunkNum = _canvas._text[i].getChunkNum(&index);
			offset = index;
			return;
		}
	}
	lineNum = _canvas._text.size() - 1;
	chunkNum = _canvas._text[lineNum].chunks.size() - 1;
	offset = 0;
}

void setTextColorCallback(MacFontRun &macFontRun, int color) {
	macFontRun.fgcolor = color;
	macFontRun.fgcolorFromRGB = false;
}

void MacText::setTextColor(uint32 color, uint32 start, uint32 end) {
	setTextChunks(start, end, color, setTextColorCallback);
}

void setTextSizeCallback(MacFontRun &macFontRun, int textSize) {
	macFontRun.fontSize = textSize;
}

void MacText::setTextSize(int textSize, int start, int end) {
	setTextChunks(start, end, textSize, setTextSizeCallback);
}

void MacText::setTextChunks(int start, int end, int param, void (*callback)(MacFontRun &, int)) {
	if (_canvas._text.empty())
		return;
	if (start > end)
		SWAP(start, end);

	uint startRow, startCol;
	uint endRow, endCol;
	uint offset;

	getChunkPosFromIndex(start, startRow, startCol, offset);
	// if offset != 0, then we need to split the chunk
	if (offset != 0) {
		uint textSize = _canvas._text[startRow].chunks[startCol].text.size();
		MacFontRun newChunk = _canvas._text[startRow].chunks[startCol];
		newChunk.text = newChunk.text.substr(offset, textSize - offset);
		_canvas._text[startRow].chunks[startCol].text = _canvas._text[startRow].chunks[startCol].text.substr(0, offset);
		_canvas._text[startRow].chunks.insert_at(startCol + 1, newChunk);
		startCol++;
	}

	getChunkPosFromIndex(end, endRow, endCol, offset);
	if (offset != 0) {
		uint textSize = _canvas._text[endRow].chunks[endCol].text.size();
		MacFontRun newChunk = _canvas._text[endRow].chunks[endCol];
		newChunk.text = newChunk.text.substr(offset, textSize - offset);
		_canvas._text[endRow].chunks[endCol].text = _canvas._text[endRow].chunks[endCol].text.substr(0, offset);
		_canvas._text[endRow].chunks.insert_at(endCol + 1, newChunk);
		endCol++;
	}

	for (uint i = startRow; i <= endRow; i++) {
		uint from, to;
		if (i == startRow && i == endRow) {
			from = startCol;
			to = endCol;
		} else if (i == startRow) {
			from = startCol;
			to = _canvas._text[startRow].chunks.size();
		} else if (i == endRow) {
			from = 0;
			to = endCol;
		} else {
			from = 0;
			to = _canvas._text[i].chunks.size();
		}
		for (uint j = from; j < to; j++) {
			callback(_canvas._text[i].chunks[j], param);
		}
	}

	// The runs measure differently in the new font
	_canvas.reflow();
	recalcDims();
	_fullRefresh = true;
	render();
	_contentIsDirty = true;
}

void setTextFontCallback(MacFontRun &macFontRun, int fontId) {
	macFontRun.fontId = fontId;
	macFontRun.font = nullptr;
	macFontRun.getFont();
}

void MacText::setTextFont(int fontId, int start, int end) {
	setTextChunks(start, end, fontId, setTextFontCallback);
}

void setTextSlantCallback(MacFontRun &macFontRun, int textSlant) {
	macFontRun.textSlant = textSlant;
	macFontRun.font = nullptr;
	macFontRun.getFont();
}

void MacText::setTextSlant(int textSlant, int start, int end) {
	setTextChunks(start, end, textSlant, setTextSlantCallback);
}

void MacText::enforceTextSlant(int textSlant) {
	for (uint i = 0; i < _canvas._text.size(); i++) {
		for (uint j = 0; j < _canvas._text[i].chunks.size(); j++) {
			_canvas._text[i].chunks[j].textSlant = textSlant;
			_canvas._text[i].chunks[j].font = nullptr;
			_canvas._text[i].chunks[j].getFont();
		}
	}

	_defaultFormatting.textSlant = textSlant;
	_defaultFormatting.font = nullptr;
	_defaultFormatting.getFont();

	// The runs measure differently in the new font
	_canvas.reflow();
	recalcDims();
	_fullRefresh = true;
	render();
	_contentIsDirty = true;
}

// Return the number of rows of text in the rendered output.
// This means e.g. a line of text that wraps will count as 2 or more rows.
int MacText::getRowCount() {
	return (int)_canvas._text.size();
}

// this maybe need to amend
// currently, we just return the text size of first character.
int MacText::getTextSize(int start, int end) {
	return getTextChunks(start, end).fontSize;
}

uint32 MacText::getTextColor(int start, int end) {
	// Match it to the current palette, the text may not be drawn with it yet
	MacFontRun run = getTextChunks(start, end);
	lookupRunColor(_wm, run);
	return run.fgcolor;
}

int MacText::getTextFont(int start, int end) {
	return getTextChunks(start, end).fontId;
}

int MacText::getTextSlant(int start, int end) {
	return getTextChunks(start, end).textSlant;
}

// only getting the first chunk for the selected area
MacFontRun MacText::getTextChunks(int start, int end) {
	if (_canvas._text.empty())
		return _defaultFormatting;
	if (start > end)
		SWAP(start, end);

	// The newline at the end of a line has the style of that line
	for (int i = 0, index = start; i < (int)_canvas._text.size(); i++) {
		int span = _canvas.getLineSpan(i);
		if (index < span) {
			if (index > 0 && index == _canvas.getLineCharWidth(i))
				start--;
			break;
		}
		index -= span;
	}

	uint startRow, startCol;
	uint offset;

	getChunkPosFromIndex(start, startRow, startCol, offset);
	return _canvas._text[startRow].chunks[startCol];
}

void MacText::setDefaultFormatting(uint16 fontId, byte textSlant, uint16 fontSize,
		uint16 palinfo1, uint16 palinfo2, uint16 palinfo3) {
	_defaultFormatting.setValues(_defaultFormatting.wm, fontId, textSlant, fontSize, palinfo1, palinfo2, palinfo3);

	MacFont macFont = MacFont(fontId, fontSize, textSlant);

	_defaultFormatting.font = _wm->_fontMan->getFont(macFont);
}

void MacText::render() {
	if (_fullRefresh) {
		_canvas._surface->clear(_canvas._tbgcolor);
		_canvas._glyphMask->clear(0);
		_canvas._charBoxMask->clear(0);
		_canvas._charBoxColors.clear();

		_canvas.render(0, _canvas._text.size());

		_fullRefresh = false;
	}
}

int MacText::getLastLineWidth() {
	if (_canvas._text.size() == 0)
		return 0;

	return _canvas.getLineWidth(_canvas._text.size() - 1, true);
}

int MacText::getLineHeight(int line) {
	return _canvas.getLineHeight(line);
}

void MacText::setFixedLineHeight(int height) {
	if (_canvas._fixedLineHeight == height)
		return;

	_canvas._fixedLineHeight = height;

	recalcDims();
	_fullRefresh = true;
	render();
	_contentIsDirty = true;
}

void MacText::setWrapAfterHyphens(bool wrap) {
	if (_canvas._wrapAfterHyphens == wrap)
		return;

	_canvas._wrapAfterHyphens = wrap;
	_canvas.reflow();
	recalcDims();

	_fullRefresh = true;
	_contentIsDirty = true;
}

void MacText::setWordWrap(bool wrap) {
	if (_canvas._wordWrap == wrap)
		return;

	_canvas._wordWrap = wrap;
	_canvas.reflow();
	recalcDims();

	_fullRefresh = true;
	render();
	_contentIsDirty = true;
}

void MacText::setWindowsLayout(bool windows) {
	if (_canvas._windowsLayout == windows)
		return;

	_canvas._windowsLayout = windows;
	// The lines can hold one more pixel
	_canvas.reflow();
	recalcDims();

	_fullRefresh = true;
	render();
	_contentIsDirty = true;
}

void MacText::setInterLinear(int interLinear) {
	_canvas._interLinear = interLinear;

	recalcDims();
	_fullRefresh = true;
	render();
	_contentIsDirty = true;
}

void MacText::recalcDims() {
	_canvas.recalcDims();

	if (!_fixedDims) {
		int newBottom = _dims.top + _canvas._textMaxHeight + (2 * _border) + _gutter + _shadow;
		if (newBottom != _dims.bottom) {
			_dims.bottom = newBottom;
			delete _composeSurface;
			_composeSurface = new ManagedSurface(_dims.width(), _dims.height(), _wm->_pixelformat);
			_canvas.reallocSurface();
			if (!_fullRefresh) {
				_fullRefresh = true;
				render();
			}
			_fullRefresh = true;
			_contentIsDirty = true;

			if (_charBoxMaskSurface) {
				_charBoxMaskSurface->free();
				delete _charBoxMaskSurface;
				_charBoxMaskSurface = new ManagedSurface(_dims.width(), _dims.height(), Graphics::PixelFormat::createFormatCLUT8());
				_charBoxMaskSurface->clear(0);
			}

			if (_glyphMaskSurface) {
				_glyphMaskSurface->free();
				delete _glyphMaskSurface;
				_glyphMaskSurface = new ManagedSurface(_dims.width(), _dims.height(), Graphics::PixelFormat::createFormatCLUT8());
				_glyphMaskSurface->clear(0);
			}
		}
	}
}

void MacText::setAlignOffset(TextAlign align) {
	if (_canvas._textAlignment == align)
		return;

	_contentIsDirty = true;
	_fullRefresh = true;
	_canvas._textAlignment = align;
}

Common::Point MacText::calculateOffset() {
	return Common::Point(_border + _gutter, _border + _gutter / 2);
}

void MacText::setSelRange(int selStart, int selEnd) {
	if (selStart == _selStart && selEnd == _selEnd)
		return;
	_selStart = selStart;
	_selEnd = selEnd;
}

void MacText::setActive(bool active) {
	if (_active == active)
		return;

	MacWidget::setActive(active);

	if (_active && _editable) {
		restartCursorTimer();

		if (_autoSelect) {
			// inactive -> active, we reset the selection
			setSelection(_selStart, true);
			setSelection(_selEnd, false);
		}
	} else {
		// clear the selection and cursor
		_selectedText.endY = -1;
		stopCursorTimer();
		_cursorState = false;
		_inTextSelection = false;
		_trackingClick = false;
	}

	// after we change the status of active, we need to do a refresh to clear the stuff we don't need
	_contentIsDirty = true;

	if (!_cursorOff && _cursorState == true)
		undrawCursor();
}

void MacText::setEditable(bool editable) {
	if (editable == _editable)
		return;

	// if we are not editable, then we also update the state of active, and tell wm too
	if (!editable) {
		setActive(false);
		if (_wm->getActiveWidget() == this)
			_wm->setActiveWidget(nullptr);
	}

	_editable = editable;
	_cursorOff = !editable;
	_selectable = editable;
	_focusable = editable;

	if (!editable) {
		undrawCursor();
	}
}

void MacText::resize(int w, int h) {
	if (_canvas._surface->w == w && _canvas._surface->h == h)
		return;

	setMaxWidth(w);
	if (_composeSurface->w != w || _composeSurface->h != h) {
		delete _composeSurface;
		_composeSurface = new ManagedSurface(w, h, _wm->_pixelformat);
		_dims.right = _dims.left + w;
		_dims.bottom = _dims.top + h;

		_contentIsDirty = true;
		_fullRefresh = true;
	}
}

void MacText::appendText(const Common::U32String &str, int fontId, int fontSize, int fontSlant, bool skipAdd) {
	appendText(str, fontId, fontSize, fontSlant, 0, 0, 0, skipAdd);
}

void MacText::appendText(const Common::U32String &str, int fontId, int fontSize, int fontSlant, uint16 r, uint16 g, uint16 b, bool skipAdd) {
	uint oldLen = _canvas._text.size();

	MacFontRun fontRun = MacFontRun(_wm, fontId, fontSlant, fontSize, r, g, b);

	_currentFormatting = fontRun;

	// we check _str here, if _str is empty but _canvas._text is not empty, and they are not the end of paragraph
	// then we remove those empty lines
	// too many special check may cause some strange problem in the future
	if (_str.empty()) {
		while (!_canvas._text.empty() && !_canvas._text.back().paragraphEnd)
			removeLastLine();
	}

	// we need to split the string with the font, in order to get the correct font
	Common::U32String strWithFont = Common::U32String(fontRun.toString()) + str;

	if (!skipAdd)
		_str += strWithFont;

	appendText_(strWithFont, oldLen);
}

void MacText::appendText(const Common::U32String &str, const Font *font, uint16 r, uint16 g, uint16 b, bool skipAdd) {
	uint oldLen = _canvas._text.size();

	MacFontRun fontRun = MacFontRun(_wm, font, 0, font->getFontHeight(), r, g, b);

	_currentFormatting = fontRun;

	if (_str.empty()) {
		while (!_canvas._text.empty() && !_canvas._text.back().paragraphEnd)
			removeLastLine();
	}

	Common::U32String strWithFont = Common::U32String(fontRun.toString()) + str;

	if (!skipAdd)
		_str += strWithFont;

	appendText_(strWithFont, oldLen);
}

void MacText::appendText_(const Common::U32String &strWithFont, uint oldLen) {
	clearChunkInput();

	Common::U32String finalText = strWithFont;

    if (_addInputPadding && _editable && strWithFont.lastChar() != '\n')
		finalText += '\n';

	_canvas.splitString(finalText, -1, _defaultFormatting);
	recalcDims();

	_canvas.render(oldLen - 1, _canvas._text.size());

	_contentIsDirty = true;

	if (_editable) {
		_scrollPos = MAX<int>(0, getTextHeight() - getDimensions().height());

		short paddingLines = _addInputPadding ? 1 : 0;
        _cursorRow = MAX<int>(getLineCount() - 1 - paddingLines, 0);
		_cursorCol = _canvas.getLineCharWidth(_cursorRow);

		updateCursorPos();
	}
}

void MacText::appendTextDefault(const Common::U32String &str, bool skipAdd) {
	uint oldLen = _canvas._text.size();

	_currentFormatting = _defaultFormatting;
	Common::U32String strWithFont = Common::U32String(_defaultFormatting.toString()) + str;

	if (!skipAdd) {
		_str += strWithFont;
	}
	_canvas.splitString(strWithFont, -1, _defaultFormatting);
	recalcDims();

	_canvas.render(oldLen - 1, _canvas._text.size());
}

void MacText::appendTextDefault(const Common::String &str, bool skipAdd) {
	appendTextDefault(Common::U32String(str), skipAdd);
}

void MacText::clearChunkInput() {
	int canvasTextSize = _canvas._text.size() - 1;

	if (canvasTextSize >= 0 && _editable) {
		int lastChunkIdx = _canvas._text[canvasTextSize].chunks.size() - 1;

		if (lastChunkIdx >= 0)
			_canvas._text[canvasTextSize].chunks[lastChunkIdx].text = "";
	}
}

void MacText::clearText() {
	_contentIsDirty = true;
	_canvas._text.clear();
	_str.clear();

	if (_canvas._surface)
		_canvas._surface->clear(_canvas._tbgcolor);

	recalcDims();

	_cursorRow = _cursorCol = 0;
	updateCursorPos();
}

void MacText::removeLastLine() {
	if (!_canvas._text.size())
		return;

	int h = _canvas._fixedLineHeight > 0 ? _canvas._fixedLineHeight : getLineHeight(_canvas._text.size() - 1) + _canvas._interLinear;

	_canvas._surface->fillRect(Common::Rect(0, _canvas._textMaxHeight - h, _canvas._surface->w, _canvas._textMaxHeight), _canvas._tbgcolor);

	_canvas._text.pop_back();
	_canvas._textMaxHeight -= h;
}

void MacText::drawStep(ManagedSurface *g, ManagedSurface *src, ManagedSurface *border, int x, int y, int w, int h, int xoff, int yoff, uint32 tcolor, uint32 btcolor) {
	// The fill covers the destination area the blits below write to, so it has
	// to be expressed in destination coordinates and clipped to the surface:
	// Common::Rect is 16 bit and asserts in its constructor, before any clipping
	int fillRight = MIN<int>(xoff + w, g->w);
	int fillBottom = MIN<int>(yoff + h, g->h);

	if ((x + w < src->w || y + h < src->h) && xoff < fillRight && yoff < fillBottom)
		g->fillRect(Common::Rect(xoff, yoff, fillRight, fillBottom), tcolor);

	g->simpleBlitFrom(*src, Common::Rect(MIN<int>(src->w, x), MIN<int>(src->h, y), MIN<int>(src->w, x + w), MIN<int>(src->h, y + h)), Common::Point(xoff, yoff));

	if (_scrollBar && _scrollBorder.hasBorder(kWindowBorderScrollbar)) {
		g->transBlitFrom(*border, Common::Rect(0, 0, border->w, border->h), Common::Point(0, _border), btcolor);

		if (border == &_borderSurface)
			drawScrollBar(g);
	}
}

// Draws what changes in the scroll bar over its bitmap
void MacText::drawScrollBar(ManagedSurface *g) {
	const Common::Rect bar(getScrollBarRect());
	const uint32 black = _wm->_colorBlack;
	const uint32 white = _wm->_colorWhite;

	// Like a Mac scroll bar whose maximum is its minimum, the D3-D6 projectors
	// leave the track white when there is nothing to scroll. The arrows of a
	// low field leave no room for a track.
	Common::Rect track(bar.left + 1, bar.top + kScrollArrowHeight, bar.right - 1, MAX<int>(bar.top + kScrollArrowHeight, bar.bottom - kScrollArrowHeight));
	track.clip(Common::Rect(g->w, g->h));
	if (!track.isEmpty())
		g->fillRect(track, white);

	Common::Rect thumb(getThumbRect());
	if (!thumb.isEmpty()) {
		// QuickDraw's ltGray pattern, 0x88 0x22, which starts at the top left
		// of the window
		const Common::Point origin(_dims.left, _dims.top);
		for (int y = track.top; y < track.bottom; y++) {
			for (int x = track.left; x < track.right; x++) {
				const byte row = ((y + origin.y) & 1) ? 0x22 : 0x88;
				if (row & (0x80 >> ((x + origin.x) & 7)))
					g->setPixel(x, y, black);
			}
		}
		g->fillRect(thumb, white);
		g->frameRect(thumb, black);

		Common::Rect slop(track);
		slop.grow(kScrollThumbSlop);
		if (_scrollPart == kScrollPartThumb && slop.contains(_scrollMouse)) {
			// The outline that follows the mouse is inverted
			const int top = CLIP<int>(thumb.top + getThumbOffset(), track.top, track.bottom - kScrollArrowHeight);
			for (int y = top; y < top + kScrollArrowHeight; y++) {
				for (int x = thumb.left; x < thumb.right; x++) {
					bool edge = y == top || y == top + kScrollArrowHeight - 1 || x == thumb.left || x == thumb.right - 1;
					if (edge && !((x + y + origin.x + origin.y) & 1))
						g->setPixel(x, y, g->getPixel(x, y) == black ? white : black);
				}
			}
		}
	}

	if (_scrollArrowPressed) {
		// The arrow has a head of seven lines and a shaft of four
		for (int i = 2; i <= 12; i++) {
			const int y = _scrollPart == kScrollPartLineUp ? bar.top + i : bar.bottom - 1 - i;
			const int half = i <= 8 ? i - 2 : 3;
			if (y >= 0 && y < g->h)
				g->hLine(bar.left + 7 - half, y, bar.left + 7 + half, black);
		}
	}
}

void MacText::draw(ManagedSurface *g, int x, int y, int w, int h, int xoff, int yoff) {
	if (_canvas._text.empty())
		return;

	render();

	// The scroll bar is made with the indices of the palette at the time,
	// its empty area in the transparent green. After a palette change, like
	// a field made before a new movie's palette is applied, that green would
	// show and cover the text, so make it again.
	if (_wm->_pixelformat.isCLUT8() && _borderSurface.w && _scrollBorder.hasBorder(kWindowBorderScrollbar) && _borderSurfaceKey != _wm->_colorGreen)
		resizeScrollBar(_dims.width(), _dims.height());

	drawStep(g, _canvas._surface, &_borderSurface, x, y, w, h, xoff, yoff, _canvas._tbgcolor, _wm->_pixelformat.isCLUT8() ? _wm->_colorGreen : 0);

	//_canvas._surface->rawSurface().debugPrint(0, 0, 0, 0, 0, 1, 320);
	//_canvas._glyphMask->rawSurface().debugPrint(0, 0, 0, 0, 0, 1, 320);
	//_canvas._charBoxMask->rawSurface().debugPrint(0, 0, 0, 0, 0, 1, 320);
	drawStep(_glyphMaskSurface, _canvas._glyphMask, &_borderMaskSurface, x, y, w, h, xoff, yoff, 0, 0);
	drawStep(_charBoxMaskSurface, _canvas._charBoxMask, &_borderMaskSurface, x, y, w, h, xoff, yoff, 0, 0);

	_contentIsDirty = false;
	_cursorDirty = false;

#if 0
	byte pal[256 * 3];
	Common::DumpFile out;
	Common::Path filename(Common::String::format("z-%p-1-image.png", (void *)this));
	if (out.open(filename)) {
		warning("Wrote: %s", filename.toString().c_str());
		_canvas._surface->grabPalette(pal, 0, 256);
		Image::writePNG(out, _composeSurface->rawSurface(), pal);
		out.flush();
		out.close();
	}

	// set b/w palette for mask
	for (int i = 0; i < 256; i++) {
		pal[i * 3 + 0] = i;
		pal[i * 3 + 1] = i;
		pal[i * 3 + 2] = i;
	}

	filename = Common::Path(Common::String::format("z-%p-2-glyphMask.png", (void *)this));
	if (out.open(filename)) {
		warning("Wrote: %s", filename.toString().c_str());
		Image::writePNG(out, _glyphMaskSurface->rawSurface(), pal);
		out.flush();
		out.close();
	}

	filename = Common::Path(Common::String::format("z-%p-2-charBoxMask.png", (void *)this));
	if (out.open(filename)) {
		warning("Wrote: %s", filename.toString().c_str());
		Image::writePNG(out, _charBoxMaskSurface->rawSurface(), pal);
		out.flush();
		out.close();
	}

	if (_scrollBar) {
		filename = Common::Path(Common::String::format("z-%p-2-borderMask.png", (void *)this));
		if (out.open(filename)) {
			warning("Wrote: %s", filename.toString().c_str());
			Image::writePNG(out, _borderMaskSurface.rawSurface(), pal);
			out.flush();
			out.close();
		}
	}

	filename = Common::Path(Common::String::format("z-%p-3-c-glyphMask.png", (void *)this));
	if (out.open(filename)) {
		warning("Wrote: %s", filename.toString().c_str());
		Image::writePNG(out, _canvas._glyphMask->rawSurface(), pal);
		out.flush();
		out.close();
	}

	filename = Common::Path(Common::String::format("z-%p-3-c-charBoxMask.png", (void *)this));
	if (out.open(filename)) {
		warning("Wrote: %s", filename.toString().c_str());
		Image::writePNG(out, _canvas._charBoxMask->rawSurface(), pal);
		out.flush();
		out.close();
	}
#endif
}

bool MacText::draw(bool forceRedraw) {
	if (!needsRedraw() && !forceRedraw)
		return false;

	if (!_canvas._surface) {
		warning("MacText::draw: Null surface");
		return false;
	}

	// we need to find out a way to judge whether we need to clear the surface
	// currently, we just use the _contentIsDirty
	if (_contentIsDirty)
		_composeSurface->clear(_canvas._tbgcolor);

	// TODO: Clear surface fully when background colour changes.
	_cursorDirty = false;

	Common::Point offset(calculateOffset());

	// if we are drawing the selection text or we are selecting, then we don't draw the cursor
	if (!_cursorOnDestination && !((_inTextSelection || _selectedText.endY != -1) && _active)) {
		if (!_cursorState)
			_composeSurface->blitFrom(*_cursorSurface2, *_cursorRect, Common::Point(_cursorX + offset.x, _cursorY + offset.y));
		else
			_composeSurface->blitFrom(*_cursorSurface, *_cursorRect, Common::Point(_cursorX + offset.x, _cursorY + offset.y));
	}

	if (!(_contentIsDirty || forceRedraw))
		return true;

	// The text ends at the view's edge, also in the middle of a line
	draw(_composeSurface, 0, _scrollPos, _canvas._surface->w, MIN<int>(_canvas._surface->h, getViewRect().height()), offset.x, offset.y);

	// The box shadow is black. Colour 0 is white in the Mac palettes
	for (int bb = 0; bb < _shadow; bb++) {
		_composeSurface->hLine(_shadow, _composeSurface->h - _shadow + bb, _composeSurface->w, _wm->_colorBlack);
		_composeSurface->vLine(_composeSurface->w - _shadow + bb, _shadow, _composeSurface->h - _shadow, _wm->_colorBlack);
	}

	// The border goes around the box, not around the shadow
	for (int bb = 0; bb < _border; bb++) {
		Common::Rect borderRect(bb, bb, _composeSurface->w - _shadow - bb, _composeSurface->h - _shadow - bb);
		_composeSurface->frameRect(borderRect, _borderColor);
	}

	// Inks that draw only the text keep the border and the shadow too (seen
	// in Director 4 for Windows with Matte and Background Transparent)
	ManagedSurface *masks[2] = { _glyphMaskSurface, _charBoxMaskSurface };
	for (ManagedSurface *mask : masks) {
		if (!mask || mask->w != _composeSurface->w || mask->h != _composeSurface->h)
			continue;
		for (int bb = 0; bb < _shadow; bb++) {
			mask->hLine(_shadow, mask->h - _shadow + bb, mask->w, kMaskFrame);
			mask->vLine(mask->w - _shadow + bb, _shadow, mask->h - _shadow, kMaskFrame);
		}
		for (int bb = 0; bb < _border; bb++)
			mask->frameRect(Common::Rect(bb, bb, mask->w - _shadow - bb, mask->h - _shadow - bb), kMaskFrame);
	}

	if (_selectedText.endY != -1)
		drawSelection(offset.x, offset.y);

	_contentIsDirty = false;

	return true;
}

bool MacText::draw(ManagedSurface *g, bool forceRedraw) {
	if (!draw(forceRedraw))
		return false;

	g->transBlitFrom(*_composeSurface, _composeSurface->getBounds(), Common::Point(_dims.left, _dims.top), _wm->_colorGreen2);

	return true;
}

void MacText::drawToPoint(ManagedSurface *g, Common::Rect srcRect, Common::Point dstPoint) {
	if (_canvas._text.empty())
		return;

	render();

	srcRect.clip(_canvas._surface->getBounds());

	if (srcRect.isEmpty())
		return;

	g->blitFrom(*_canvas._surface, srcRect, dstPoint);
}

void MacText::drawToPoint(ManagedSurface *g, Common::Point dstPoint) {
	if (_canvas._text.empty())
		return;

	render();

	g->blitFrom(*_canvas._surface, dstPoint);
}

// Count newline characters in String
uint getNewlinesInString(const Common::U32String &str) {
	Common::U32String::const_iterator p = str.begin();
	uint newLines = 0;
	while (*p) {
		if (*p == '\n')
			newLines++;
		p++;
	}
	return newLines;
}

void MacText::drawSelection(int xoff, int yoff) {
	// draw() has just drawn the text again, without the highlight
	if (_selectedText.endY == -1)
		return;

	_selectionIsDirty = false;

	// we check if the selection size is 0, then we don't draw it anymore, and we set the cursor here
	// it's a small optimize, but can bring us correct behavior
	if (!_inTextSelection && _selectedText.startX == _selectedText.endX && _selectedText.startY == _selectedText.endY) {
		_cursorRow = _selectedText.startRow;
		_cursorCol = _selectedText.startCol;
		updateCursorPos();
		_selectedText.startY = _selectedText.endY = -1;
		return;
	}

	SelectedText s = _selectedText;

	if (s.startY > s.endY || (s.startY == s.endY && s.startX > s.endX)) {
		SWAP(s.startX, s.endX);
		SWAP(s.startY, s.endY);
		SWAP(s.startRow, s.endRow);
		SWAP(s.startCol, s.endCol);
	}

	Common::Rect view(getViewRect());
	view.clip(Common::Rect(_composeSurface->w, _composeSurface->h));

	// The highlight ends with the text of its last line. It only fills a line
	// up to the edge if it goes on after the line, with a selected return or in
	// the next line of a wrapped paragraph, or if it ends with the whole text.
	// Below the text nothing is highlighted. (T_HILT04 in D5-unit)
	const int lastRow = _canvas._text.size() - 1;
	const bool toTextEnd = s.endRow >= lastRow && s.endCol >= _canvas.getLineCharWidth(lastRow);

	for (int row = MAX(0, s.startRow); row <= MIN(s.endRow, lastRow); row++) {
		const int left = (row == s.startRow && s.startCol != 0) ? s.startX + xoff + _canvas.getAlignOffset(row) : view.left;
		const int right = (row == s.endRow && !toTextEnd) ? (s.endCol ? s.endX + xoff + _canvas.getAlignOffset(row) : view.left) : view.right;
		const int top = getLineTop(row) - _scrollPos + yoff;
		const int bottom = MIN<int>(top + getLineHeight(row), view.bottom);
		const int x1 = MAX<int>(left, view.left);
		const int x2 = MIN<int>(right, view.right);

		for (int y = MAX<int>(top, view.top); y < bottom; y++) {
			byte *maskPtr = (byte *)_glyphMaskSurface->getBasePtr(x1, y);

			// Go through getPixel()/setPixel() so this works for every
			// pixel format, not just 8-bit surfaces. The glyph mask is
			// always 8-bit.
			for (int x = x1; x < x2; x++, maskPtr++) {
				if (_composeSurface->getPixel(x, y) == _canvas._tfgcolor)
					_composeSurface->setPixel(x, y, _canvas._tbgcolor);
				else
					_composeSurface->setPixel(x, y, _canvas._tfgcolor);
				*maskPtr = (*maskPtr == 0xff) ? 0x00 : 0xff;
			}
		}
	}
}

Common::U32String MacText::getSelection(bool formatted, bool newlines) {
	if (_selectedText.endY == -1)
		return Common::U32String();

	SelectedText s = _selectedText;

	if (s.startY > s.endY || (s.startY == s.endY && s.startX > s.endX)) {
		SWAP(s.startRow, s.endRow);
		SWAP(s.startCol, s.endCol);
	}

	return _canvas.getTextChunk(s.startRow, s.startCol, s.endRow, s.endCol, formatted, newlines);
}

void MacText::clearSelection() {
	_selectedText.endY = _selectedText.startY = -1;
	_selectionIsDirty = true;
}

uint MacText::getSelectionIndex(bool start) {
	int pos = 0;

	// Nothing is selected, both ends are at the insertion point
	if (!_inTextSelection && (_selectedText.startY < 0 && _selectedText.endY < 0))
		return getCursorIndex();

	// The selection may have been dragged backwards
	if (_selectedText.endY >= 0 && (_selectedText.startRow > _selectedText.endRow ||
			(_selectedText.startRow == _selectedText.endRow && _selectedText.startCol > _selectedText.endCol)))
		start = !start;

	if (start) {
		for (int row = 0; row < _selectedText.startRow; row++)
			pos += _canvas.getLineSpan(row);

		pos += _selectedText.startCol;
		return pos;
	} else {
		for (int row = 0; row < _selectedText.endRow; row++)
			pos += _canvas.getLineSpan(row);

		pos += _selectedText.endCol;
		return pos;
	}
}

void MacText::setSelection(int pos, bool start) {
	// -1 for start represent the beginning of text, i.e. 0
	if (pos == -1 && start)
		pos = 0;
	int row = 0, col = 0;
	int colX = 0;

	if (pos > 0) {
		while (pos > 0) {
			if (pos < _canvas.getLineSpan(row)) {
				for (uint i = 0; i < _canvas._text[row].chunks.size(); i++) {
					if ((uint)pos <= _canvas._text[row].chunks[i].text.size()) {
						colX += getStringWidth(_canvas._text[row].chunks[i], _canvas._text[row].chunks[i].text.substr(0, pos));
						col += pos;
						pos = 0;
						break;
					} else {
						colX += getStringWidth(_canvas._text[row].chunks[i], _canvas._text[row].chunks[i].text);
						pos -= _canvas._text[row].chunks[i].text.size();
						col += _canvas._text[row].chunks[i].text.size();
					}
				}
				break;
			} else {
				pos -= _canvas.getLineSpan(row);
			}

			row++;
			if ((uint)row >= _canvas._text.size()) {
				row = _canvas._text.size() - 1;
				colX = _canvas._surface->w;
				col = _canvas.getLineCharWidth(row);

				break;
			}
		}
	} else if (pos == 0) {
		colX = col = row = 0;
	} else {
		row = _canvas._text.size() - 1;
		col = _canvas.getLineCharWidth(row);
		// if we don't have any text, then we won't select the whole area.
		if (_canvas._textMaxWidth == 0)
			colX = 0;
		else
			colX = _canvas._textMaxWidth;
	}

	int rowY = 0;
	if (!_canvas._text.empty())
		rowY = _canvas._text[row].y;

	if (start) {
		_selectedText.startX = colX;
		_selectedText.startY = rowY;
		_selectedText.startCol = col;
		_selectedText.startRow = row;
	} else {
		_selectedText.endX = colX;
		_selectedText.endY = rowY;
		_selectedText.endCol = col;
		_selectedText.endRow = row;
	}

	_contentIsDirty = true;
	_selectionIsDirty = true;
}

uint MacText::getCursorIndex() {
	uint pos = _cursorCol;
	for (int row = 0; row < _cursorRow && row < (int)_canvas._text.size(); row++)
		pos += _canvas.getLineSpan(row);

	return pos;
}

void MacText::setCursorIndex(uint pos) {
	if (_canvas._text.empty())
		return;

	// This finds the line
	SelectedText selection = _selectedText;
	setSelection(pos, false);
	_cursorRow = _selectedText.endRow;
	_cursorCol = _selectedText.endCol;
	_selectedText = selection;

	updateCursorPos();
	_contentIsDirty = true;
}

MacText::EditPosition MacText::getEditPosition() {
	EditPosition res;
	res.hasSelection = hasSelection();
	res.cursor = getCursorIndex();
	res.selStart = getSelectionIndex(true);
	res.selEnd = getSelectionIndex(false);

	return res;
}

void MacText::setEditPosition(const EditPosition &position) {
	// Positions past the end of the text go to its end
	setCursorIndex(position.cursor);
	if (position.hasSelection) {
		setSelection(position.selStart, true);
		setSelection(position.selEnd, false);
	} else {
		clearSelection();
	}
}

bool MacText::isCutAllowed() {
	if (_selectedText.startRow >= _editableRow &&
			_selectedText.endRow  >= _editableRow)
		return true;

	return false;
}

Common::U32String MacText::getEditedString() {
	return _canvas.getTextChunk(_editableRow, 0, -1, -1);
}

Common::U32String MacText::getPlainText() {
	Common::U32String res;
	for (uint i = 0; i < _canvas._text.size(); i++) {
		for (uint j = 0; j < _canvas._text[i].chunks.size(); j++) {
			res += _canvas._text[i].chunks[j].text;
		}
	}

	return res;
}

Common::U32String MacText::cutSelection() {
	if (!isCutAllowed())
		return Common::U32String();

	SelectedText s = _selectedText;

	if (s.startY > s.endY || (s.startY == s.endY && s.startX > s.endX)) {
		SWAP(s.startRow, s.endRow);
		SWAP(s.startCol, s.endCol);
	}

	Common::U32String selection = _canvas.getTextChunk(s.startRow, s.startCol, s.endRow, s.endCol, true, true);

	deleteSelection();
	clearSelection();

	return selection;
}

bool MacText::processEvent(Common::Event &event) {
	if (event.type == Common::EVENT_KEYDOWN) {
		if (!_editable)
			return false;

		setActive(true);

		if (event.kbd.flags & (Common::KBD_ALT | Common::KBD_CTRL | Common::KBD_META)) {
			switch (event.kbd.keycode) {
			case Common::KEYCODE_x:
				_wm->setTextInClipboard(cutSelection());
				return true;
			case Common::KEYCODE_c:
				_wm->setTextInClipboard(getSelection(true, true));
				return true;
			case Common::KEYCODE_v:
				if (g_system->hasTextInClipboard()) {
					if (_selectedText.endY != -1)
						cutSelection();
					insertTextFromClipboard();
				}
				return true;
			default:
				return false;
			}
		}

		if (cursorTimerOwner == this)
			restartCursorTimer();

		switch (event.kbd.keycode) {
		case Common::KEYCODE_BACKSPACE:
			// if we have the selectedText, then we delete it
			if (_selectedText.endY != -1) {
				cutSelection();
				_contentIsDirty = true;
				return true;
			}
			if (_cursorRow > 0 || _cursorCol > 0) {
				deletePreviousChar(&_cursorRow, &_cursorCol);
				updateCursorPos();
				_contentIsDirty = true;
			}
			return true;

		case Common::KEYCODE_RETURN:
			addNewLine(&_cursorRow, &_cursorCol);
			updateCursorPos();
			_contentIsDirty = true;
			return true;

		case Common::KEYCODE_LEFT:
			if (_cursorCol == 0) {
				if (_cursorRow == 0) { // Nowhere to go
					return true;
				}
				_cursorRow--;
				_cursorCol = _canvas.getLineCharWidth(_cursorRow);
			} else {
				_cursorCol--;
			}
			updateCursorPos();

			return true;

		case Common::KEYCODE_RIGHT:
			if (_cursorCol >= _canvas.getLineCharWidth(_cursorRow)) {
				if (_cursorRow == getLineCount() - 1) { // Nowhere to go
					return true;
				}
				_cursorRow++;
				_cursorCol = 0;
			} else {
				_cursorCol++;
			}
			updateCursorPos();

			return true;

		case Common::KEYCODE_UP:
			if (_cursorRow == 0)
				return true;

			_cursorRow--;

			getRowCol(_cursorX, _canvas._text[_cursorRow].y, nullptr, nullptr, &_cursorRow, &_cursorCol);
			updateCursorPos();

			return true;

		case Common::KEYCODE_DOWN:
			if (_cursorRow == getLineCount() - 1)
				return true;

			_cursorRow++;

			getRowCol(_cursorX, _canvas._text[_cursorRow].y, nullptr, nullptr, &_cursorRow, &_cursorCol);
			updateCursorPos();

			return true;

		case Common::KEYCODE_DELETE:
			// first try to delete the selected text
			if (_selectedText.endY != -1) {
				cutSelection();
				_contentIsDirty = true;
				return true;
			}
			// move cursor to next one and delete previous char
			if (_cursorCol >= _canvas.getLineCharWidth(_cursorRow)) {
				if (_cursorRow == getLineCount() - 1) {
					return true;
				}
				_cursorRow++;
				_cursorCol = 0;
			} else {
				_cursorCol++;
			}
			deletePreviousChar(&_cursorRow, &_cursorCol);
			updateCursorPos();
			_contentIsDirty = true;
			return true;

		default:
			if (event.kbd.ascii == '~')
				return false;

			if (event.kbd.ascii >= 0x20 && event.kbd.ascii <= 0x7f) {
				// if we have selected text, then we delete it, then we try to insert char
				if (_selectedText.endY != -1) {
					cutSelection();
					_contentIsDirty = true;
				}
				insertChar((byte)event.kbd.ascii, &_cursorRow, &_cursorCol);
				updateCursorPos();
				_contentIsDirty = true;

				return true;
			}

			break;
		}
	}

	if (event.type == Common::EVENT_WHEELUP) {
		scroll(-2);
		return true;
	}

	if (event.type == Common::EVENT_WHEELDOWN) {
		scroll(2);
		return true;
	}

	const Common::Point widgetMouse(event.mouse.x - _dims.left, event.mouse.y - _dims.top);
	if (_scrollPart != kScrollPartNone) {
		if (event.type == Common::EVENT_MOUSEMOVE) {
			trackScrolling(widgetMouse);
			return true;
		}
		if (event.type == Common::EVENT_LBUTTONUP) {
			stopScrolling(widgetMouse);
			return true;
		}
	}

	if (event.type == Common::EVENT_LBUTTONDOWN && _scrollBar && _fixedDims && isInScrollBar(event.mouse.x, event.mouse.y) != kBorderBorder) {
		startScrolling(widgetMouse);
		return true;
	}

	if (!_selectable)
		return false;

	if (event.type == Common::EVENT_LBUTTONDOWN) {
		bool active = _active;
		_selectionBeforeClick = getSelection(false, true);
		_selStartBeforeClick = getSelectionIndex(true);
		_selEndBeforeClick = getSelectionIndex(false);
		_wm->setActiveWidget(this);
		_trackingClick = true;
		if (active || _markOnActivate) {
			// inactive -> active switching, we don't start marking the selection, because we have initial selection
			uint32 now = g_system->getMillis();
			bool doubleClick = _lastClickTime && now - _lastClickTime < kDoubleClickTime && event.mouse.sqrDist(_lastClickPos) <= 9;

			_lastClickTime = doubleClick ? 0 : now;
			_lastClickPos = event.mouse;
			if (doubleClick && selectWord(event.mouse.x, event.mouse.y)) {
				_inTextSelection = false;
				if (_menu) {
					bool cutAllowed = isCutAllowed();

					_menu->enableCommand("Edit", "Copy", true);
					_menu->enableCommand("Edit", "Cut", cutAllowed);
					_menu->enableCommand("Edit", "Clear", cutAllowed);
				}
			} else {
				startMarking(event.mouse.x, event.mouse.y);
			}
		} else {
			_lastClickTime = g_system->getMillis();
			_lastClickPos = event.mouse;
		}

		return true;
	} else if (event.type == Common::EVENT_LBUTTONUP) {
		_trackingClick = false;
		if (_inTextSelection) {
			_inTextSelection = false;

			if (_selectedText.endY == -1 ||
					(_selectedText.endX == _selectedText.startX && _selectedText.endY == _selectedText.startY)) {
				_selectedText.startY = _selectedText.endY = -1;
				_contentIsDirty = true;
				_selectionIsDirty = true;

				if (_menu)
					_menu->enableCommand("Edit", "Copy", false);

				Common::Point offset = calculateOffset();
				int x = event.mouse.x - getDimensions().left - offset.x;
				int y = event.mouse.y - getDimensions().top + _scrollPos - offset.y;

				getRowCol(x, y, nullptr, nullptr, &_cursorRow, &_cursorCol, nullptr, true);
				updateCursorPos();
				if (cursorTimerOwner == this)
					restartCursorTimer();
			} else {
				if (_menu) {
					_menu->enableCommand("Edit", "Copy", true);

					bool cutAllowed = isCutAllowed();

					_menu->enableCommand("Edit", "Cut", cutAllowed);
					_menu->enableCommand("Edit", "Clear", cutAllowed);
				}
			}
		}

		return true;
	} else if (event.type == Common::EVENT_MOUSEMOVE) {
		if (_inTextSelection) {
			updateTextSelection(event.mouse.x, event.mouse.y);
			return true;
		}
	}

	return false;
}

void MacText::scroll(int delta) {
	// disable the scroll for auto expand text
	// should be amend to check the text type. e.g. auto expand type, fixed type, scroll type.
	if (!_fixedDims)
		return;

	int oldScrollPos = _scrollPos;

	_scrollPos += delta * kConScrollStep;

	if (_editable)
		_scrollPos = CLIP<int>(_scrollPos, 0, MacText::getTextHeight() - kConScrollStep);
	else
		_scrollPos = CLIP<int>(_scrollPos, 0, MAX<int>(0, MacText::getTextHeight() - getDimensions().height()));

	undrawCursor();
	_cursorY -= (_scrollPos - oldScrollPos);
	_contentIsDirty = true;
}

void MacText::setScrollPos(int pos) {
	if (pos == _scrollPos)
		return;
	undrawCursor();
	_cursorY -= pos - _scrollPos;
	_scrollPos = pos;
	_contentIsDirty = true;
}

void MacText::startMarking(int x, int y) {
	if (_canvas._text.size() == 0)
		return;

	Common::Point offset = calculateOffset();
	x -= getDimensions().left + offset.x;
	y -= getDimensions().top + offset.y;

	y += _scrollPos;

	getRowCol(x, y, &_selectedText.startX, &_selectedText.startY, &_selectedText.startRow, &_selectedText.startCol, nullptr, true);

	_selectedText.endY = -1;

	_inTextSelection = true;
	_selectionIsDirty = true;
}

bool MacText::selectWord(int x, int y) {
	if (_canvas._text.empty())
		return false;

	Common::Point offset = calculateOffset();
	x -= getDimensions().left + offset.x;
	y -= getDimensions().top + offset.y;
	y += _scrollPos;

	int row, col;
	getRowCol(x, y, nullptr, nullptr, &row, &col);

	Common::U32String line;
	for (auto &chunk : _canvas._text[row].chunks)
		line += chunk.text;

	// The click may land after the last character of the word
	int start = MIN<int>(col, line.size());
	int end = start;
	while (start > 0 && !Common::isSpace(line[start - 1]) && !Common::isPunct(line[start - 1]))
		start--;
	while (end < (int)line.size() && !Common::isSpace(line[end]) && !Common::isPunct(line[end]))
		end++;
	if (start == end)
		return false;

	int pos = 0;
	for (int r = 0; r < row; r++)
		pos += _canvas.getLineSpan(r);
	setSelection(pos + start, true);
	setSelection(pos + end, false);

	_contentIsDirty = true;
	_selectionIsDirty = true;
	return true;
}

void MacText::updateTextSelection(int x, int y) {
	Common::Point offset = calculateOffset();
	x -= getDimensions().left + offset.x;
	y -= getDimensions().top + offset.y;

	y += _scrollPos;

	getRowCol(x, y, &_selectedText.endX, &_selectedText.endY, &_selectedText.endRow, &_selectedText.endCol, nullptr, true);

	debug(3, "s: %d,%d (%d, %d) e: %d,%d (%d, %d)", _selectedText.startX, _selectedText.startY,
			_selectedText.startRow, _selectedText.startCol, _selectedText.endX,
			_selectedText.endY, _selectedText.endRow, _selectedText.endCol);

	_contentIsDirty = true;
	_selectionIsDirty = true;
}

// Like the projectors (checked in the Mac versions of Director 3 and 4), the
// mouse isn't over any character in the margins, in the scroll bar and on the
// border. Below the last line it is.
bool MacText::toTextPos(int &x, int &y) const {
	const Common::Rect view(getViewRect());
	x -= _dims.left;
	y -= _dims.top;
	if (!view.contains(x, y))
		return false;
	x -= view.left;
	y -= view.top - _scrollPos;
	return true;
}

int MacText::getMouseChar(int x, int y) {
	if (!toTextPos(x, y))
		return -1;

	return getCharAt(x, y);
}

int MacText::getCharAt(int x, int y) {
	if (_canvas._text.empty())
		return 1;

	int dx, dy, row, col;
	getRowCol(x, y, &dx, &dy, &row, &col);
	debug(5, "mouseChar: x: %d, y: %d, row: %d, col: %d", x, y, row, col);

	int index = 1;
	for (int r = 0; r < row; r++) {
		debug(5, "mouseChar: char %d: \"%s\"", index, _canvas.getTextChunk(r, 0, r, _canvas.getLineCharWidth(r)).encode().c_str());
		index += _canvas.getLineSpan(r);
	}
	debug(5, "mouseChar: char %d: \"%s\"", index, _canvas.getTextChunk(row, 0, row, col).encode().c_str());
	index += col;

	return index;
}

int MacText::getMouseWord(int x, int y) {
	if (!toTextPos(x, y))
		return -1;

	int dx, dy, row, col;
	getRowCol(x, y, &dx, &dy, &row, &col);

	int index = 1;
	bool inWhitespace = true;
	// getMouseWord:
	// - starts from index 1
	// - a word goes from the first leading whitespace character
	//   up until the end of the word
	// - trailing whitespace or empty space at the end of a line
	//   counts as part of the word on the next line
	// - empty space at the end of the text counts as a word
	debug(5, "mouseWord: x: %d, y: %d, row: %d, col: %d", x, y, row, col);
	for (int i = 0; i < row; i++) {
		for (uint j = 0; j < _canvas._text[i].chunks.size(); j++) {
			if (_canvas._text[i].chunks[j].text.empty())
				continue;
			Common::String data = _canvas._text[i].chunks[j].getEncodedText();
			uint oldIdx = 0;
			for (uint k = 0; k < data.size(); k++) {
				char it = data[k];
				if (it == ' ' && !inWhitespace) {
					debug(5, "mouseWord: word %d: %s", index, data.substr(oldIdx, k-oldIdx).c_str());
					oldIdx = k;
					index++;
					inWhitespace = true;
				} else if (it != ' ' && inWhitespace) {
					inWhitespace = false;
				}
			}
		}
		// Reached the end of a line, if we're in a word that's the end of it
		if (!inWhitespace) {
			debug(5, "mouseWord: word %d: <redacted>", index);
			index++;
			inWhitespace = true;
		}
	}

	int cur = 0;
	for (uint j = 0; j < _canvas._text[row].chunks.size(); j++) {
		if (_canvas._text[row].chunks[j].text.empty())
			continue;
		Common::String data = _canvas._text[row].chunks[j].getEncodedText();
		uint oldIdx = 0;
		for (uint k = 0; k < data.size(); k++) {
			char it = data[k];
			cur++;
			if (it == ' ' && !inWhitespace) {
				debug(5, "mouseWord: word %d: %s", index, data.substr(oldIdx, k-oldIdx).c_str());
				oldIdx = k;
				index++;
				inWhitespace = true;
			} else if (it != ' ' && inWhitespace) {
				inWhitespace = false;
			}
			if (cur > col)
				break;
		}
		if (cur > col)
			break;
	}

	return index;
}

int MacText::getMouseItem(int x, int y) {
	if (!toTextPos(x, y))
		return -1;

	int dx, dy, row, col;
	getRowCol(x, y, &dx, &dy, &row, &col);

	// getMouseItem
	// - starts from index 1
	// - an item goes from the first non-comma character up until a comma
	// - trailing whitespace or empty space at the end of a line
	//   counts as part of the item on the next line
	// - empty space at the end of the text counts as an item
	int index = 1;
	bool onComma = false;
	for (int i = 0; i < row; i++) {
		for (uint j = 0; j < _canvas._text[i].chunks.size(); j++) {
			if (_canvas._text[i].chunks[j].text.empty())
				continue;
			Common::String data = _canvas._text[i].chunks[j].getEncodedText();
			for (auto it : data) {
				if (onComma) {
					index += 1;
					onComma = false;
				}
				if (it == ',') {
					onComma = true;
				}
			}
		}
	}

	int cur = 0;
	for (uint i = 0; i < _canvas._text[row].chunks.size(); i++) {
		if (_canvas._text[row].chunks[i].text.empty())
			continue;
		Common::String data = _canvas._text[row].chunks[i].getEncodedText();
		for (auto it : data) {
			if (onComma) {
				index += 1;
				onComma = false;
			}
			if (it == ',') {
				onComma = true;
			}
			cur++;
			if (cur > col)
				break;
		}
		if (cur > col)
			break;
	}

	return index;
}

int MacText::getMouseLine(int x, int y) {
	if (!toTextPos(x, y))
		return -1;

	int dx, dy, row, col;
	getLineCharacter(x, y, &dx, &dy, &row, &col);

	return row + 1;
}

Common::U32String MacText::getMouseLink(int x, int y) {
	Common::Point offset = calculateOffset();
	x -= getDimensions().left - offset.x;
	y -= getDimensions().top - offset.y;
	y += _scrollPos;

	int row, chunk;
	getRowCol(x, y, nullptr, nullptr, &row, nullptr, &chunk);

	if (chunk < 0)
		return Common::U32String();

	if (!_canvas._text[row].picfname.empty())
		return _canvas._text[row].pictitle;

	if (!_canvas._text[row].chunks[chunk].link.empty())
		return _canvas._text[row].chunks[chunk].link;

	return Common::U32String();
}

Common::Array<MacTextLink> MacText::getLinks() {
	Common::Array<MacTextLink> links;
	// Whether the previous chunk was part of the last link, which may go on
	bool inLink = false;

	for (uint row = 0; row < _canvas._text.size(); row++) {
		MacTextLine &line = _canvas._text[row];
		if (line.table || !line.picfname.empty()) {
			inLink = false;
			continue;
		}

		const int alignOffset = _canvas.getAlignOffset(row);
		const int top = line.y;
		const int bottom = line.y + getLineHeight(row);
		int col = 0;

		for (uint i = 0; i < line.chunks.size(); i++) {
			const MacFontRun &chunk = line.chunks[i];
			const int len = chunk.text.size();
			if (len == 0)
				continue;

			if (chunk.link.empty()) {
				inLink = false;
			} else {
				// getLineWidth() measures the characters before the given column
				const int left = _canvas.getLineWidth(row, false, col) + alignOffset;
				const int right = _canvas.getLineWidth(row, false, col + len) + alignOffset;
				const Common::Rect bounds(left, top, MAX(left + 1, right), bottom);
				const Common::U32String target(chunk.link);

				if (inLink && links.back().link == target) {
					links.back().text += chunk.text;
					links.back().bounds.extend(bounds);
				} else {
					MacTextLink link;
					link.link = target;
					link.text = chunk.text;
					link.bounds = bounds;
					links.push_back(link);
				}
				inLink = true;
			}
			col += len;
		}
	}

	return links;
}

void MacText::getRowCol(int x, int y, int *sx, int *sy, int *row, int *col, int *chunk_, bool nearest) {
	int nsx = 0, nsy = 0, nrow = 0, ncol = 0;

	if (y > _canvas._textMaxHeight) {
		x = _canvas._surface->w;
	}

	y = CLIP(y, 0, _canvas._textMaxHeight);

	nrow = _canvas._text.size();
	// use [lb, ub) bsearch here, final answer would be lb
	int lb = 0, ub = nrow;
	while (ub - lb > 1) {
		int mid = (ub + lb) / 2;
		if (_canvas._text[mid].y <= y) {
			lb = mid;
		} else {
			ub = mid;
		}
	}
	nrow = lb;

	nsy = _canvas._text[nrow].y;
	int chunk = -1;

	if (_canvas._text[nrow].chunks.size() > 0) {
		int alignOffset = _canvas.getAlignOffset(nrow) + _canvas._text[nrow].indent + _canvas._text[nrow].firstLineIndent;

		int width = 0, pwidth = 0;
		int mcol = 0, pmcol = 0;

		for (chunk = 0; chunk < (int)_canvas._text[nrow].chunks.size(); chunk++) {
			pwidth = width;
			pmcol = mcol;
			if (!_canvas._text[nrow].chunks[chunk].text.empty()) {
				width += getStringWidth(_canvas._text[nrow].chunks[chunk], _canvas._text[nrow].chunks[chunk].text);
				mcol += _canvas._text[nrow].chunks[chunk].text.size();
			}

			if (width + alignOffset > x)
				break;
		}

		if (chunk >= (int)_canvas._text[nrow].chunks.size())
			chunk = _canvas._text[nrow].chunks.size() - 1;

		if (chunk_)
			*chunk_ = (int)chunk;

		Common::U32String str = _canvas._text[nrow].chunks[chunk].text;

		// A point to the left of an indented or centered line is at its start
		ncol = pmcol;
		nsx = pwidth;

		int nextw = -1;
		for (int i = str.size(); i >= 0; i--) {
			int strw = getStringWidth(_canvas._text[nrow].chunks[chunk], str);
			if (strw + pwidth + alignOffset <= x) {
				if (nearest && nextw >= 0 && (x - pwidth - alignOffset) * 2 >= strw + nextw) {
					strw = nextw;
					i++;
				}
				ncol = pmcol + i;
				nsx = strw + pwidth;
				break;
			}

			nextw = strw;
			str.deleteLastChar();
		}
	}

	if (sx)
		*sx = nsx;
	if (sy)
		*sy = nsy;
	if (col)
		*col = ncol;
	if (row)
		*row = nrow;
	if (chunk_)
		*chunk_ = (int)chunk;
}

bool MacText::getCharPos(int index, Common::Point &pos, bool aligned) {
	if (index < 0 || _canvas._text.empty())
		return false;

	for (uint row = 0; row < _canvas._text.size(); row++) {
		MacTextLine &line = _canvas._text[row];
		int n = _canvas.getLineCharWidth(row);
		// Wrapping between words takes the space there out of the line
		bool separator = line.paragraphEnd || !line.wordContinuation;
		// The place after the last character of a line that was wrapped inside
		// a word is the next line's start
		if (index < n || (index == n && (separator || row == _canvas._text.size() - 1))) {
			int ascent = 0;
			for (auto &chunk : line.chunks) {
				const Font *font = chunk.getFont();
				if (font)
					ascent = MAX(ascent, font->getFontAscent());
			}
			pos.x = (aligned ? _canvas.getAlignOffset(row) : 0) + _canvas.getLineWidth(row, false, index);
			pos.y = line.y + ascent;
			return true;
		}
		index -= n + (separator ? 1 : 0);
	}
	return false;
}

void MacText::getLineCharacter(int x, int y, int *sx, int *sy, int *line, int *character, int *chunk_) {
	int nsx = 0, nsy = 0, nrow = 0, ncol = 0;
	getRowCol(x, y, &nsx, &nsy, &nrow, &ncol, chunk_);

	int nline = 0, ncharacter = 0;
	// Determine the position in character space, taking into account newlines.
	for (int i = 0; i < nrow; i++) {
		if (_canvas._text[i].paragraphEnd) {
			nline += 1;
			ncharacter = 0;
		} else {
			for (auto &it : _canvas._text[i].chunks) {
				ncharacter += it.text.size();
			}
		}
	}


	for (uint i = 0; i < _canvas._text[nrow].chunks.size(); i++) {
		Common::U32String &text =  _canvas._text[nrow].chunks[i].text;
		if (ncol > (int)text.size()) {
			ncol -= text.size();
			ncharacter += text.size();
		} else {
			ncharacter += ncol;
		}
	}

	if (line)
		*line = nline;
	if (character)
		*character = ncharacter;
}



Common::U32String MacText::getTextChunk(int startRow, int startCol, int endRow, int endCol, bool formatted, bool newlines) {
	return _canvas.getTextChunk(startRow, startCol, endRow, endCol, formatted, newlines);
}

// mostly, we referring reshuffleParagraph to implement this function
void MacText::insertTextFromClipboard() {
	int ppos = 0;
	Common::U32String str = _wm->getTextFromClipboard(Common::U32String(_defaultFormatting.toString()), &ppos);

	if (_canvas._text.empty()) {
		_canvas.splitString(str, -1, _defaultFormatting);
	} else {
		int start = _cursorRow, end = _cursorRow;

		while (start && !_canvas._text[start - 1].paragraphEnd)
			start--;

		while (end < (int)_canvas._text.size() - 1 && !_canvas._text[end].paragraphEnd)
			end++;

		for (int i = start; i < _cursorRow; i++)
			ppos += _canvas.getLineCharWidth(i);
		ppos += _cursorCol;

		Common::U32String pre_str = _canvas.getTextChunk(start, 0, _cursorRow, _cursorCol, true, true);
		Common::U32String sub_str = _canvas.getTextChunk(_cursorRow, _cursorCol, end, _canvas.getLineCharWidth(end, true), true, true);

		// Remove it from the text
		for (int i = start; i <= end; i++) {
			_canvas._text.remove_at(start);
		}
		_canvas.splitString(pre_str + str + sub_str, start, _defaultFormatting);

		_cursorRow = start;
	}

	while (ppos > _canvas.getLineCharWidth(_cursorRow, true)) {
		ppos -= _canvas.getLineCharWidth(_cursorRow, true);

		if (_cursorRow == (int)_canvas._text.size() - 1)
			break;

		_cursorRow++;
	}
	_cursorCol = ppos;
	recalcDims();
	updateCursorPos();
	_fullRefresh = true;
	render();
}

void MacText::setText(const Common::U32String &str) {
	_str = str;
	_canvas._text.clear();
	_canvas.splitString(_str, -1, _defaultFormatting);

	_cursorRow = _cursorCol = 0;
	recalcDims();
	updateCursorPos();
	_fullRefresh = true;
	render();

	if (_selectable) {
		setSelection(_selStart, true);
		setSelection(_selEnd, false);
	}

	_contentIsDirty = true;
}

//////////////////
// Text editing
void MacText::insertChar(byte c, int *row, int *col) {
	if (_canvas._text.empty() || _canvas._text[*row].chunks.empty()) {
		appendTextDefault(Common::String(c));
		(*col)++;

		return;
	}

	MacTextLine *line = &_canvas._text[*row];
	int pos = *col;
	uint ch = line->getChunkNum(&pos);

	Common::U32String newchunk = line->chunks[ch].text;

	if (pos >= (int)newchunk.size())
		newchunk += c;
	else
		newchunk.insertChar(c, pos);
	int chunkw = getStringWidth(line->chunks[ch], newchunk);
	int oldw = getStringWidth(line->chunks[ch], line->chunks[ch].text);

	line->chunks[ch].text = newchunk;
	line->width = -1;	// Force recalc

	(*col)++;

	bool needsReshuffle = _canvas._wordWrap && _canvas.getLineWidth(*row) - oldw + chunkw > _canvas._maxWidth;
	needsReshuffle |= (_canvas._textAlignment != kTextAlignLeft);

	if (needsReshuffle) {
		_canvas.reshuffleParagraph(row, col, _defaultFormatting);
		_fullRefresh = true;
		recalcDims();
		render();
	} else {
		recalcDims();
		_canvas.render(*row, *row);
	}
	for (int i = 0; i < (int)_canvas._text.size(); i++) {
		D(9, "**insertChar line %d isEnd %d", i, _canvas._text[i].paragraphEnd);
		for (int j = 0; j < (int)_canvas._text[i].chunks.size(); j++) {
			D(9, "[%d] \"%s\"",_canvas._text[i].chunks[j].text.size(), Common::toPrintable(_canvas._text[i].chunks[j].text.encode()).c_str());
		}
	}
	D(9, "**insertChar cursor row %d col %d", _cursorRow, _cursorCol);
}

void MacText::deleteSelection() {
	// TODO: maybe we need to implement an individual delete part for mactext
	if (_selectedText.endY == -1 || (_selectedText.startX == _selectedText.endX && _selectedText.startY == _selectedText.endY))
		return;
	if (_selectedText.startRow == -1 || _selectedText.startCol == -1 || _selectedText.endRow == -1 || _selectedText.endCol == -1)
		error("deleting non-existing selected area");

	SelectedText s = _selectedText;
	if (s.startY > s.endY || (s.startY == s.endY && s.startX > s.endX)) {
		SWAP(s.startX, s.endX);
		SWAP(s.startY, s.endY);
		SWAP(s.startRow, s.endRow);
		SWAP(s.startCol, s.endCol);
	}

	int row = s.endRow, col = s.endCol;

	while (row != s.startRow || col != s.startCol) {
		if (row == 0 && col == 0)
			break;
		deletePreviousCharInternal(&row, &col);
	}

	_canvas.reshuffleParagraph(&row, &col, _defaultFormatting);

	_fullRefresh = true;
	recalcDims();
	render();

	// update cursor position
	_cursorRow = row;
	_cursorCol = col;
	updateCursorPos();
}

void MacText::deletePreviousCharInternal(int *row, int *col) {
	if (*col == 0) { // Need to glue the lines
		*col = _canvas.getLineCharWidth(*row - 1);
		(*row)--;

#if DEBUG
		D(9, "MacText::deletePreviousCharInternal: Chunks: ");
		for (auto &ch : _canvas._text[*row].chunks)
			ch.debugPrint();

		D(9, "");
#endif
		// formatting matches, glue texts as normal
		if (_canvas._text[*row].lastChunk().equals(_canvas._text[*row + 1].firstChunk())) {
			_canvas._text[*row].lastChunk().text += _canvas._text[*row + 1].firstChunk().text;
			_canvas._text[*row + 1].firstChunk().text.clear();
		} else {
			// formatting doesn't match, move whole chunk
			_canvas._text[*row].chunks.push_back(MacFontRun(_canvas._text[*row + 1].firstChunk()));
			_canvas._text[*row].firstChunk().text.clear();
		}
		_canvas._text[*row].paragraphEnd = _canvas._text[*row + 1].paragraphEnd;

		for (uint i = 1; i < _canvas._text[*row + 1].chunks.size(); i++)
			_canvas._text[*row].chunks.push_back(MacFontRun(_canvas._text[*row + 1].chunks[i]));

		_canvas._text.remove_at(*row + 1);
	} else {
		int pos = *col - 1;
		uint ch = _canvas._text[*row].getChunkNum(&pos);

		int size = (int)_canvas._text[*row].chunks[ch].text.size();

		if (size > 0) {
			if (pos == size)
				pos--;

			_canvas._text[*row].chunks[ch].text.deleteChar(pos);
		}

		(*col)--;
	}

	_canvas._text[*row].width = -1; // flush the cache
}

void MacText::deletePreviousChar(int *row, int *col) {
	if (*col == 0 && *row == 0) // nothing to do
		return;
	deletePreviousCharInternal(row, col);

	for (int i = 0; i < (int)_canvas._text.size(); i++) {
		D(9, "**deleteChar line %d", i);
		for (int j = 0; j < (int)_canvas._text[i].chunks.size(); j++) {
			D(9, "[%d] \"%s\"",_canvas._text[i].chunks[j].text.size(), Common::toPrintable(_canvas._text[i].chunks[j].text.encode()).c_str());
		}
	}
	D(9, "**deleteChar cursor row %d col %d", _cursorRow, _cursorCol);

	_canvas.reshuffleParagraph(row, col, _defaultFormatting);

	_fullRefresh = true;
	recalcDims();
	render();
}

void MacText::addNewLine(int *row, int *col) {
	if (_canvas._text.empty()) {
		appendTextDefault(Common::String("\n"));
		(*row)++;

		return;
	}

	MacTextLine *line = &_canvas._text[*row];
	int pos = *col;
	uint ch = line->getChunkNum(&pos);

#if DEBUG
	D(9, "MacText::addNewLine: Chunks: ");
	for (auto &c : line->chunks)
		c.debugPrint();

	D(9, "");
#endif

	MacFontRun newchunk = line->chunks[ch];
	MacTextLine newline;

	// we have to inherit paragraphEnd from the origin line
	newline.paragraphEnd = line->paragraphEnd;

	newchunk.text = line->chunks[ch].text.substr(pos);
	line->chunks[ch].text = line->chunks[ch].text.substr(0, pos);
	line->paragraphEnd = true;
	newline.chunks.push_back(newchunk);

	for (uint i = ch + 1; i < line->chunks.size(); i++) {
		newline.chunks.push_back(MacFontRun(line->chunks[i]));
	}
	for (uint i = line->chunks.size() - 1; i >= ch + 1; i--) {
		line->chunks.pop_back();
	}
	line->width = -1; // Drop cache

	_canvas._text[*row].width = -1; // flush the cache

	_canvas._text.insert_at(*row + 1, newline);

	(*row)++;
	*col = 0;

	_canvas.reshuffleParagraph(row, col, _defaultFormatting);

	for (int i = 0; i < (int)_canvas._text.size(); i++) {
		D(9, "** addNewLine line %d", i);
		for (int j = 0; j < (int)_canvas._text[i].chunks.size(); j++) {
			D(9, "[%d] \"%s\"",_canvas._text[i].chunks[j].text.size(), Common::toPrintable(_canvas._text[i].chunks[j].text.encode()).c_str());
		}
	}
	D(9, "** addNewLine cursor row %d col %d", _cursorRow, _cursorCol);

	_fullRefresh = true;
	recalcDims();
	render();
}

//////////////////
// Cursor stuff

// The insertion point is hidden for one blink after a key or a click, as in
// TextEdit and the D4 Windows projector
void MacText::restartCursorTimer() {
	g_system->getTimerManager()->removeTimerProc(&cursorTimerHandler);
	cursorTimerOwner = this;
	_cursorState = false;
	_cursorDirty = true;
	g_system->getTimerManager()->installTimerProc(&cursorTimerHandler, kCursorBlinkTime * 1000, this, "macEditableText");
}

void MacText::stopCursorTimer() {
	if (cursorTimerOwner != this)
		return;
	g_system->getTimerManager()->removeTimerProc(&cursorTimerHandler);
	cursorTimerOwner = nullptr;
}

static void cursorTimerHandler(void *refCon) {
	MacText *w = (MacText *)refCon;

	if (!w->_cursorOff)
		w->_cursorState = !w->_cursorState;

	w->_cursorDirty = true;
}

void MacText::updateCursorPos() {
	if (_canvas._text.empty()) {
		_cursorX = _cursorY = 0;
	} else {
		undrawCursor();

		_cursorRow = MIN<int>(_cursorRow, _canvas._text.size() - 1);

		int alignOffset = _canvas.getAlignOffset(_cursorRow);

		_cursorY = _canvas._text[_cursorRow].y - _scrollPos;
		_cursorX = _canvas.getLineWidth(_cursorRow, false, _cursorCol) + alignOffset;
	}

	int cursorHeight = getLineHeight(_cursorRow);

	if (cursorHeight == 0)
		cursorHeight = 12;

	// Do not exceed max height and widget height
	cursorHeight = MIN<int>(MIN<int>(cursorHeight, kCursorMaxHeight), _dims.height());

	_cursorRect->setHeight(cursorHeight);

	_cursorDirty = true;
}

bool MacText::getVisibleCursorRect(Common::Rect &rect) {
	if (!_active || !_editable || !_cursorState || _inTextSelection || _selectedText.endY != -1)
		return false;

	Common::Point offset(calculateOffset());
	rect = Common::Rect(*_cursorRect);
	rect.translate(_cursorX + offset.x, _cursorY + offset.y);
	rect.clip(Common::Rect(_dims.width(), _dims.height()));
	return !rect.isEmpty();
}

void MacText::undrawCursor() {
	_cursorDirty = true;

	if (_cursorOnDestination)
		return;

	Common::Point offset(calculateOffset());
	_composeSurface->blitFrom(*_cursorSurface2, *_cursorRect, Common::Point(_cursorX + offset.x, _cursorY + offset.y));
}

} // End of namespace Graphics
