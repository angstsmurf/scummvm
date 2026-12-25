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

#include "graphics/font.h"
#include "graphics/primitives.h"
#include "common/events.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/macwindow.h"
#include "graphics/macgui/macwidget.h"
#include "image/bmp.h"

namespace Graphics {

BaseMacWindow::BaseMacWindow(int id, bool editable, MacWindowManager *wm) :
	MacWidget(nullptr, 0, 0, 0, 0, wm, true), _id(id), _editable(editable) {
	_callback = 0;
	_dataPtr = 0;

	_contentIsDirty = true;

	_type = kWindowUnknown;

	_visible = true;

	_draggable = true;
}

void BaseMacWindow::setVisible(bool visible, bool silent) { _visible = visible; _wm->setFullRefresh(true); }

bool BaseMacWindow::isVisible() { return _visible; }

MacWindow::MacWindow(int id, bool scrollable, bool resizable, bool editable, MacWindowManager *wm) :
		BaseMacWindow(id, editable, wm), _scrollable(scrollable), _resizable(resizable) {
	_borderIsDirty = true;
	_borderIsEmpty = false;

	_pattern = 0;
	_hasPattern = false;

	_highlightedPart = kBorderNone;

	_beingDragged = false;
	_beingResized = false;

	_draggedX = _draggedY = 0;

	_type = kWindowWindow;

	_closeable = false;
	_isTitleVisible = true;

	_borderType = -1;
	_borderWidth = kBorderWidth;

	_macBorder.setWindow(this);
	_macBorder.setWindowManager(wm);

	_hasScrollBar = false;

	_mode = 0;
}

MacWindow::MacWindow(const MacWindow &source) :
	BaseMacWindow(source),

	_borderIsDirty(source._borderIsDirty),
	_borderIsEmpty(source._borderIsEmpty),
	_innerDims(source._innerDims),
	_dirtyRects(source._dirtyRects),
	_hasScrollBar(source._hasScrollBar),
	_shape(source._shape),
	_shapeW(source._shapeW),
	_shapeH(source._shapeH),
	_mode(source._mode),

	_macBorder(source._macBorder),
	_pattern(source._pattern),
	_hasPattern(source._hasPattern),
	_scrollable(source._scrollable),
	_resizable(source._resizable),
	_closeable(source._closeable),
	_hasGrowBox(source._hasGrowBox),
	_growBoxDrawn(source._growBoxDrawn),
	_zoomable(source._zoomable),
	_isTitleVisible(source._isTitleVisible),
	_borderWidth(source._borderWidth),

	_beingDragged(source._beingDragged),
	_beingResized(source._beingResized),
	_draggedX(source._draggedX),
	_draggedY(source._draggedY),
	_highlightedPart(source._highlightedPart),

	_title(source._title),
	_shadowedTitle(source._shadowedTitle),
	_borderType(source._borderType) {

	// The copy constructor of ManagedSurface is deprecated
	// Need to use copyFrom
	_borderSurface.copyFrom(source._borderSurface);

}

void MacWindow::disableBorder() {
	_macBorder.disableBorder();
}

const Font *MacWindow::getTitleFont() {
	return _wm->_fontMan->getFont(Graphics::MacFont(kMacFontSystem, 12));
}

void MacWindow::setActive(bool active) {
	bool changed = (active != _active);

	MacWidget::setActive(active);

	_borderIsDirty = true;

	if (changed) {
		WindowClick click = active ? kBorderActivate : kBorderDeactivate;
		Common::Event event;
		if (_callback)
			_callback(click, event, _dataPtr);
	}
}

bool MacWindow::isActive() const { return _active; }

void MacWindow::resize(int w, int h) {
	w = MAX(w, (int)kWindowMinWidth);
	h = MAX(h, (int)kWindowMinHeight);
	if (_dims.width() == w && _dims.height() == h &&
			_composeSurface->w == _innerDims.width() && _composeSurface->h == _innerDims.height())
		return;

	_dims.setWidth(w);
	_dims.setHeight(h);
	updateInnerDims();

	rebuildSurface();
}

void MacWindow::resizeInner(int w, int h) {
	if (_composeSurface->w == w && _composeSurface->h == h)
		return;

	_innerDims.setWidth(w);
	_innerDims.setHeight(h);
	updateOuterDims();

	rebuildSurface();
}

void MacWindow::rebuildSurface() {
	_composeSurface->free();
	_composeSurface->create(_innerDims.width(), _innerDims.height(), _wm->_pixelformat);

	if (_hasPattern)
		drawPattern();

	_borderSurface.free();
	_borderSurface.create(_dims.width(), _dims.height(), _wm->_pixelformat);

	_contentIsDirty = true;
	_borderIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::move(int x, int y) {
	if (_dims.left == x && _dims.top == y)
		return;

	_dims.moveTo(x, y);
	updateInnerDims();

	_contentIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::setDimensions(const Common::Rect &r) {
	resize(r.width(), r.height());
	_dims.moveTo(r.left, r.top);
	updateInnerDims();

	_contentIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::setInnerDimensions(const Common::Rect &r) {
	resizeInner(r.width(), r.height());
	_innerDims.moveTo(r.left, r.top);
	updateOuterDims();

	_contentIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::setBackgroundPattern(int pattern) {
	_pattern = pattern;
	_hasPattern = true;
	drawPattern();
	_contentIsDirty = true;
}

bool MacWindow::draw(bool forceRedraw) {
	if (!_borderIsDirty && !_contentIsDirty && !forceRedraw)
		return false;

	if (_borderIsDirty || forceRedraw) {
		drawBorder();
		_borderIsEmpty = isSurfaceAllColor(_borderSurface, getBorderTransColor());
	}

	_contentIsDirty = false;

	return true;
}

Common::Rect blitChangedPixels(ManagedSurface *dst, const Surface &src, const Common::Point &destPos) {
	Common::Rect changed;
	Common::Rect area(destPos.x, destPos.y, destPos.x + src.w, destPos.y + src.h);
	area.clip(Common::Rect(dst->w, dst->h));
	if (area.isEmpty())
		return changed;

	const int bpp = dst->format.bytesPerPixel;
	const int width = area.width();
	const int srcX = area.left - destPos.x;

	for (int y = area.top; y < area.bottom; y++) {
		const byte *in = (const byte *)src.getBasePtr(srcX, y - destPos.y);
		byte *out = (byte *)dst->getBasePtr(area.left, y);
		if (memcmp(in, out, width * bpp) == 0)
			continue;

		int left = 0;
		while (memcmp(in + left * bpp, out + left * bpp, bpp) == 0)
			left++;
		int right = width;
		while (memcmp(in + (right - 1) * bpp, out + (right - 1) * bpp, bpp) == 0)
			right--;

		memcpy(out + left * bpp, in + left * bpp, (right - left) * bpp);

		Common::Rect row(area.left + left, y, area.left + right, y + 1);
		if (changed.isEmpty())
			changed = row;
		else
			changed.extend(row);
	}

	if (!changed.isEmpty())
		dst->addDirtyRect(changed);

	return changed;
}

Common::Rect MacWindow::blitChangedContent(ManagedSurface *g) {
	Common::Rect content(_innerDims.width(), _innerDims.height());
	content.clip(Common::Rect(_composeSurface->w, _composeSurface->h));
	const Surface src = _composeSurface->rawSurface().getSubArea(content);
	return blitChangedPixels(g, src, Common::Point(_innerDims.left, _innerDims.top));
}

uint32 MacWindow::getBorderTransColor() const {
	return _wm->_pixelformat.isCLUT8() ? _wm->_colorGreen : 0;
}

bool MacWindow::isSurfaceAllColor(const ManagedSurface &surface, uint32 color) {
	for (int y = 0; y < surface.h; y++) {
		for (int x = 0; x < surface.w; x++) {
			if (surface.getPixel(x, y) != color)
				return false;
		}
	}
	return true;
}

bool MacWindow::draw(ManagedSurface *g, bool forceRedraw) {
	bool borderWasDirty = _borderIsDirty;

	if (!draw(forceRedraw))
		return false;

	// Without a border on top, g holds exactly the content drawn last time
	// unless something covered it, so copying the pixels that differ is
	// enough. Games like Safecracker update the stage every few ms while
	// only a small part of it changes. A shaped window blanks pixels in g
	// that still differ from the content, so it always copies everything.
	if (!forceRedraw && !borderWasDirty && _borderIsEmpty && !hasShape() && g->format == _composeSurface->format) {
		_lastDrawnArea = blitChangedContent(g);
		return true;
	}

	_lastDrawnArea = _dims;

	g->blitFrom(*_composeSurface, Common::Rect(0, 0, _composeSurface->w, _composeSurface->h), Common::Point(_innerDims.left, _innerDims.top));

	if (hasShape()) {
		// Outside its shape the window is see-through; with nothing
		// behind it, show black
		Common::Rect content(_innerDims);
		content.clip(Common::Rect(g->w, g->h));
		for (int y = content.top; y < content.bottom; y++) {
			for (int x = content.left; x < content.right; x++) {
				if (!isInShape(x - _innerDims.left, y - _innerDims.top))
					g->setPixel(x, y, _wm->_colorBlack);
			}
		}
	}

	// A fully transparent border (e.g. the borderless Director stage) draws nothing
	if (!_borderIsEmpty)
		g->transBlitFrom(_borderSurface, Common::Rect(0, 0, _borderSurface.w, _borderSurface.h), Common::Point(_dims.left, _dims.top), getBorderTransColor());

	if (_hasGrowBox && _growBoxDrawn)
		drawGrowBox(g);

	return true;
}

Common::Rect MacWindow::getGrowBoxRect() const {
	// A scroll bar's width, without the line it shares with the frame
	const int size = 15;
	Common::Rect box(_innerDims.right - size, _innerDims.bottom - size, _innerDims.right, _innerDims.bottom);
	box.clip(_innerDims);
	return box;
}

void MacWindow::drawGrowBox(ManagedSurface *g) {
	const Common::Rect box = getGrowBoxRect();
	if (box.width() < 15 || box.height() < 15)
		return;

	g->fillRect(box, _wm->_colorWhite);
	g->hLine(box.left, box.top, box.right - 1, _wm->_colorBlack);
	g->vLine(box.left, box.top, box.bottom - 1, _wm->_colorBlack);

	// An inactive window has an empty box
	if (!_active)
		return;

	// A small square on top of a larger one
	Common::Rect large(box.left + 5, box.top + 5, box.left + 14, box.top + 14);
	Common::Rect small(box.left + 3, box.top + 3, box.left + 10, box.top + 10);
	g->frameRect(large, _wm->_colorBlack);
	g->fillRect(small, _wm->_colorWhite);
	g->frameRect(small, _wm->_colorBlack);
}

void MacWindow::setShape(const Common::Array<byte> &shape, int w, int h) {
	_shape = shape;
	_shapeW = w;
	_shapeH = h;
	if (_shape.size() < (uint)(w * h))
		_shape.resize(w * h, 0);
	_contentIsDirty = true;
	if (_wm)
		_wm->setFullRefresh(true);
}

bool MacWindow::isInShape(int x, int y) const {
	if (!hasShape())
		return true;
	if (x < 0 || y < 0 || x >= _shapeW || y >= _shapeH)
		return false;
	return _shape[y * _shapeW + x] != 0;
}

void MacWindow::blit(ManagedSurface *g, Common::Rect &dest) {
	// Only the inner surface is blitted here
	uint32 transcolor = _wm->_pixelformat.isCLUT8() ? _wm->_colorGreen2 : 0;

	g->transBlitFrom(*_composeSurface, _composeSurface->getBounds(), dest, transcolor);
}

uint32 MacWindow::getBorderFlags() const {
	uint32 flags = 0;
	if (_active)
		flags |= kWindowBorderActive;
	if (!_title.empty() && _borderType != 0x01 && _borderType != 0x02 && _borderType != 0x03 && _borderType != 0x0a && _borderType != 0x0b)
		flags |= kWindowBorderTitle;
	if (_hasScrollBar)
		flags |= kWindowBorderScrollbar;
	return flags;
}

void MacWindow::center(bool toCenter) {
	if (!_wm)
		return;

	Common::Rect screen = _wm->getScreenBounds();

	uint32 flags = getBorderFlags();
	if (toCenter) {
		move((screen.width() - _dims.width()) / 2, (screen.height() - _dims.height()) / 2);
	} else if (_macBorder.hasBorder(flags) && _macBorder.hasOffsets()) {
		move(_macBorder.getOffset().left, _macBorder.getOffset().top);
	} else {
		move(0, 0);
	}
}

void MacWindow::updateInnerDims() {
	if (_dims.isEmpty())
		return;

	uint32 flags = getBorderFlags();

	if (_macBorder.hasBorder(flags) && _macBorder.hasOffsets()) {
		_innerDims = Common::Rect(
			_dims.left + _macBorder.getOffset().left,
			_dims.top + _macBorder.getOffset().top,
			_dims.right - _macBorder.getOffset().right,
			_dims.bottom - _macBorder.getOffset().bottom);
	} else {
		_innerDims = _dims;
		_innerDims.grow(-kBorderWidth);
	}
	// Prevent negative dimensions
	_innerDims.right = MAX(_innerDims.left, _innerDims.right);
	_innerDims.bottom = MAX(_innerDims.top, _innerDims.bottom);
}

void MacWindow::updateOuterDims() {
	if (_innerDims.isEmpty())
		return;

	uint32 flags = getBorderFlags();

	if (_macBorder.hasBorder(flags) && _macBorder.hasOffsets()) {
		_dims = Common::Rect(
			_innerDims.left - _macBorder.getOffset().left,
			_innerDims.top - _macBorder.getOffset().top,
			_innerDims.right + _macBorder.getOffset().right,
			_innerDims.bottom + _macBorder.getOffset().bottom);
	} else {
		_dims = _innerDims;
		_dims.grow(kBorderWidth);
	}
}

void MacWindow::drawBorder() {
	resizeBorderSurface();

	_borderIsDirty = false;

	ManagedSurface *g = &_borderSurface;

	uint32 flags = getBorderFlags();

	if (_macBorder.hasBorder(flags)) {
		drawBorderFromSurface(g, flags);
	} else {
		warning("MacWindow: No Border Loaded");
		setBorderType(0xff);
		return;
	}

	if (_highlightedPart == kBorderScrollUp || _highlightedPart == kBorderScrollDown) {
		_macBorder.drawScrollBar(g);

		_highlightedPart = kBorderNone;

		setHighlight(kBorderNone);
	}
}

void MacWindow::drawBorderFromSurface(ManagedSurface *g, uint32 flags) {
	if (_wm->_pixelformat.isCLUT8()) {
		g->clear(_wm->_colorGreen);
	}

	_macBorder.blitBorderInto(*g, flags);
}

void MacWindow::setTitle(const Common::String &title) {
	if (!_isTitleVisible) {
		// Title hidden right now, so don't propagate the change but just cache it up for later
		_shadowedTitle = title;
		return;
	}

	_title = title;
	_borderIsDirty = true;
	_macBorder.setTitle(title, _borderSurface.w);
}

void MacWindow::setTitleVisible(bool visible) {
	if (_isTitleVisible && !visible) {
		_shadowedTitle = _title;
		setTitle("");
		_isTitleVisible = visible;
	} else if (!_isTitleVisible && visible) {
		_title = _shadowedTitle;
		_isTitleVisible = visible;
		setTitle(_title);
	}
}

bool MacWindow::isTitleVisible() {
	return _isTitleVisible;
}

void MacWindow::drawPattern() {
	const byte *pat = _wm->getPatterns()[_pattern - 1];
	for (int y = 0; y < _composeSurface->h; y++) {
		for (int x = 0; x < _composeSurface->w; x++) {
			if (pat[y % 8] & (1 << (7 - (x % 8))))
				_composeSurface->setPixel(x, y, _wm->_colorBlack);
			else
				_composeSurface->setPixel(x, y, _wm->_colorWhite);
		}
	}
}

void MacWindow::setHighlight(WindowClick highlightedPart) {
	if (_highlightedPart == highlightedPart)
		return;

	_highlightedPart = highlightedPart;
	_borderIsDirty = true;
}

void MacWindow::setScroll(float scrollPos, float scrollSize) {
	_macBorder.setScroll(scrollPos, scrollSize);
	_borderIsDirty = true;
}

void MacWindow::loadBorder(Common::SeekableReadStream &file, uint32 flags, int lo, int ro, int to, int bo) {
	_macBorder.loadBorder(file, flags, lo, ro, to, bo);
}

void MacWindow::loadBorder(Common::SeekableReadStream &file, uint32 flags, const BorderOffsets &offsets) {
	_macBorder.loadBorder(file, flags, offsets);
}

void MacWindow::setBorder(Graphics::ManagedSurface *surface, uint32 flags, const BorderOffsets &offsets) {
	_macBorder.setBorder(surface, flags, offsets);
}

void MacWindow::resizeBorderSurface() {
	updateOuterDims();

	if (_borderSurface.w != _dims.width() || _borderSurface.h != _dims.height()) {
		_borderSurface.free();
		_borderSurface.create(_dims.width(), _dims.height(), _wm->_pixelformat);
	}
}

void MacWindow::setCloseable(bool closeable) {
	_closeable = closeable;
}

void MacWindow::setGrowBox(bool enabled, bool drawn) {
	if (_hasGrowBox == enabled && _growBoxDrawn == drawn)
		return;

	_hasGrowBox = enabled;
	_growBoxDrawn = drawn;
	_contentIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::drawBox(ManagedSurface *g, int x, int y, int w, int h) {
	Common::Rect r(x, y, x + w + 1, y + h + 1);

	g->fillRect(r, _wm->_colorWhite);
	g->frameRect(r, _wm->_colorBlack);
}

void MacWindow::fillRect(ManagedSurface *g, int x, int y, int w, int h, int color) {
	Common::Rect r(x, y, x + w, y + h);

	g->fillRect(r, color);
}

WindowClick MacWindow::isInBorder(int x, int y) const {
	if (_hasGrowBox && getGrowBoxRect().contains(x, y))
		return kBorderResizeButton;

	if (_innerDims.contains(x, y))
		return kBorderInner;

	if (isInCloseButton(x, y))
		return kBorderCloseButton;

	if (_zoomable && isInZoomButton(x, y))
		return kBorderMaximizeButton;

	if (_resizable)
		if (isInResizeButton(x, y))
			return kBorderResizeButton;

	if (_scrollable)
	 	return isInScroll(x, y);

	return kBorderBorder;
}

bool MacWindow::isInCloseButton(int x, int y) const {
	int bLeft = kBorderWidth;
	int bTop = kBorderWidth;
	if (_macBorder.hasOffsets()) {
		bLeft = _macBorder.getOffset().left;
		bTop = _macBorder.getOffset().top;
	}
	if (_macBorder.getOffset().closeButtonTop > -1 && _macBorder.getOffset().closeButtonLeft > -1 &&
		_macBorder.getOffset().closeButtonWidth > 0) {
		int closeButtonTop = _macBorder.getOffset().closeButtonTop;
		int closeButtonLeft = _macBorder.getOffset().closeButtonLeft;
		int closeWidth = _macBorder.getOffset().closeButtonWidth;
		return (x >= _innerDims.left + closeButtonLeft && x < _innerDims.left + closeButtonLeft + closeWidth && y >= _innerDims.top - closeButtonTop && y < _innerDims.top - closeButtonTop + closeWidth);
	}
	return (x >= _innerDims.left - bLeft && x < _innerDims.left && y >= _innerDims.top - bTop && y < _innerDims.top);
}

bool MacWindow::isInZoomButton(int x, int y) const {
	// The zoom box mirrors the close box at the other end of the title bar
	const BorderOffsets &offsets = _macBorder.getOffset();
	if (offsets.closeButtonTop < 0 || offsets.closeButtonLeft < 0 || offsets.closeButtonWidth <= 0)
		return false;

	const int right = _innerDims.right - offsets.closeButtonLeft;
	const int top = _innerDims.top - offsets.closeButtonTop;
	return x >= right - offsets.closeButtonWidth && x < right && y >= top && y < top + offsets.closeButtonWidth;
}

bool MacWindow::isInResizeButton(int x, int y) const {
	int bRight = kBorderWidth;
	int bBottom = kBorderWidth;
	if (_macBorder.hasOffsets()) {
		bRight = _macBorder.getOffset().right;
		bBottom = _macBorder.getOffset().bottom;
	}
	if (_macBorder.getOffset().resizeButtonTop > -1 && _macBorder.getOffset().resizeButtonHeight > 0) {
		int resizeButtonTop = _macBorder.getOffset().resizeButtonTop;
		int resizeHeight = _macBorder.getOffset().resizeButtonHeight;

		if (bBottom != resizeButtonTop) {
			return (x >= _innerDims.right && x < _innerDims.right + bRight && y >= _innerDims.bottom - resizeHeight && y < _innerDims.bottom);
		}
	}
	return (x >= _innerDims.right && x < _innerDims.right + bRight && y >= _innerDims.bottom && y < _innerDims.bottom + bBottom);
}

WindowClick MacWindow::isInScroll(int x, int y) const {
	int bTop = kBorderWidth;
	int bRight = kBorderWidth;
	int bBottom = kBorderWidth;
	if (_macBorder.hasOffsets()) {
		bTop = _macBorder.getOffset().top;
		bRight = _macBorder.getOffset().right;
		bBottom = _macBorder.getOffset().bottom;
	}

	if (x >= _innerDims.right && x < _innerDims.right + bRight) {
		if (y < _innerDims.top - bTop)
			return kBorderBorder;

		if (y >= _innerDims.bottom + bBottom)
			return kBorderBorder;

		if (y >= _innerDims.top + _innerDims.height() / 2)
			return kBorderScrollDown;

		return kBorderScrollUp;
	}

	if (y >= _innerDims.bottom && y < _innerDims.bottom + bBottom) {
		if (x < _innerDims.left - bTop)
			return kBorderBorder;

		if (x >= _innerDims.right + bRight)
			return kBorderBorder;

		if (x >= _innerDims.left + _innerDims.width() / 2)
			return kBorderScrollRight;

		return kBorderScrollLeft;
	}

	return kBorderBorder;
}

bool MacWindow::processEvent(Common::Event &event) {
	WindowClick click = isInBorder(event.mouse.x, event.mouse.y);

	bool result = false;

	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		if (_wm->_mouseDown && _wm->_hoveredWidget && !_wm->_hoveredWidget->isTrackingClick() && !_wm->_hoveredWidget->isTrackingScrollBar() && !_wm->_hoveredWidget->_dims.contains(event.mouse.x - _innerDims.left, event.mouse.y - _innerDims.top)) {
			_wm->_hoveredWidget->setActive(false);
			// since we de-active the hoveredWidget, so we need to check whether it's the activeWidget of wm
			if (_wm->getActiveWidget() == _wm->_hoveredWidget)
				_wm->setActiveWidget(nullptr);
			_wm->_hoveredWidget = nullptr;
		}

		if (_beingDragged && _draggable) {
			_dims.translate(event.mouse.x - _draggedX, event.mouse.y - _draggedY);
			updateInnerDims();

			_draggedX = event.mouse.x;
			_draggedY = event.mouse.y;

			_wm->setFullRefresh(true);
		}

		if (_beingResized) {
			int minWidth = _borderWidth * 4;
			int minHeight = minWidth;

			uint32 flags = getBorderFlags();
			if (_macBorder.hasBorder(flags) && _macBorder.hasOffsets()) {
				minWidth = MAX(minWidth, _macBorder.getMinWidth(flags));
				minHeight = MAX(minHeight, _macBorder.getMinHeight(flags));
			}

			resize(MAX(minWidth, _dims.width()  + event.mouse.x - _draggedX),
				   MAX(minHeight, _dims.height() + event.mouse.y - _draggedY));

			setTitle(_title);

			_draggedX = event.mouse.x;
			_draggedY = event.mouse.y;

			_wm->setFullRefresh(true);

			// The callback may change the event, which is still needed below
			Common::Event resizeEvent(event);
			if (_callback)
				(*_callback)(kBorderResizeButton, resizeEvent, _dataPtr);
		}
		break;
	case Common::EVENT_LBUTTONDOWN:
		setHighlight(click);

		if (click == kBorderBorder) {
			_beingDragged = true;

			_draggedX = event.mouse.x;
			_draggedY = event.mouse.y;
		}

		if (click == kBorderResizeButton) {
			_beingResized = true;

			_draggedX = event.mouse.x;
			_draggedY = event.mouse.y;
		}

		if (click == kBorderCloseButton && _closeable) {
			_wm->removeWindow(this);
		}

		break;
	case Common::EVENT_LBUTTONUP:
		if (_beingDragged || _beingResized) {
			WindowClick click1 = _beingDragged ? kBorderDragged : kBorderResized;
			Common::Event releaseEvent(event);
			if (_callback)
				_callback(click1, releaseEvent, _dataPtr);
		}

		// The zoom box only works when the button went down in it, too
		if (click == kBorderMaximizeButton && _highlightedPart != kBorderMaximizeButton)
			click = kBorderBorder;

		_beingDragged = false;
		_beingResized = false;

		setHighlight(kBorderNone);
		break;

	case Common::EVENT_KEYDOWN:
		if (_callback)
			result = _callback(kBorderNone, event, _dataPtr);

		if (!_editable && !(_wm->getActiveWidget() && _wm->getActiveWidget()->isEditable()))
			return result;

		if (_wm->getActiveWidget()) {
			if (_callback) {
				return result && _wm->getActiveWidget()->processEvent(event);
			} else {
				return _wm->getActiveWidget()->processEvent(event);
			}
		}

		return result;

	case Common::EVENT_WHEELUP:
	case Common::EVENT_WHEELDOWN: {
		// Widgets are only looked up for the other mouse events
		Common::Event moveEvent(event);
		moveEvent.type = Common::EVENT_MOUSEMOVE;
		MacWidget *hovered = findEventHandler(moveEvent, -_dims.left + _innerDims.left, -_dims.top + _innerDims.top);
		event.mouse.x -= _dims.left;
		event.mouse.y -= _dims.top;

		if (_callback)
			result = _callback(kBorderNone, event, _dataPtr);

		if (hovered && hovered != this && !hovered->wheelNeedsFocus())
			return hovered->processEvent(event) || result;
		if (_wm->getActiveWidget() && _wm->getActiveWidget()->processEvent(event))
			return true;
		return result;
	}

	default:
		// The callback gets mouse positions relative to the outer rect
		if (Common::isMouseEvent(event)) {
			event.mouse.x -= _dims.left;
			event.mouse.y -= _dims.top;
		}

		if (_callback)
			return _callback(kBorderNone, event, _dataPtr);

		return false;
	}

	MacWidget *w = findEventHandler(event, -_dims.left + _innerDims.left, -_dims.top + _innerDims.top);
	if (event.type == Common::EVENT_MOUSEMOVE || event.type == Common::EVENT_LBUTTONUP) {
		// A widget that tracks a click gets the mouse until the release
		MacWidget *active = _wm->getActiveWidget();
		if (active && active->_parent == this && active->isTrackingClick())
			w = active;
		MacWidget *scrolling = _wm->getScrollingWidget();
		if (scrolling && scrolling->_parent == this && scrolling->isTrackingScrollBar())
			w = scrolling;
	}
	if (w && w != this) {
		_wm->_hoveredWidget = w;

		// Widgets are placed inside the border
		Common::Event widgetEvent(event);
		widgetEvent.mouse.x -= _innerDims.left;
		widgetEvent.mouse.y -= _innerDims.top;

		if (w->processEvent(widgetEvent))
			result = true;
	}

	event.mouse.x -= _dims.left;
	event.mouse.y -= _dims.top;

	if (_callback)
		result = (*_callback)(click, event, _dataPtr) || result;
	return result;
}

void MacWindow::setBorderType(int borderType) {
	_borderType = borderType;
	if (borderType < 0) {
		_macBorder.disableBorder();
	} else {
		_macBorder.setBorderType(borderType);
	}
}

void MacWindow::loadInternalBorder(uint32 flags) {
	_macBorder.loadInternalBorder(flags);
}

void MacWindow::addDirtyRect(const Common::Rect &r) {
	if (!r.isValidRect())
		return;

	Common::Rect bounds = r;
	bounds.clip(Common::Rect(_innerDims.width(), _innerDims.height()));

	if (bounds.width() > 0 && bounds.height() > 0)
		_dirtyRects.push_back(bounds);
}

void MacWindow::markAllDirty() {
	_dirtyRects.clear();
	_dirtyRects.push_back(Common::Rect(_composeSurface->w, _composeSurface->h));
}

void MacWindow::mergeDirtyRects() {
	Common::List<Common::Rect>::iterator rOuter, rInner;

	// Process the dirty rect list to find any rects to merge
	for (rOuter = _dirtyRects.begin(); rOuter != _dirtyRects.end(); ++rOuter) {
		rInner = rOuter;
		while (++rInner != _dirtyRects.end()) {

			if (rOuter->intersects(*rInner)) {
				// These two rectangles overlap, so merge them
				rOuter->extend(*rInner);

				// remove the inner rect from the list
				_dirtyRects.erase(rInner);

				// move back to beginning of list
				rInner = rOuter;
			}
		}
	}
}

Common::Rect MacWindow::getDirtyRectBounds() {
	Common::Rect result;
	if (_dirtyRects.size() == 0)
		return result;
	result = Common::Rect(_dirtyRects.front());
	for (auto &r : _dirtyRects) {
		result.extend(r);
	}
	return result;
}

} // End of namespace Graphics
