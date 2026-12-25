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

#include "common/timer.h"
#include "common/system.h"

#include "graphics/primitives.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macmenu.h"
#include "graphics/macgui/macbutton.h"
#include "graphics/macgui/macwidget.h"
#include "graphics/macgui/macwindow.h"

namespace Graphics {

MacButton::MacButton(MacButtonType buttonType, TextAlign textAlignment, MacWidget *parent, int x, int y, int w, int h, MacWindowManager *wm, const Common::U32String &s, const MacFont *macFont, int fgcolor, int bgcolor) :
	MacText(parent, x, y, w, h, wm, s, macFont, fgcolor, bgcolor, w, textAlignment), _pd(Graphics::MacPlotData(_composeSurface, nullptr, &_wm->getPatterns(), 1, 0, 0, {1, 1}, bgcolor, true)) {

	_buttonType = buttonType;
	init();
}

void MacButton::init() {
	_invertInner = false;
	_invertOnDestination = false;
	_checkBoxType = 0;
	_checkBoxAccess = 0;

	switch (_buttonType) {
	case kCheckBox:
		_dims.right += 16;
		break;
	case kRound:
		_dims.right += 4;
		_dims.bottom += 4;
		break;
	case kRadio:
		_dims.right += 16;
		break;
	}

	_composeSurface->create(_dims.width(), _dims.height(), _wm->_pixelformat);
	_composeSurface->clear(_bgcolor);
}

void MacButton::setActive(bool active) {
	if (active == _active)
		return;

	MacWidget::setActive(active);
	if (_composeSurface)
		_contentIsDirty = true;
}

// whether to use getDrawPrimitives or getDrawInvertPrimitives to draw invert pixel, maybe depends on the pattle we are using
void MacButton::invertOuter() {
	Common::Rect r(_dims.width() - 1, _dims.height() - 1);
	const Common::Point box = getBoxOffset();
	const int last = getBoxSize() - 2;

	Primitives &primitives = _wm->getDrawPrimitives();

	switch (_buttonType) {
	case kCheckBox: {
		Common::Rect c = Common::Rect(box.x + 1, box.y + 1, box.x + last, box.y + last);
		primitives.drawRect1(c, _wm->_colorWhite, &_pd);
		break;
	}
	case kRound:
		if (!_invertOnDestination)
			primitives.drawRoundRect1(r, 4, _wm->_colorWhite, true, &_pd);
		break;
	case kRadio:
		invertOval(Common::Rect(box.x + 1, box.y + 1, box.x + 11, box.y + 11), false);
		break;
	}
}

void MacButton::invertPressed(ManagedSurface *dst, const Common::Rect &area, const Common::Point &pos) {
	if (!_active || _buttonType != kRound || !_invertOnDestination)
		return;

	Common::Rect clip(_dims.width(), _dims.height());
	clip.translate(pos.x, pos.y);
	clip.clip(area);
	clip.clip(dst->getBounds());
	if (clip.isEmpty())
		return;

	const uint32 mark = _wm->_pixelformat.bytesPerPixel == 1 ? 0xff : _wm->_pixelformat.RGBToColor(0xff, 0xff, 0xff);
	ManagedSurface shape(_dims.width(), _dims.height(), _wm->_pixelformat);
	shape.clear(0);
	MacPlotData pd(&shape, nullptr, &_wm->getPatterns(), 1, 0, 0, {1, 1}, 0);
	_wm->getDrawPrimitives().drawRoundRect1(Common::Rect(_dims.width() - 1, _dims.height() - 1), 4, mark, true, &pd);

	// Keep the alpha of the destination
	const uint32 flip = dst->format.bytesPerPixel == 1 ? 0xff : dst->format.ARGBToColor(0, 0xff, 0xff, 0xff);
	for (int y = clip.top; y < clip.bottom; y++)
		for (int x = clip.left; x < clip.right; x++)
			if (shape.getPixel(x - pos.x, y - pos.y))
				dst->setPixel(x, y, dst->getPixel(x, y) ^ flip);
}

void MacButton::setCheckBoxType(int type) {
	if (_checkBoxType == type)
		return;
	// A button that is already checked keeps its mark until it is drawn again
	_checkBoxType = type;
}

void MacButton::invertInner() {
	const Common::Point box = getBoxOffset();
	// The last column and row inside the frame of the box
	const int last = getBoxSize() - 2;
	Common::Rect checkbox;

	Primitives &primitives = _wm->getDrawPrimitives();

	switch (_buttonType) {
	case kCheckBox:
		switch (_checkBoxType) {
		case kCBNormal:
			primitives.drawLine(box.x + 1, box.y + 1, box.x + last, box.y + last, _wm->_colorWhite, &_pd);
			primitives.drawLine(box.x + 1, box.y + last, box.x + last, box.y + 1, _wm->_colorWhite, &_pd);
			// Where the lines cross, the second one has undone the first
			if (getBoxSize() & 1)
				primitives.drawPoint(box.x + getBoxSize() / 2, box.y + getBoxSize() / 2, _wm->_colorWhite, &_pd);
			break;
		case kCBInsetBlack:
			checkbox = Common::Rect(box.x + 2, box.y + 2, box.x + last - 1, box.y + last - 1);
			primitives.drawFilledRect1(checkbox, _wm->_colorWhite, &_pd);
			break;
		case kCBFilledBlack:
			checkbox = Common::Rect(box.x + 1, box.y + 1, box.x + last, box.y + last);
			primitives.drawFilledRect1(checkbox, _wm->_colorWhite, &_pd);
			break;
		}
		break;
	case kRound:
		break;
	case kRadio:
		invertOval(Common::Rect(box.x + 3, box.y + 3, box.x + 9, box.y + 9), true);
		break;
	}
}

void MacButton::invertOval(const Common::Rect &r, bool filled) {
	// Drawing an oval may touch a pixel twice, so don't invert while drawing
	const bool clut8 = _wm->_pixelformat.bytesPerPixel == 1;
	const uint32 mark = clut8 ? 0xff : _wm->_pixelformat.RGBToColor(0xff, 0xff, 0xff);
	const uint32 flip = clut8 ? 0xff : _wm->_pixelformat.ARGBToColor(0, 0xff, 0xff, 0xff);
	ManagedSurface shape(_composeSurface->w, _composeSurface->h, _wm->_pixelformat);
	shape.clear(0);
	MacPlotData pd(&shape, nullptr, &_wm->getPatterns(), 1, 0, 0, {1, 1}, 0);
	drawOval(r, filled, mark, pd);

	Common::Rect area(r);
	area.clip(_composeSurface->getBounds());
	for (int y = area.top; y < area.bottom; y++)
		for (int x = area.left; x < area.right; x++)
			if (shape.getPixel(x, y))
				_composeSurface->setPixel(x, y, _composeSurface->getPixel(x, y) ^ flip);
}

void MacButton::setHilite(bool hilite) {
	if (hilite == _invertInner)
		return;
	_invertInner = hilite;
	_contentIsDirty = true;
}

bool MacButton::draw(bool forceRedraw) {
	if (!_contentIsDirty && !forceRedraw)
		return false;

	MacText::draw();
	Common::Rect r(_dims.width() - 1, _dims.height() - 1);
	const Common::Point box = getBoxOffset();
	Graphics::MacPlotData pd(_composeSurface, nullptr, &_wm->getPatterns(), 1, 0, 0, {1, 1}, 0);

	Primitives &primitives = _wm->getDrawPrimitives();

	switch (_buttonType) {
	case kCheckBox: {
		Common::Rect c = Common::Rect(box.x, box.y, box.x + getBoxSize() - 1, box.y + getBoxSize() - 1);
		primitives.drawRect1(c, _wm->_colorBlack, &pd);
		break;
	}
	case kRound:
		drawRoundFrame(r, pd);
		break;
	case kRadio:
		drawOval(Common::Rect(box.x, box.y, box.x + 12, box.y + 12), false, _wm->_colorBlack, pd);
		break;
	}

	if (_active)
		invertOuter();
	if (_invertInner)
		invertInner();

	return true;
}

void MacButton::drawRoundFrame(const Common::Rect &r, MacPlotData &pd) {
	_wm->getDrawPrimitives().drawRoundRect1(r, 4, _wm->_colorBlack, false, &pd);
}

void MacButton::drawOval(const Common::Rect &r, bool filled, uint32 color, MacPlotData &pd) {
	_wm->getDrawPrimitives().drawEllipse(r.left, r.top, r.right - 1, r.bottom - 1, color, filled, &pd);
}

bool MacButton::draw(ManagedSurface *g, bool forceRedraw) {
	if (!MacButton::draw(forceRedraw))
		return false;

	g->transBlitFrom(*_composeSurface, _composeSurface->getBounds(), Common::Point(_dims.left, _dims.top), _wm->_colorGreen2);

	return true;
}

bool MacButton::processEvent(Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		if (_wm->_mouseDown) {
			if (_wm->_mode & kWMModeButtonDialogStyle)
				return true;
			else if (!_wm->_hilitingWidget)
				return true;
			// hovered widget in macwindow will help us set the button status to non-active.
			// so we only care about setting active here is ok.

			setActive(true);
		}
		break;
	case Common::EVENT_LBUTTONDOWN:
		setActive(true);
		_wm->_hilitingWidget = true;
		break;
	case Common::EVENT_LBUTTONUP:
		setActive(false);

		switch (_checkBoxAccess) {
		case 0:
			_invertInner = !_invertInner;
			break;
		case 1:
			_invertInner = true;
			break;
		case 2:
			// no op, type 2 will prevent user from setting checkboxes
			break;
		default:
			warning("MacButton::processEvent can not handle checkBoxAccess with type %d", _checkBoxAccess);
			break;
		}

		_wm->_hilitingWidget = false;
		break;
	default:
		warning("MacButton:: processEvent: Event not handled");
	}
	return false;
}

// we won't have the text with _border and _gutter in macbutton now.
// so for the override of calculateOffset, we are passing the border and gutter which depends on buttonType
// maybe we can cache this for optimization
Common::Point MacButton::calculateOffset() {
	int x = 0, y = 0;
	switch (_buttonType) {
	case kCheckBox:
		x = 16;
		break;
	case kRound:
		x = 2;
		y = 2;
		break;
	case kRadio:
		x = 16;
		break;
	}
	return Common::Point(x, y);
}

} // End of namespace Graphics
