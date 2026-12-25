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

#include "common/ptr.h"
#include "common/system.h"

#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/videoworks-window.h"

// The frame, the scroll bars and the outlines are those of System 6

namespace Director {

enum {
	kVWWTitleHeight = 19,		// with the lines above and below
	kVWWInfoHeight = 21,
	kVWWBarSize = 16,
	kVWWGlyphSize = 14,

	// Time of a scrolling step in ms, measured on an emulated Macintosh Portable.
	// The player doesn't wait, and scrolling sideways is slower
	kVWWStepTimeHorizontal = 41,
	kVWWStepTimeVertical = 23,

	// Where the window can go, and the smallest size
	kVWWLimitTop = 24,
	kVWWLimitLeft = 4,
	kVWWLimitMargin = 4
};

static const char *const arrowUp[kVWWGlyphSize] = {
	"..............",
	"......#.......",
	".....#.#......",
	"....#...#.....",
	"...#.....#....",
	"..#.......#...",
	".#.........#..",
	"####.....####.",
	"...#.....#....",
	"...#.....#....",
	"...#.....#....",
	"...#######....",
	"..............",
	".............."
};

static const char *const arrowDown[kVWWGlyphSize] = {
	"..............",
	"..............",
	"...#######....",
	"...#.....#....",
	"...#.....#....",
	"...#.....#....",
	"####.....####.",
	".#.........#..",
	"..#.......#...",
	"...#.....#....",
	"....#...#.....",
	".....#.#......",
	"......#.......",
	".............."
};

static const char *const arrowLeft[kVWWGlyphSize] = {
	"......#.......",
	".....##.......",
	"....#.#.......",
	"...#..#####...",
	"..#.......#...",
	".#........#...",
	"#.........#...",
	".#........#...",
	"..#.......#...",
	"...#..#####...",
	"....#.#.......",
	".....##.......",
	"......#.......",
	".............."
};

static const char *const arrowRight[kVWWGlyphSize] = {
	".......#......",
	".......##.....",
	".......#.#....",
	"...#####..#...",
	"...#.......#..",
	"...#........#.",
	"...#.........#",
	"...#........#.",
	"...#.......#..",
	"...#####..#...",
	".......#.#....",
	".......##.....",
	".......#......",
	".............."
};

static const char *const growIcon[kVWWGlyphSize] = {
	"..............",
	"..............",
	"..#######.....",
	"..#.....#.....",
	"..#.....#####.",
	"..#.....#...#.",
	"..#.....#...#.",
	"..#.....#...#.",
	"..#######...#.",
	"....#.......#.",
	"....#.......#.",
	"....#.......#.",
	"....#########.",
	".............."
};

VideoWorksWindow::VideoWorksWindow(int id, Graphics::MacWindowManager *wm, Graphics::MacWindow *stage, const Common::String *infoFormats) :
		MacWindow(id, false, false, false, wm), _stage(stage), _castId(0), _hasScrollBars(false), _hasInfo(false),
		_hasGoAway(false), _windowTitle("Tour Guide"), _closeBoxPressed(false), _pressedPart(kPartNone),
		_pressedVertical(false), _thumbOutline(-1), _buttonDown(false) {
	// Items 3 to 5 of the player's STR# 121, which follow a number
	static const char *const defaults[3] = { " items", "K in disk", "K available" };
	for (int i = 0; i < 3; i++)
		_infoFormats[i] = infoFormats[i].empty() ? Common::String(defaults[i]) : infoFormats[i];
	setVisible(false);
	setPort(Common::Rect(50, 50, 200, 200));
}

// 0x145d8
void VideoWorksWindow::setStyle(int proc, bool hasInfo, bool hasGoAway, const int *infoNumbers) {
	hide();
	_hasScrollBars = proc == 0 || proc == 8;
	_hasInfo = hasInfo;
	_hasGoAway = hasGoAway;
	for (int i = 0; i < 3; i++)
		_info[i] = Common::String::format("%d%s", infoNumbers[i], _infoFormats[i].c_str());
	for (int i = 0; i < 2; i++) {
		// From the player's CNTL resources 265 and 266
		_bars[i].value = 0;
		_bars[i].max = 500;
	}
	_castId = 0;
	setPort(Common::Rect(50, 50, 200, 200));
	layOut();
}

void VideoWorksWindow::setWindowTitle(const Common::String &title) {
	_windowTitle = title;
	_contentIsDirty = true;
}

// 0x1208c
void VideoWorksWindow::displayCast(int castId) {
	if (castId == _castId)
		return;
	_castId = castId;
	updateLimits();
	updateContent();
}

// 0x1445a. The scroll bars keep their limits, which come from the size the
// window had at "Display Cast": here they can be active without a reason.
void VideoWorksWindow::showAt(const Common::Rect &rect) {
	const Common::Rect &stage = _stage->getInnerDimensions();
	Common::Rect port(rect);
	port.translate(stage.left, stage.top);
	setPort(port);
	layOut();
	updateContent();
	if (!isVisible()) {
		setVisible(true);
		_wm->setActiveWindow(getId());
	}
}

void VideoWorksWindow::hide() {
	if (!isVisible())
		return;
	setVisible(false);
	_wm->setActiveWindow(_stage->getId());
}

void VideoWorksWindow::setPort(const Common::Rect &port) {
	_port = port;
	// With the frame, and the shadow at the right and at the bottom
	_dims = Common::Rect(port.left - 1, port.top - kVWWTitleHeight, port.right + 2, port.bottom + 2);
	_contentIsDirty = true;
	_wm->setFullRefresh(true);
}

// 0x13f0a and 0x140f0
void VideoWorksWindow::layOut() {
	_content = _port;
	_content.top += _hasInfo ? kVWWInfoHeight : 0;
	_content.right = MAX<int>(_content.left, _content.right - (kVWWBarSize - 1));
	_content.bottom = MAX<int>(_content.top, _content.bottom - (kVWWBarSize - 1));

	_bars[0].page = _content.width() / 2;
	_bars[1].page = _content.height() / 2;
	_bars[0].line = MAX(_bars[0].page / 8, 1);
	_bars[1].line = MAX(_bars[1].page / 8, 1);

	// The lines around them lie on the frame of the window
	const int top = _hasInfo ? _port.top + 20 : _port.top - 1;
	const int barTop = _port.bottom - kVWWBarSize + 1;
	const int barLeft = _port.right - kVWWBarSize + 1;
	_bars[0].rect = Common::Rect(_port.left - 1, barTop, MAX<int>(barLeft + 1, _port.left - 1), barTop + kVWWBarSize);
	_bars[1].rect = Common::Rect(barLeft, top, barLeft + kVWWBarSize, MAX<int>(barTop + 1, top));
}

static CastMember *getVideoWorksCast(int castId) {
	Movie *movie = castId > 0 ? g_director->getCurrentMovie() : nullptr;
	return movie ? movie->getCastMember(CastMemberID(castId, DEFAULT_CAST_LIB)) : nullptr;
}

// 0x13fae
void VideoWorksWindow::updateLimits() {
	CastMember *member = getVideoWorksCast(_castId);
	const Common::Rect paint = member ? member->_boundingRect : Common::Rect();
	// The height of the line with the numbers is not counted
	const int overflow[2] = {
		paint.width() - (_port.width() - (kVWWBarSize - 1)),
		paint.height() - (_port.height() - (kVWWBarSize - 1))
	};
	for (int i = 0; i < 2; i++)
		_bars[i].max = MAX(MAX(overflow[i], _bars[i].value), 0);
	_contentIsDirty = true;
}

// 0x13c04
void VideoWorksWindow::updateContent() {
	_contentIsDirty = true;
	if (_content.isEmpty())
		return;

	if (_contentSurface.w != _content.width() || _contentSurface.h != _content.height())
		_contentSurface.create(_content.width(), _content.height(), _wm->_pixelformat);
	_contentSurface.clear(_wm->_colorWhite);

	CastMember *member = getVideoWorksCast(_castId);
	if (!member)
		return;
	member->load();

	Sprite sprite;
	sprite._movie = g_director->getCurrentMovie();
	sprite.setCast(CastMemberID(_castId, DEFAULT_CAST_LIB));
	sprite._ink = kInkTypeCopy;
	sprite._foreColor = _wm->_colorBlack;
	sprite._backColor = _wm->_colorWhite;

	Common::Rect bbox;
	if (member->_type == kCastBitmap) {
		sprite._spriteType = kBitmapSprite;
		bbox = member->_initialRect;
		bbox.translate(-member->_boundingRect.left, -member->_boundingRect.top);
	} else if (member->_type == kCastText) {
		sprite._spriteType = kTextSprite;
		bbox = Common::Rect(3, 0, MAX(_content.width() - 3, 3), MAX<int>(_content.height(), member->_boundingRect.height()));
	} else {
		return;
	}
	bbox.translate(-_bars[0].value, -_bars[1].value);

	Channel channel(nullptr, &sprite);
	channel.setBbox(bbox.left, bbox.top, bbox.right, bbox.bottom);
	Common::Rect dest(bbox);
	dest.clip(Common::Rect(_content.width(), _content.height()));
	if (dest.isEmpty())
		return;
	channel.replaceWidget();
	Window::inkBlitFrom(&channel, dest, &_contentSurface);
}

// The top or the left of the thumb, from the start of the bar
int VideoWorksWindow::getThumbPos(bool vertical, int value) const {
	const ScrollBar &bar = _bars[vertical];
	const int travel = MAX((vertical ? bar.rect.height() : bar.rect.width()) - 3 * kVWWBarSize, 0);
	return kVWWBarSize + (bar.max > 0 ? (value * travel + bar.max / 2) / bar.max : 0);
}

Common::Rect VideoWorksWindow::getThumbRect(bool vertical, int pos) const {
	const Common::Rect &bar = _bars[vertical].rect;
	if (vertical)
		return Common::Rect(bar.left + 1, bar.top + pos, bar.right - 1, bar.top + pos + kVWWBarSize);
	return Common::Rect(bar.left + pos, bar.top + 1, bar.left + pos + kVWWBarSize, bar.bottom - 1);
}

VideoWorksWindow::Part VideoWorksWindow::findPart(bool vertical, const Common::Point &pos) const {
	const ScrollBar &bar = _bars[vertical];
	if (!_hasScrollBars || bar.max <= 0 || !bar.rect.contains(pos))
		return kPartNone;

	const int p = vertical ? pos.y - bar.rect.top : pos.x - bar.rect.left;
	const int length = vertical ? bar.rect.height() : bar.rect.width();
	if (p < kVWWBarSize)
		return kPartLineBack;
	if (p >= length - kVWWBarSize)
		return kPartLineForward;
	const int thumb = getThumbPos(vertical, bar.value);
	if (p < thumb)
		return kPartPageBack;
	return p < thumb + kVWWBarSize ? kPartThumb : kPartPageForward;
}

void VideoWorksWindow::scroll(bool vertical, int value) {
	ScrollBar &bar = _bars[vertical];
	value = CLIP(value, 0, bar.max);
	if (value == bar.value)
		return;
	bar.value = value;
	updateContent();
}

void VideoWorksWindow::drawGlyph(Graphics::ManagedSurface *g, const char *const *glyph, int x, int y, bool filled) {
	for (int row = 0; row < kVWWGlyphSize; row++) {
		int first = -1, last = -1;
		for (int col = 0; col < kVWWGlyphSize; col++) {
			if (glyph[row][col] != '#')
				continue;
			if (first < 0)
				first = col;
			last = col;
			g->hLine(x + col, y + row, x + col, _wm->_colorBlack);
		}
		if (filled && first >= 0)
			g->hLine(x + first, y + row, x + last, _wm->_colorBlack);
	}
}

void VideoWorksWindow::drawFrame(Graphics::ManagedSurface *g) {
	const uint32 black = _wm->_colorBlack, white = _wm->_colorWhite;
	const int left = _port.left, top = _port.top, right = _port.right, bottom = _port.bottom;
	const int titleTop = top - kVWWTitleHeight;

	g->fillRect(Common::Rect(left, titleTop + 1, right, bottom), white);
	g->frameRect(Common::Rect(left - 1, titleTop, right + 1, bottom + 1), black);
	g->hLine(left, top - 1, right - 1, black);
	// The shadow
	g->vLine(right + 1, titleTop + 1, bottom + 1, black);
	g->hLine(left, bottom + 1, right + 1, black);

	for (int y = titleTop + 4; y <= titleTop + 14; y += 2)
		g->hLine(left + 1, y, right - 2, black);

	Common::Rect box(left + 8, titleTop + 4, left + 19, titleTop + 15);
	if (_hasGoAway) {
		g->fillRect(Common::Rect(box.left - 1, box.top, box.right + 1, box.bottom), white);
		g->frameRect(box, black);
		if (_closeBoxPressed) {
			// Rays around the centre
			const int x = box.left + 5, y = box.top + 5;
			for (int i = 2; i <= 3; i++) {
				g->hLine(x - i, y - i, x - i, black);
				g->hLine(x + i, y - i, x + i, black);
				g->hLine(x - i, y + i, x - i, black);
				g->hLine(x + i, y + i, x + i, black);
			}
			g->vLine(x, y - 4, y - 2, black);
			g->vLine(x, y + 2, y + 4, black);
			g->hLine(x - 4, y, x - 2, black);
			g->hLine(x + 2, y, x + 4, black);
		}
	}

	box.moveTo(right - 19, titleTop + 4);
	g->fillRect(Common::Rect(box.left - 1, box.top, box.right + 1, box.bottom), white);
	g->frameRect(box, black);
	g->vLine(box.left + 6, box.top, box.top + 6, black);
	g->hLine(box.left, box.top + 6, box.left + 6, black);

	const Graphics::Font *font = _wm->_fontMan->getFont(Graphics::MacFont(Graphics::kMacFontSystem, 12));
	const int width = font->getStringWidth(_windowTitle);
	if (width) {
		const int center = left + _port.width() / 2;
		g->fillRect(Common::Rect(center - (width + 1) / 2 - 6, titleTop + 1, center - width / 2 + width + 6, top - 1), white);
		font->drawString(g, _windowTitle, center - width / 2, top - 5 - font->getFontAscent(), width, black);
	}
}

// 0x13d0c
void VideoWorksWindow::drawInfo(Graphics::ManagedSurface *g) {
	const uint32 black = _wm->_colorBlack;
	g->hLine(_port.left, _port.top + 18, _port.right - 1, black);
	g->hLine(_port.left, _port.top + 20, _port.right - 1, black);

	const Graphics::Font *font = _wm->_fontMan->getFont(Graphics::MacFont(Graphics::kMacFontGeneva, 9));
	const int y = _port.top + 12 - font->getFontAscent();
	for (int i = 0; i < 3; i++) {
		const int width = font->getStringWidth(_info[i]);
		const int x = i == 0 ? 5 : i == 1 ? _port.width() / 2 - width / 2 : _port.width() - width - 5;
		font->drawString(g, _info[i], _port.left + x, y, width, black);
	}
}

void VideoWorksWindow::drawScrollBar(Graphics::ManagedSurface *g, bool vertical) {
	const uint32 black = _wm->_colorBlack;
	const ScrollBar &bar = _bars[vertical];
	const Common::Rect &rect = bar.rect;
	const int length = vertical ? rect.height() : rect.width();
	if (length < 2 * kVWWBarSize)
		return;

	g->fillRect(rect, _wm->_colorWhite);
	g->frameRect(rect, black);

	Common::Rect gray(rect);
	const Part pressed = _pressedVertical == vertical ? _pressedPart : kPartNone;
	if (vertical) {
		drawGlyph(g, arrowUp, rect.left + 1, rect.top + 1, pressed == kPartLineBack);
		drawGlyph(g, arrowDown, rect.left + 1, rect.bottom - kVWWBarSize + 1, pressed == kPartLineForward);
		g->hLine(rect.left, rect.top + kVWWBarSize - 1, rect.right - 1, black);
		g->hLine(rect.left, rect.bottom - kVWWBarSize, rect.right - 1, black);
		gray = Common::Rect(rect.left + 1, rect.top + kVWWBarSize, rect.right - 1, MAX(rect.top + kVWWBarSize, rect.bottom - kVWWBarSize));
	} else {
		drawGlyph(g, arrowLeft, rect.left + 1, rect.top + 1, pressed == kPartLineBack);
		drawGlyph(g, arrowRight, rect.right - kVWWBarSize + 1, rect.top + 1, pressed == kPartLineForward);
		g->vLine(rect.left + kVWWBarSize - 1, rect.top, rect.bottom - 1, black);
		g->vLine(rect.right - kVWWBarSize, rect.top, rect.bottom - 1, black);
		gray = Common::Rect(rect.left + kVWWBarSize, rect.top + 1, MAX(rect.left + kVWWBarSize, rect.right - kVWWBarSize), rect.bottom - 1);
	}

	// An inactive bar is empty
	if (bar.max <= 0)
		return;

	// The pattern starts at the top left of the window
	for (int y = gray.top; y < gray.bottom; y++) {
		for (int x = gray.left; x < gray.right; x++) {
			if (((x - _port.left) & 3) == (((y - _port.top) & 1) ? 2 : 0))
				g->hLine(x, y, x, black);
		}
	}

	const Common::Rect thumb = getThumbRect(vertical, getThumbPos(vertical, bar.value));
	if (gray.contains(thumb)) {
		g->fillRect(thumb, _wm->_colorWhite);
		g->frameRect(thumb, black);
	}
	if (_thumbOutline >= 0 && _pressedVertical == vertical)
		g->frameRect(getThumbRect(vertical, _thumbOutline), black);
}

bool VideoWorksWindow::draw(Graphics::ManagedSurface *g, bool forceRedraw) {
	if (!_contentIsDirty && !forceRedraw)
		return false;

	drawFrame(g);
	if (!_content.isEmpty() && _contentSurface.w)
		g->simpleBlitFrom(_contentSurface, Common::Point(_content.left, _content.top));
	if (_hasInfo)
		drawInfo(g);
	if (_hasScrollBars) {
		drawScrollBar(g, true);
		drawScrollBar(g, false);
		drawGlyph(g, growIcon, _port.right - kVWWGlyphSize, _port.bottom - kVWWGlyphSize, false);
	}
	_contentIsDirty = false;
	return true;
}

// 0x144e6
bool VideoWorksWindow::processEvent(Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
		break;
	case Common::EVENT_KEYDOWN:
	case Common::EVENT_KEYUP:
	case Common::EVENT_WHEELUP:
	case Common::EVENT_WHEELDOWN:
		// The movie gets the keys
		return _stage->processEvent(event);
	case Common::EVENT_LBUTTONUP:
		_buttonDown = false;
		return true;
	default:
		return true;
	}

	if (_buttonDown)
		return true;
	_buttonDown = true;

	const Common::Point pos = event.mouse;
	const int titleTop = _port.top - kVWWTitleHeight;
	const Common::Rect closeBox(_port.left + 8, titleTop + 4, _port.left + 19, titleTop + 15);
	const Common::Rect zoomBox(_port.right - 19, titleTop + 4, _port.right - 8, titleTop + 15);
	const Common::Rect growBox(_port.right - kVWWBarSize + 1, _port.bottom - kVWWBarSize + 1, _port.right, _port.bottom);

	if (_hasGoAway && closeBox.contains(pos)) {
		trackCloseBox();
	} else if (zoomBox.contains(pos)) {
		// The player does nothing with it
	} else if (pos.y < _port.top) {
		trackMove(pos);
	} else if (_hasScrollBars && growBox.contains(pos)) {
		trackGrow(pos);
	} else {
		for (int i = 0; i < 2; i++) {
			const Part part = findPart(i, pos);
			if (part == kPartThumb)
				trackThumb(i, pos);
			else if (part != kPartNone)
				trackScrollBar(i, pos);
			if (part != kPartNone)
				break;
		}
	}
	return true;
}

// The player waits for the release of the button. Returns false after it.
bool VideoWorksWindow::waitForEvent(Common::Event &event) {
	bool quit = false;
	event = Common::Event();
	while (g_director->pollModalEvent(event, quit)) {
		if (event.type == Common::EVENT_LBUTTONUP || event.type == Common::EVENT_MOUSEMOVE) {
			// The window manager keeps track of the button and the mouse
			_wm->processEvent(event);
			return event.type != Common::EVENT_LBUTTONUP;
		}
	}
	if (quit)
		return false;
	event = Common::Event();
	g_system->delayMillis(5);
	g_system->updateScreen();
	return _buttonDown;
}

void VideoWorksWindow::redraw() {
	_contentIsDirty = true;
	g_director->draw();
}

void VideoWorksWindow::trackCloseBox() {
	const int titleTop = _port.top - kVWWTitleHeight;
	const Common::Rect box(_port.left + 8, titleTop + 4, _port.left + 19, titleTop + 15);
	_closeBoxPressed = true;
	redraw();

	Common::Event event;
	bool more = true;
	while (more) {
		more = waitForEvent(event);
		if (event.type == Common::EVENT_INVALID)
			continue;
		const bool inside = box.contains(event.mouse);
		if (inside != _closeBoxPressed) {
			_closeBoxPressed = inside;
			redraw();
		}
	}

	const bool close = _closeBoxPressed && event.type == Common::EVENT_LBUTTONUP;
	_closeBoxPressed = false;
	_contentIsDirty = true;
	if (close)
		hide();
}

// 0x1431a. It scrolls until the button is released, as long as the mouse is
// on the same part.
void VideoWorksWindow::trackScrollBar(bool vertical, const Common::Point &pos) {
	const Part part = findPart(vertical, pos);
	ScrollBar &bar = _bars[vertical];
	Common::Point mouse = pos;
	Common::Event event;
	uint32 nextTime = g_system->getMillis();
	bool more = true;
	_pressedVertical = vertical;

	while (more) {
		const bool inside = findPart(vertical, mouse) == part;
		if ((_pressedPart == part) != inside) {
			_pressedPart = inside ? part : kPartNone;
			redraw();
		}

		if (inside && g_system->getMillis() >= nextTime) {
			const int step = part == kPartLineBack || part == kPartLineForward ? bar.line : bar.page;
			const int value = bar.value;
			scroll(vertical, bar.value + (part == kPartLineBack || part == kPartPageBack ? -step : step));
			if (bar.value != value)
				redraw();
			nextTime += vertical ? kVWWStepTimeVertical : kVWWStepTimeHorizontal;
		}

		more = waitForEvent(event);
		if (event.type != Common::EVENT_INVALID)
			mouse = event.mouse;
	}

	_pressedPart = kPartNone;
	updateLimits();
}

// The window scrolls when the thumb is released (0x14402)
void VideoWorksWindow::trackThumb(bool vertical, const Common::Point &pos) {
	const ScrollBar &bar = _bars[vertical];
	const int start = getThumbPos(vertical, bar.value);
	const int travel = MAX((vertical ? bar.rect.height() : bar.rect.width()) - 3 * kVWWBarSize, 0);
	Common::Event event;
	bool more = true;
	_pressedVertical = vertical;
	_thumbOutline = start;

	while (more) {
		more = waitForEvent(event);
		if (event.type == Common::EVENT_INVALID)
			continue;
		const int delta = vertical ? event.mouse.y - pos.y : event.mouse.x - pos.x;
		const int thumb = CLIP<int>(start + delta, kVWWBarSize, kVWWBarSize + travel);
		if (thumb != _thumbOutline) {
			_thumbOutline = thumb;
			redraw();
		}
	}

	if (_thumbOutline != start && travel > 0)
		scroll(vertical, ((_thumbOutline - kVWWBarSize) * bar.max + travel / 2) / travel);
	_thumbOutline = -1;
	updateLimits();
}

// Inverts every second pixel of the outline of the window, on the screen
void VideoWorksWindow::drawOutline(const Common::Rect &port, bool growing) {
	Common::Array<Common::Rect> lines;
	const int left = port.left - 1, top = port.top - kVWWTitleHeight, right = port.right, bottom = port.bottom;
	if (growing) {
		lines.push_back(Common::Rect(left, top, right + 1, top + 1));
		lines.push_back(Common::Rect(left, top + 1, left + 1, bottom));
		lines.push_back(Common::Rect(right, top + 1, right + 1, bottom));
		lines.push_back(Common::Rect(left, bottom, right + 1, bottom + 1));
		lines.push_back(Common::Rect(left + 1, port.top - 1, right, port.top));
		// Where the scroll bars will be
		lines.push_back(Common::Rect(right - kVWWBarSize + 1, port.top, right - kVWWBarSize + 2, bottom));
		lines.push_back(Common::Rect(left + 1, bottom - kVWWBarSize + 1, right, bottom - kVWWBarSize + 2));
	} else {
		// The outline goes around the shadow
		lines.push_back(Common::Rect(left, top, right + 1, top + 1));
		lines.push_back(Common::Rect(left, top + 1, left + 1, bottom + 1));
		lines.push_back(Common::Rect(right + 1, top + 1, right + 2, bottom + 2));
		lines.push_back(Common::Rect(left + 1, bottom + 1, right + 1, bottom + 2));
	}

	Graphics::ManagedSurface *screen = _wm->_screen;
	for (Common::Rect line : lines) {
		line.clip(Common::Rect(screen->w, screen->h));
		for (int y = line.top; y < line.bottom; y++) {
			for (int x = line.left; x < line.right; x++) {
				if (!((x + y) & 1))
					continue;
				byte *pixel = (byte *)screen->getBasePtr(x, y);
				for (int i = 0; i < screen->format.bytesPerPixel; i++)
					pixel[i] = ~pixel[i];
			}
		}
	}
	_wm->copyRectToScreen(screen->getPixels(), screen->pitch, 0, 0, screen->w, screen->h);
	g_system->updateScreen();
}

void VideoWorksWindow::trackMove(const Common::Point &pos) {
	const Common::Rect limits(kVWWLimitLeft, kVWWLimitTop, _wm->_screen->w - kVWWLimitMargin, _wm->_screen->h - kVWWLimitMargin);
	Common::Rect port(_port);
	Common::Event event;
	bool more = true;
	g_director->draw();
	drawOutline(port, false);

	while (more) {
		more = waitForEvent(event);
		if (event.type == Common::EVENT_INVALID)
			continue;
		Common::Rect newPort(_port);
		newPort.translate(CLIP<int>(event.mouse.x, limits.left, limits.right - 1) - pos.x,
			CLIP<int>(event.mouse.y, limits.top, limits.bottom - 1) - pos.y);
		if (newPort != port) {
			drawOutline(port, false);
			port = newPort;
			drawOutline(port, false);
		}
	}

	drawOutline(port, false);
	if (port != _port) {
		setPort(port);
		layOut();
	}
}

// 0x14202
void VideoWorksWindow::trackGrow(const Common::Point &pos) {
	const int maxWidth = _wm->_screen->w - kVWWLimitMargin, maxHeight = _wm->_screen->h - kVWWLimitMargin;
	Common::Rect port(_port);
	Common::Event event;
	bool more = true;
	g_director->draw();
	drawOutline(port, true);

	while (more) {
		more = waitForEvent(event);
		if (event.type == Common::EVENT_INVALID)
			continue;
		Common::Rect newPort(_port);
		newPort.setWidth(CLIP<int>(_port.width() + event.mouse.x - pos.x, kVWWLimitLeft, maxWidth));
		newPort.setHeight(CLIP<int>(_port.height() + event.mouse.y - pos.y, kVWWLimitTop, maxHeight));
		if (newPort != port) {
			drawOutline(port, true);
			port = newPort;
			drawOutline(port, true);
		}
	}

	drawOutline(port, true);
	if (port != _port) {
		setPort(port);
		layOut();
		updateLimits();
		updateContent();
	}
}

VideoWorksWindow *Window::getVideoWorksWindow() {
	if (_videoWorksWindow)
		return _videoWorksWindow;

	Common::String infoFormats[3];
	Common::SharedPtr<Archive> archive = g_director->getMainArchive();
	if (archive && archive->hasResource(MKTAG('S', 'T', 'R', '#'), 121)) {
		Common::ScopedPtr<Common::SeekableReadStreamEndian> strings(archive->getResource(MKTAG('S', 'T', 'R', '#'), 121));
		const uint count = strings->readUint16();
		for (uint i = 1; i <= MIN<uint>(count, 5); i++) {
			const Common::String s = strings->readPascalString();
			if (i >= 3)
				infoFormats[i - 3] = s;
		}
	}
	_videoWorksWindow = new VideoWorksWindow(_wm->getNextId(), _wm, _window, infoFormats);
	_wm->addWindowInitialized(_videoWorksWindow);
	return _videoWorksWindow;
}

} // End of namespace Director
