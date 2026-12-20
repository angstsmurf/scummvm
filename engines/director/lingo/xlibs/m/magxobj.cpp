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

#include "audio/audiostream.h"
#include "audio/decoders/wave.h"
#include "audio/mixer.h"
#include "common/file.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/managed_surface.h"
#include "image/bmp.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/m/magxobj.h"
#include "director/util.h"
#include "director/window.h"

/**************************************************
 *
 * USED IN:
 * lostfoundvol1
 *
 **************************************************/

/*
ISS    mNew, bigPic, hitPic
X      mDispose
S      mName
I      mStatus
SI     mError, code
S      mLastError
ISII   mMagnify, HitValue, MouseX, MouseY
 */

// Behaviour follows the disassembled MAGXOBJ.DLL (Borland C++).

namespace Director {

const char *const MagXObj::xlibName = "MagXobj";
const XlibFileDesc MagXObj::fileNames[] = {
	{ "MAGXOBJ",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				MagXObj::m_new,		 2, 2,	400 },
	{ "dispose",			MagXObj::m_dispose,		 0, 0,	400 },
	{ "name",				MagXObj::m_name,		 0, 0,	400 },
	{ "status",				MagXObj::m_status,		 0, 0,	400 },
	{ "error",				MagXObj::m_error,		 1, 1,	400 },
	{ "lastError",			MagXObj::m_lastError,		 0, 0,	400 },
	{ "magnify",			MagXObj::m_magnify,		 3, 3,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const int kMagError = -50;

// The part of the window where the magnifier works, below the buttons
static const Common::Rect kMagArea(0, 38, 512, 384);

// The lens, relative to the frame bitmap
static const Common::Rect kMagLens(18, 18, 18 + 160, 18 + 120);

MagXObject::MagXObject(ObjectType ObjectType) :Object<MagXObject>("MagXobj") {
	_objType = ObjectType;
}

// With toStage, the picture is converted to the stage's colours; otherwise
// the palette indices are kept.
static Common::SharedPtr<Graphics::ManagedSurface> loadBitmap(const Common::String &name, bool toStage) {
	Common::SharedPtr<Graphics::ManagedSurface> result;
	Common::Path path = findPath(name);
	Common::File file;
	Image::BitmapDecoder decoder;
	if (path.empty() || !file.open(path) || !decoder.loadStream(file) || !decoder.getSurface() ||
			decoder.getSurface()->format.bytesPerPixel != 1) {
		warning("MagXObj: can't load '%s'", name.c_str());
		return result;
	}

	const Graphics::Surface *src = decoder.getSurface();
	result = Common::SharedPtr<Graphics::ManagedSurface>(new Graphics::ManagedSurface());
	if (!toStage) {
		result->copyFrom(*src);
		return result;
	}

	uint32 colors[256];
	const Graphics::Palette &palette = decoder.getPalette();
	for (uint i = 0; i < 256; i++) {
		byte r = 0, g = 0, b = 0;
		if (i < palette.size())
			palette.get(i, r, g, b);
		colors[i] = g_director->_wm->findBestColor(r, g, b);
	}
	result->create(src->w, src->h, g_director->getStage()->getSurface()->format);
	for (int y = 0; y < src->h; y++)
		for (int x = 0; x < src->w; x++)
			result->setPixel(x, y, colors[src->getPixel(x, y)]);
	return result;
}

void MagXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		MagXObject::initMethods(xlibMethods);
		MagXObject *xobj = new MagXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void MagXObj::close(ObjectType type) {
	if (type == kXObj) {
		MagXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

void MagXObj::m_new(int nargs) {
	MagXObject *me = static_cast<MagXObject *>(g_lingo->_state->me.u.obj);
	Common::String hitPic = g_lingo->pop().asString();
	Common::String bigPic = g_lingo->pop().asString();

	me->_mask = loadBitmap("frmemask.bmp", false);
	me->_frame = loadBitmap("frame.bmp", true);
	me->_picture = loadBitmap(bigPic, true);
	me->_hitMap = loadBitmap(hitPic, false);
	if (!me->_mask || !me->_frame || !me->_picture || !me->_hitMap ||
			me->_mask->w != me->_frame->w || me->_mask->h != me->_frame->h) {
		g_lingo->push(Datum(kMagError));
		return;
	}
	g_lingo->push(g_lingo->_state->me);
}

void MagXObj::m_dispose(int nargs) {
	MagXObject *me = static_cast<MagXObject *>(g_lingo->_state->me.u.obj);
	g_lingo->dropStack(nargs);
	me->_picture.reset();
	me->_hitMap.reset();
	me->_frame.reset();
	me->_mask.reset();
}

XOBJSTUB(MagXObj::m_name, "MagXobj")
XOBJSTUB(MagXObj::m_status, 0)
XOBJSTUB(MagXObj::m_error, "")
XOBJSTUB(MagXObj::m_lastError, "")

// Puts the stage back as it was and draws the magnifier centred on the mouse
static void drawMagnifier(MagXObject *me, const Graphics::ManagedSurface &background, const Common::Point &mouse) {
	Window *stage = g_director->getStage();
	Graphics::ManagedSurface *surface = stage->getSurface();
	surface->blitFrom(background);

	Common::Point pos(mouse.x - me->_frame->w / 2, mouse.y - me->_frame->h / 2);
	Common::Rect clip = kMagArea.findIntersectingRect(Common::Rect(surface->w, surface->h));
	uint32 white = g_director->_wm->_colorWhite;
	uint32 black = g_director->_wm->_colorBlack;

	for (int y = 0; y < me->_frame->h; y++) {
		for (int x = 0; x < me->_frame->w; x++) {
			Common::Point dest(pos.x + x, pos.y + y);
			if (!clip.contains(dest))
				continue;

			if (kMagLens.contains(x, y)) {
				// The picture is the whole stage at twice the size
				int sx = mouse.x * 2 + x - kMagLens.left - kMagLens.width() / 2;
				int sy = mouse.y * 2 + y - kMagLens.top - kMagLens.height() / 2;
				uint32 color = black;
				if ((y == 78 && x >= 83 && x < 113) || (x == 98 && y >= 63 && y < 93))
					color = white;	// the cross hairs
				else if (sx >= 0 && sy >= 0 && sx < me->_picture->w && sy < me->_picture->h)
					color = me->_picture->getPixel(sx, sy);
				surface->setPixel(dest.x, dest.y, color);
			} else if (!me->_mask->getPixel(x, y)) {
				surface->setPixel(dest.x, dest.y, me->_frame->getPixel(x, y));
			}
		}
	}
	stage->setDirty(true);
	g_director->draw();
}

// Returns false if the user quits meanwhile
static bool playWrongSound() {
	static const char *const sounds[] = { "nope.wav", "notquite.wav", "almost.wav", "sorry.wav", "tryagain.wav" };
	Common::String name = sounds[g_director->_rnd.getRandom(ARRAYSIZE(sounds))];

	Common::Path path = findPath(name);
	Common::File *file = new Common::File();
	if (path.empty() || !file->open(path)) {
		warning("MagXObj: can't open '%s'", name.c_str());
		delete file;
		return true;
	}
	Audio::AudioStream *stream = Audio::makeWAVStream(file, DisposeAfterUse::YES);
	if (!stream)
		return true;

	// sndPlaySound() without SND_ASYNC: nothing else happens until it ends
	Audio::SoundHandle handle;
	Audio::Mixer *mixer = g_system->getMixer();
	mixer->playStream(Audio::Mixer::kSFXSoundType, &handle, stream);
	Common::Event event;
	while (mixer->isSoundHandleActive(handle)) {
		while (g_director->pollEvent(event)) {
			if (event.type == Common::EVENT_QUIT) {
				g_director->processEventQUIT();
				mixer->stopHandle(handle);
				return false;
			}
		}
		g_system->updateScreen();
		g_director->delayMillis(10);
	}
	return true;
}

// Shows the magnifier until the mouse goes up to the buttons (returns 0) or
// the user clicks on a spot where the hit map holds HitValue (returns 1).
void MagXObj::m_magnify(int nargs) {
	MagXObject *me = static_cast<MagXObject *>(g_lingo->_state->me.u.obj);
	int mouseY = g_lingo->pop().asInt();
	int mouseX = g_lingo->pop().asInt();
	int hitValue = atoi(g_lingo->pop().asString().c_str());

	if (mouseY < kMagArea.top) {
		g_lingo->push(Datum(0));
		return;
	}
	if (!me->_picture || !me->_hitMap || !me->_frame || !me->_mask) {
		g_lingo->push(Datum(kMagError));
		return;
	}

	Window *stage = g_director->getStage();
	Graphics::ManagedSurface *surface = stage->getSurface();
	Graphics::ManagedSurface background;
	background.copyFrom(*surface);

	drawMagnifier(me, background, Common::Point(mouseX, mouseY));
	bool cursorShown = CursorMan.showMouse(!kMagArea.contains(mouseX, mouseY));

	int result = 0;
	bool done = false;
	while (!done) {
		Common::Event event;
		bool moved = false;
		while (!done && g_director->pollEvent(event)) {
			Common::Point mouse = stage->getMousePos();
			switch (event.type) {
			case Common::EVENT_QUIT:
				g_director->processEventQUIT();
				done = true;
				break;
			case Common::EVENT_MOUSEMOVE:
				moved = true;
				break;
			case Common::EVENT_LBUTTONDOWN:
				if (kMagArea.contains(mouse)) {
					// The DLL reads two pixels to the left of the mouse
					int x = mouse.x / 2 - 2;
					int y = mouse.y / 2;
					int value = 0;
					if (x >= 0 && x < me->_hitMap->w && y < me->_hitMap->h)
						value = (int8)me->_hitMap->getPixel(x, y);
					if (value == hitValue) {
						result = 1;
						done = true;
					} else if (!playWrongSound()) {
						done = true;
					} else {
						moved = true;
					}
				}
				break;
			default:
				break;
			}
		}

		if (moved && !done) {
			Common::Point mouse = stage->getMousePos();
			if (kMagArea.contains(mouse)) {
				CursorMan.showMouse(false);
				drawMagnifier(me, background, mouse);
			} else {
				CursorMan.showMouse(true);
				if (mouse.y >= 0 && mouse.x >= 0 && mouse.y < kMagArea.top)
					done = true;
			}
		}
		g_system->updateScreen();
		if (!done)
			g_director->delayMillis(10);
	}

	surface->blitFrom(background);
	stage->setDirty(true);
	g_director->draw();
	CursorMan.showMouse(cursorShown);
	g_lingo->push(Datum(result));
}

} // End of namespace Director
