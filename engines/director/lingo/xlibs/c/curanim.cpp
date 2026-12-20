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
#include "graphics/cursor.h"
#include "graphics/managed_surface.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/cursor.h"
#include "director/lingo/xlibs/c/curanim.h"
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
I      mInitCursors
I      mFreeCursors
IIIIIII mAddRect, index, cursor, left, top, right, bottom
II     mClearRect, index
I      mClearAllRects
I      mCursorOn
I      mCursorOff
I      mSystemCursorOn
I      mSystemCursorOff
I      mDoIt
I      mAudioOn
I      mAudioOff
I      mSecondaryError
 */

namespace Director {

const char *const CurAnimXObj::xlibName = "CurAnim";
const XlibFileDesc CurAnimXObj::fileNames[] = {
	{ "CURANIM",	nullptr },
	{ nullptr,		nullptr },
};

// The DLL holds the bitmaps itself
static Common::Path &libraryPath() {
	static Common::Path path;
	return path;
}

static const MethodProto xlibMethods[] = {
	{ "new",	CurAnimXObj::m_new,	0, 0,	400 },
	{ "dispose",	CurAnimXObj::m_dispose,	0, 0,	400 },
	{ "initCursors",	CurAnimXObj::m_initCursors,	0, 0,	400 },
	{ "freeCursors",	CurAnimXObj::m_freeCursors,	0, 0,	400 },
	{ "addRect",	CurAnimXObj::m_addRect,	6, 6,	400 },
	{ "clearRect",	CurAnimXObj::m_clearRect,	1, 1,	400 },
	{ "clearAllRects",	CurAnimXObj::m_clearAllRects,	0, 0,	400 },
	{ "cursorOn",	CurAnimXObj::m_cursorOn,	0, 0,	400 },
	{ "cursorOff",	CurAnimXObj::m_cursorOff,	0, 0,	400 },
	{ "systemCursorOn",	CurAnimXObj::m_systemCursorOn,	0, 0,	400 },
	{ "systemCursorOff",	CurAnimXObj::m_systemCursorOff,	0, 0,	400 },
	{ "doIt",	CurAnimXObj::m_doIt,	0, 0,	400 },
	{ "audioOn",	CurAnimXObj::m_audioOn,	0, 0,	400 },
	{ "audioOff",	CurAnimXObj::m_audioOff,	0, 0,	400 },
	{ "secondaryError",	CurAnimXObj::m_secondaryError,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

CurAnimXObject::CurAnimXObject(ObjectType ObjectType) :Object<CurAnimXObject>("CurAnim") {
	_objType = ObjectType;
}

void CurAnimXObj::open(ObjectType type, const Common::Path &path) {
	// Empty when the library is only reopened
	if (!path.empty())
		libraryPath() = path;
	if (type == kXObj) {
		CurAnimXObject::initMethods(xlibMethods);
		CurAnimXObject *xobj = new CurAnimXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void CurAnimXObj::close(ObjectType type) {
	if (type == kXObj) {
		CurAnimXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

XOBJSTUBNR(CurAnimXObj::m_dispose)
XOBJSTUB(CurAnimXObj::m_audioOn, 1)
XOBJSTUB(CurAnimXObj::m_audioOff, 1)
XOBJSTUB(CurAnimXObj::m_secondaryError, 0)
XOBJSTUB(CurAnimXObj::m_cursorOn, 1)
XOBJSTUB(CurAnimXObj::m_cursorOff, 1)

static const int kCursorSize = 32;

// Two draws a frame, each waiting for the 55 ms system timer
static const uint32 kFrameTime = 110;

static const struct {
	const char *name;
	int frames;
	bool reversed;
	bool mirrored;
} kCursorTypes[] = {
	{ "LARROW",		4, false,	false },
	{ "LARROW",		4, false,	true },		// right arrow
	{ "UARROW",		4, false,	false },
	{ "LRARROW",	4, false,	false },
	{ "TARGET",		4, false,	false },
	{ "TARGET",		4, true,	false },
	{ "CUBE",		8, false,	false },
};

// A bitmap from the DLL as a mouse cursor. Black is transparent.
class CurAnimCursor : public Graphics::Cursor {
public:
	CurAnimCursor(const Graphics::ManagedSurface &image, const byte *palette, bool mirrored) {
		memcpy(_palette, palette, sizeof(_palette));
		for (int y = 0; y < kCursorSize; y++)
			for (int x = 0; x < kCursorSize; x++)
				_pixels[y * kCursorSize + x] = image.getPixel(mirrored ? kCursorSize - 1 - x : x, y);
	}

	uint16 getWidth() const override { return kCursorSize; }
	uint16 getHeight() const override { return kCursorSize; }
	uint16 getHotspotX() const override { return kCursorSize / 2; }
	uint16 getHotspotY() const override { return kCursorSize / 2; }
	byte getKeyColor() const override { return 0; }
	const byte *getSurface() const override { return _pixels; }
	const byte *getPalette() const override { return _palette; }
	byte getPaletteStartIndex() const override { return 0; }
	uint16 getPaletteCount() const override { return 256; }

private:
	byte _pixels[kCursorSize * kCursorSize];
	byte _palette[256 * 3];
};

static CurAnimXObject *getMe() {
	return static_cast<CurAnimXObject *>(g_lingo->_state->me.u.obj);
}

static void showCursor(int type, int frame) {
	int number = kCursorTypes[type].reversed ? kCursorTypes[type].frames - frame : frame + 1;
	Common::String name = Common::String::format("%s%d", kCursorTypes[type].name, number);
	byte palette[256 * 3];
	Common::SharedPtr<Graphics::ManagedSurface> image = loadResourceBitmap(libraryPath(), name, palette);
	if (!image || image->w != kCursorSize || image->h != kCursorSize) {
		warning("CurAnimXObj: no cursor '%s'", name.c_str());
		return;
	}
	Cursor *cursor = new Cursor();
	cursor->setImage(new CurAnimCursor(*image, palette, kCursorTypes[type].mirrored),
		Common::String::format("CurAnim %d %d", type, frame));
	g_director->setXObjCursor(cursor);
}

static void hideCursor(CurAnimXObject *me) {
	if (me->_shown >= 0)
		g_director->setXObjCursor(nullptr);
	me->_shown = -1;
}

void CurAnimXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void CurAnimXObj::m_initCursors(int nargs) {
	g_lingo->push(Datum(1));
}

void CurAnimXObj::m_freeCursors(int nargs) {
	hideCursor(getMe());
	g_lingo->push(Datum(1));
}

void CurAnimXObj::m_addRect(int nargs) {
	CurAnimXObject::CursorRect rect;
	rect.bottom = g_lingo->pop().asInt();
	rect.right = g_lingo->pop().asInt();
	rect.top = g_lingo->pop().asInt();
	rect.left = g_lingo->pop().asInt();
	rect.type = g_lingo->pop().asInt();
	int index = g_lingo->pop().asInt();

	bool valid = index > 0 && index < CurAnimXObject::kNumRects;
	if (valid)
		getMe()->_rects[index] = rect;
	g_lingo->push(Datum(valid ? 1 : 0));
}

void CurAnimXObj::m_clearRect(int nargs) {
	int index = g_lingo->pop().asInt();
	bool valid = index > 0 && index < CurAnimXObject::kNumRects;
	if (valid)
		getMe()->_rects[index].bottom = 0;
	g_lingo->push(Datum(valid ? 1 : 0));
}

void CurAnimXObj::m_clearAllRects(int nargs) {
	for (int i = 0; i < CurAnimXObject::kNumRects; i++)
		getMe()->_rects[i].bottom = 0;
	g_lingo->push(Datum(1));
}

void CurAnimXObj::m_systemCursorOn(int nargs) {
	hideCursor(getMe());
	g_lingo->push(Datum(1));
}

void CurAnimXObj::m_systemCursorOff(int nargs) {
	g_lingo->push(Datum(1));
}

// Returns the number of the rect that holds the mouse, or 0, and shows its
// cursor. The original plays the whole animation before it returns.
void CurAnimXObj::m_doIt(int nargs) {
	CurAnimXObject *me = getMe();
	Common::Point mouse = g_director->getStage()->getMousePos();

	for (int i = 1; i < CurAnimXObject::kNumRects; i++) {
		const CurAnimXObject::CursorRect &rect = me->_rects[i];
		if (!rect.bottom || mouse.x <= rect.left || mouse.x >= rect.right || mouse.y <= rect.top || mouse.y >= rect.bottom)
			continue;

		if (rect.type >= 0 && rect.type < ARRAYSIZE(kCursorTypes)) {
			int frame = (g_system->getMillis() / kFrameTime) % kCursorTypes[rect.type].frames;
			int shown = rect.type * 16 + frame;
			if (shown != me->_shown)
				showCursor(rect.type, frame);
			me->_shown = shown;
		}
		g_lingo->push(Datum(i));
		return;
	}

	hideCursor(me);
	g_lingo->push(Datum(0));
}

} // End of namespace Director
