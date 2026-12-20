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

#include "common/system.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/managed_surface.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/cursor.h"
#include "director/lingo/xlibs/i/imgtools.h"
#include "director/lingo/xlibs/x/xray.h"
#include "director/util.h"
#include "director/window.h"

/**************************************************
 *
 * USED IN:
 * martian
 *
 **************************************************/

/*
I      mNew
X      mDispose
I      mInitOverlays
I      mFreeOverlays
IS     mLoadHidden, path
I      mUnloadHidden
IIIIII mAddExitRect, index, left, top, right, bottom
II     mClearExitRect, index
I      mClearAllExitRects
II     mSetVerticalOffset, offset
IIII   mDoIt, mouseH, mouseV, mouseDown
I      mWhichSequence
I      mRemoveScanWindow
I      mAudioOn
I      mAudioOff
I      mSecondaryError
 */

namespace Director {

const char *const XRayXObj::xlibName = "XRay";
const XlibFileDesc XRayXObj::fileNames[] = {
	{ "XRAY",	nullptr },
	{ nullptr,		nullptr },
};

// The DLL holds the bitmaps itself
static Common::Path &libraryPath() {
	static Common::Path path;
	return path;
}

static const MethodProto xlibMethods[] = {
	{ "new",	XRayXObj::m_new,	0, 0,	400 },
	{ "dispose",	XRayXObj::m_dispose,	0, 0,	400 },
	{ "initOverlays",	XRayXObj::m_initOverlays,	0, 0,	400 },
	{ "freeOverlays",	XRayXObj::m_freeOverlays,	0, 0,	400 },
	{ "loadHidden",	XRayXObj::m_loadHidden,	1, 1,	400 },
	{ "unloadHidden",	XRayXObj::m_unloadHidden,	0, 0,	400 },
	{ "addExitRect",	XRayXObj::m_addExitRect,	5, 5,	400 },
	{ "clearExitRect",	XRayXObj::m_clearExitRect,	1, 1,	400 },
	{ "clearAllExitRects",	XRayXObj::m_clearAllExitRects,	0, 0,	400 },
	{ "setVerticalOffset",	XRayXObj::m_setVerticalOffset,	1, 1,	400 },
	{ "doIt",	XRayXObj::m_doIt,	3, 3,	400 },
	{ "whichSequence",	XRayXObj::m_whichSequence,	0, 0,	400 },
	{ "removeScanWindow",	XRayXObj::m_removeScanWindow,	0, 0,	400 },
	{ "audioOn",	XRayXObj::m_audioOn,	0, 0,	400 },
	{ "audioOff",	XRayXObj::m_audioOff,	0, 0,	400 },
	{ "secondaryError",	XRayXObj::m_secondaryError,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

XRayXObject::XRayXObject(ObjectType ObjectType) :Object<XRayXObject>("XRay") {
	_objType = ObjectType;
}

void XRayXObj::open(ObjectType type, const Common::Path &path) {
	// Empty when the library is only reopened
	if (!path.empty())
		libraryPath() = path;
	if (type == kXObj) {
		XRayXObject::initMethods(xlibMethods);
		XRayXObject *xobj = new XRayXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void XRayXObj::close(ObjectType type) {
	if (type == kXObj) {
		XRayXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

XOBJSTUBNR(XRayXObj::m_dispose)
XOBJSTUB(XRayXObj::m_audioOn, 1)
XOBJSTUB(XRayXObj::m_audioOff, 1)
XOBJSTUB(XRayXObj::m_secondaryError, 0)

typedef Common::SharedPtr<Graphics::ManagedSurface> SurfacePtr;

// The view of the room
static const int kViewLeft = 6;
static const int kViewWidth = 500;
static const int kViewHeight = 300;

// The scanner window, and the one it opens on a click
static const int kScanWidth = 96;
static const int kScanHeight = 64;
static const int kZoomWidth = 192;
static const int kZoomHeight = 128;

// The original changes the frames every 24 and 30 calls
static const uint32 kScanFrameTime = 150;
static const uint32 kZoomFrameTime = 200;

static XRayXObject *getMe() {
	return static_cast<XRayXObject *>(g_lingo->_state->me.u.obj);
}

// A frame drawn over the window: white where the bitmap is not 0
static void drawOverlay(Graphics::ManagedSurface &dest, const SurfacePtr &overlay) {
	if (!overlay)
		return;
	uint32 white = g_director->_wm->findBestColor(0xff, 0xff, 0xff);
	for (int y = 0; y < MIN(dest.h, overlay->h); y++)
		for (int x = 0; x < MIN(dest.w, overlay->w); x++)
			if (overlay->getPixel(x, y))
				dest.setPixel(x, y, white);
}

static void showStage() {
	g_director->getStage()->setDirty(true);
	g_director->draw();
}

void XRayXObject::hideCursor(bool hide) {
	if (hide == _cursorHidden)
		return;
	_cursorHidden = hide;
	Cursor *cursor = nullptr;
	if (hide) {
		cursor = new Cursor();
		cursor->readBuiltinType(Datum(200));
	}
	g_director->setXObjCursor(cursor);
}

// Puts back what the window covers
void XRayXObject::eraseWindow() {
	if (_window.isEmpty() || !_background)
		return;
	Common::Rect src(_window);
	src.translate(-kViewLeft, -_verticalOffset);
	g_director->getStage()->getSurface()->simpleBlitFrom(*_background, src, Common::Point(_window.left, _window.top));
	_window = Common::Rect();
}

void XRayXObject::drawWindow(const Graphics::ManagedSurface &content, const Common::Point &pos) {
	eraseWindow();
	_window = Common::Rect(pos.x, pos.y, pos.x + content.w, pos.y + content.h);
	_window.clip(Common::Rect(kViewLeft, _verticalOffset, kViewLeft + kViewWidth, _verticalOffset + kViewHeight));
	if (!_window.isEmpty()) {
		Common::Rect src(_window);
		src.translate(-pos.x, -pos.y);
		g_director->getStage()->getSurface()->simpleBlitFrom(content, src, Common::Point(_window.left, _window.top));
	}
	showStage();
}

void XRayXObject::reset() {
	_sequence = 0;
	_lines = 0;
	_window = Common::Rect();
}

void XRayXObject::scan(const Common::Point &mouse) {
	int x = CLIP<int>(mouse.x, kViewLeft, 504);
	int y = CLIP<int>(mouse.y, _verticalOffset, _verticalOffset + 298);
	_scanPos.x = x * 81 / 100 + 2;
	_scanPos.y = (y + 6 - _verticalOffset) * 79 / 100 + 2 + _verticalOffset - 6;
	drawScan();
}

void XRayXObject::drawScan() {
	Graphics::ManagedSurface content(kScanWidth, kScanHeight, _hidden->format);
	content.simpleBlitFrom(*_hidden, Common::Point(kViewLeft - _scanPos.x, _verticalOffset - _scanPos.y));
	drawOverlay(content, _scan[(g_system->getMillis() / kScanFrameTime) % ARRAYSIZE(_scan)]);
	drawWindow(content, _scanPos);
}

void XRayXObject::startZoom(const Common::Point &mouse) {
	int x = CLIP<int>(mouse.x, kViewLeft, 504) * 62 / 100 + 3;
	int y = (CLIP<int>(mouse.y, _verticalOffset, _verticalOffset + 298) + 6 - _verticalOffset) * 57 / 100 + 3 + _verticalOffset - 6;
	if (y > 100)
		y += 2;
	_zoomSource.x = MAX(0, (x - kViewLeft) * 262 / 100);
	_zoomSource.y = MAX(0, (y - _verticalOffset) * 274 / 100);
	_zoomPos.x = CLIP<int>(x, kViewLeft, kViewLeft + kViewWidth - kZoomWidth);
	_zoomPos.y = CLIP<int>(y, _verticalOffset, _verticalOffset + kViewHeight - kZoomHeight);
	_lines = 1;
	_sequence = 1;
}

// The scanned part grows to twice its size and then gets sharp, from the
// bottom up.
void XRayXObject::drawOpening() {
	Graphics::ManagedSurface content(kZoomWidth, kZoomHeight, _hidden->format);
	for (int y = 0; y < kZoomHeight; y++) {
		const bool sharp = y >= kZoomHeight - _lines;
		const Graphics::ManagedSurface &src = sharp ? *_zoomed : *_hidden;
		for (int x = 0; x < kZoomWidth; x++) {
			int sx = sharp ? _zoomSource.x + x : (_zoomSource.x + x) / 2;
			int sy = sharp ? _zoomSource.y + y : (_zoomSource.y + y) / 2;
			if (sx < src.w && sy < src.h)
				content.setPixel(x, y, src.getPixel(sx, sy));
		}
	}
	drawOverlay(content, _enhance[(_lines / 4) % ARRAYSIZE(_enhance)]);
	drawWindow(content, _zoomPos);

	if (_lines > 124)
		_sequence = 2;
	else
		_lines += 4;
}

void XRayXObject::drawZoom(const Common::Point &mouse) {
	int x = CLIP<int>(mouse.x, kViewLeft, 504) * 62 / 100 + 3;
	int y = (CLIP<int>(mouse.y, _verticalOffset, _verticalOffset + 298) + 6 - _verticalOffset) * 57 / 100 + 3 + _verticalOffset - 6;
	if (x > 100)
		x--;
	if (y > 100)
		y++;
	Graphics::ManagedSurface content(kZoomWidth, kZoomHeight, _zoomed->format);
	content.simpleBlitFrom(*_zoomed, Common::Point(-MAX(0, (x - kViewLeft) * 262 / 100), -MAX(0, (y - _verticalOffset) * 274 / 100)));
	drawOverlay(content, _zoom[(g_system->getMillis() / kZoomFrameTime) % ARRAYSIZE(_zoom)]);
	drawWindow(content, Common::Point(x, y));
}

void XRayXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void XRayXObj::m_initOverlays(int nargs) {
	XRayXObject *me = getMe();
	for (int i = 0; i < ARRAYSIZE(me->_scan); i++)
		me->_scan[i] = loadResourceBitmap(libraryPath(), Common::String::format("SCAN%03d", i + 1));
	for (int i = 0; i < ARRAYSIZE(me->_enhance); i++)
		me->_enhance[i] = loadResourceBitmap(libraryPath(), Common::String::format("NHANC%03d", i + 1));
	for (int i = 0; i < ARRAYSIZE(me->_zoom); i++)
		me->_zoom[i] = loadResourceBitmap(libraryPath(), Common::String::format("ZOOMD%03d", i + 1));
	g_lingo->push(Datum(1));
}

void XRayXObj::m_freeOverlays(int nargs) {
	XRayXObject *me = getMe();
	for (auto &it : me->_scan)
		it.reset();
	for (auto &it : me->_enhance)
		it.reset();
	for (auto &it : me->_zoom)
		it.reset();
	g_lingo->push(Datum(1));
}

void XRayXObj::m_loadHidden(int nargs) {
	XRayXObject *me = getMe();
	Common::String base = g_lingo->pop().asString();
	me->reset();
	me->_hidden = ImgToolsXObj::loadImage(base + "H.BMP");
	me->_zoomed = ImgToolsXObj::loadImage(base + "X.BMP");
	if (!me->_hidden || !me->_zoomed) {
		me->_hidden.reset();
		me->_zoomed.reset();
		g_lingo->push(Datum(0));
		return;
	}

	me->_background = SurfacePtr(new Graphics::ManagedSurface(kViewWidth, kViewHeight, me->_hidden->format));
	me->_background->simpleBlitFrom(*g_director->getStage()->getSurface(), Common::Point(-kViewLeft, -me->_verticalOffset));
	me->_scanPos = Common::Point(kViewLeft, me->_verticalOffset);
	me->drawScan();
	g_lingo->push(Datum(1));
}

void XRayXObj::m_unloadHidden(int nargs) {
	XRayXObject *me = getMe();
	me->hideCursor(false);
	me->reset();
	me->_hidden.reset();
	me->_zoomed.reset();
	me->_background.reset();
	g_lingo->push(Datum(1));
}

void XRayXObj::m_addExitRect(int nargs) {
	int bottom = g_lingo->pop().asInt();
	int right = g_lingo->pop().asInt();
	int top = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();
	int index = g_lingo->pop().asInt();
	// The right and bottom edges are part of the rect
	bool valid = index > 0 && index < XRayXObject::kNumExitRects && left <= right && top <= bottom;
	if (valid)
		getMe()->_exitRects[index] = Common::Rect(left, top, right + 1, bottom + 1);
	g_lingo->push(Datum(valid ? 1 : 0));
}

void XRayXObj::m_clearExitRect(int nargs) {
	int index = g_lingo->pop().asInt();
	bool valid = index > 0 && index < XRayXObject::kNumExitRects;
	if (valid)
		getMe()->_exitRects[index] = Common::Rect();
	g_lingo->push(Datum(valid ? 1 : 0));
}

void XRayXObj::m_clearAllExitRects(int nargs) {
	for (auto &it : getMe()->_exitRects)
		it = Common::Rect();
	g_lingo->push(Datum(1));
}

void XRayXObj::m_setVerticalOffset(int nargs) {
	getMe()->_verticalOffset = g_lingo->pop().asInt();
	g_lingo->push(Datum(1));
}

// Moves the scanner window with the mouse. Holding the button enlarges what
// it shows. Returns the number of the exit rect clicked on, or 0.
void XRayXObj::m_doIt(int nargs) {
	XRayXObject *me = getMe();
	bool mouseDown = g_lingo->pop().asInt() != 0;
	int y = g_lingo->pop().asInt();
	int x = g_lingo->pop().asInt();
	Common::Point mouse(x, y);
	if (!me->_hidden) {
		g_lingo->push(Datum(0));
		return;
	}

	bool inside = x >= kViewLeft && x <= kViewLeft + kViewWidth &&
		y >= me->_verticalOffset && y <= me->_verticalOffset + kViewHeight;

	if (me->_sequence != 0 && !mouseDown) {
		me->eraseWindow();
		me->_sequence = 0;
	}

	if (me->_sequence == 0 && mouseDown) {
		for (int i = 1; i < XRayXObject::kNumExitRects; i++) {
			if (me->_exitRects[i].contains(mouse)) {
				me->hideCursor(false);
				g_lingo->push(Datum(i));
				return;
			}
		}
		if (inside)
			me->startZoom(mouse);
	}

	if (me->_sequence != 1)
		me->hideCursor(inside);

	if (me->_sequence == 1)
		me->drawOpening();
	else if (me->_sequence == 2 && inside)
		me->drawZoom(mouse);
	else if (me->_sequence == 0 && inside)
		me->scan(mouse);
	else if (me->_sequence == 0)
		me->drawScan();

	g_lingo->push(Datum(0));
}

void XRayXObj::m_whichSequence(int nargs) {
	g_lingo->push(Datum(getMe()->_sequence));
}

void XRayXObj::m_removeScanWindow(int nargs) {
	XRayXObject *me = getMe();
	me->hideCursor(false);
	me->eraseWindow();
	me->reset();
	showStage();
	g_lingo->push(Datum(1));
}

} // End of namespace Director
