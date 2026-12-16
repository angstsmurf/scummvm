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

#include "common/file.h"
#include "common/system.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/managed_surface.h"
#include "image/bmp.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/b/blitpict.h"
#include "director/util.h"
#include "director/window.h"

/**************************************************
 *
 * USED IN:
 * teamxtreme1
 * teamxtreme2
 *
 **************************************************/

/*
-- BlitPict effects factory. 29Jun94 RNB
BlitPict
I                mNew                --Creates a new instance of the XObject
X                mDispose            --Disposes of XObject instance
S                mName               --Returns the XObject name (BlitPict)
I                mStatus             --Returns an integer status code
SI               mError, code        --Returns an error string
S                mLastError          --Returns last error string
SSIIIII          mInit               --Initializer
SOIIII           mCopy               --Initializes from an existing object
IIIIIOIIIIIIII   mDraw               --Draws to a destinitation
IIIIIIIIIIII     mSparkle            --Draws a sparkle from a bitmap
 */

namespace Director {

const char *const BlitPictXObj::xlibName = "BlitPict";
const XlibFileDesc BlitPictXObj::fileNames[] = {
	{ "blitpict",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				BlitPictXObj::m_new,		 0, 0,	400 },
	{ "dispose",				BlitPictXObj::m_dispose,		 0, 0,	400 },
	{ "name",				BlitPictXObj::m_name,		 0, 0,	400 },
	{ "status",				BlitPictXObj::m_status,		 0, 0,	400 },
	{ "error",				BlitPictXObj::m_error,		 1, 1,	400 },
	{ "lastError",				BlitPictXObj::m_lastError,		 0, 0,	400 },
	{ "init",				BlitPictXObj::m_init,		 6, 6,	400 },
	{ "copy",				BlitPictXObj::m_copy,		 5, 5,	400 },
	{ "draw",				BlitPictXObj::m_draw,		 13, 13,	400 },
	{ "sparkle",				BlitPictXObj::m_sparkle,		 11, 11,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

BlitPictXObject::BlitPictXObject(ObjectType ObjectType) :Object<BlitPictXObject>("BlitPict") {
	_objType = ObjectType;
}

void BlitPictXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		BlitPictXObject::initMethods(xlibMethods);
		BlitPictXObject *xobj = new BlitPictXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void BlitPictXObj::close(ObjectType type) {
	if (type == kXObj) {
		BlitPictXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

// Behaviour below follows the Windows BLITPICT.DLL (Borland C++ 1994) as
// disassembled; it is what Team Xtreme uses to show database pictures:
//   blitFactory(mInit, file, 0, 0, 0, 0, 0)
//   blitFactory(mDraw, 0, 0, w, h, blitFactory, 219, 26, 625, 296, -1, 3, 0, 1)

void BlitPictXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void BlitPictXObj::m_dispose(int nargs) {
	BlitPictXObject *me = static_cast<BlitPictXObject *>(g_lingo->_state->me.u.obj);
	g_lingo->dropStack(nargs);
	me->_bitmap.reset();
}

XOBJSTUB(BlitPictXObj::m_name, "BlitPict")
XOBJSTUB(BlitPictXObj::m_status, 0)
XOBJSTUB(BlitPictXObj::m_error, "")

void BlitPictXObj::m_lastError(int nargs) {
	BlitPictXObject *me = static_cast<BlitPictXObject *>(g_lingo->_state->me.u.obj);
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(me->_lastError));
}

// mInit, name, mode, left, top, right, bottom
// Mode 0 loads a DIB file, cropped to the rect, or whole if the rect is all
// zeros, and returns "0, 0, w, h" with the size of the whole file, even when
// cropped (T_XOBJ01). Mode 1 makes a blank bitmap (unused).
void BlitPictXObj::m_init(int nargs) {
	BlitPictXObject *me = static_cast<BlitPictXObject *>(g_lingo->_state->me.u.obj);
	int bottom = g_lingo->pop().asInt();
	int right = g_lingo->pop().asInt();
	int top = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();
	int mode = g_lingo->pop().asInt();
	Common::String fileName = g_lingo->pop().asString();

	me->_bitmap.reset();
	if (mode != 0) {
		warning("STUB: BlitPictXObj::m_init: mode %d", mode);
		me->_lastError = "Invalid type";
		g_lingo->push(Datum(me->_lastError));
		return;
	}

	Common::Path path = findPath(fileName);
	Common::File file;
	Image::BitmapDecoder decoder;
	if (path.empty() || !file.open(path) || !decoder.loadStream(file) || !decoder.getSurface()) {
		warning("BlitPictXObj::m_init: can't load '%s'", fileName.c_str());
		me->_lastError = "Error to read bitmap information";
		g_lingo->push(Datum(me->_lastError));
		return;
	}

	const Graphics::Surface *src = decoder.getSurface();
	Common::Rect crop(0, 0, src->w, src->h);
	if (left || top || right || bottom) {
		crop = Common::Rect(left, top, MAX(left, right), MAX(top, bottom));
		crop.clip(Common::Rect(src->w, src->h));
	}
	Graphics::Surface *rgba = src->getSubArea(crop).convertTo(
		Graphics::PixelFormat::createFormatRGBA32(),
		decoder.getPalette().data(), decoder.getPalette().size());
	me->_bitmap = Common::SharedPtr<Graphics::ManagedSurface>(new Graphics::ManagedSurface());
	me->_bitmap->copyFrom(*rgba);
	rgba->free();
	delete rgba;
	me->_lastError = "No error";

	g_lingo->push(Datum(Common::String::format("0, 0, %d, %d", src->w, src->h)));
}

XOBJSTUB(BlitPictXObj::m_copy, "")

// The source rect scaled to the destination rect, nearest neighbour, in the
// stage's pixel format.
static Graphics::ManagedSurface *scaleToStage(const Graphics::ManagedSurface &bitmap, const Common::Rect &srcRect, int w, int h, const Graphics::PixelFormat &format) {
	Graphics::MacWindowManager *wm = g_director->_wm;
	Graphics::ManagedSurface *out = new Graphics::ManagedSurface(w, h, format);
	for (int y = 0; y < h; y++) {
		int sy = srcRect.top + y * srcRect.height() / h;
		for (int x = 0; x < w; x++) {
			int sx = srcRect.left + x * srcRect.width() / w;
			uint32 color = 0;
			if (sx >= 0 && sy >= 0 && sx < bitmap.w && sy < bitmap.h) {
				byte a, r, g, b;
				bitmap.format.colorToARGB(bitmap.getPixel(sx, sy), a, r, g, b);
				color = wm->findBestColor(r, g, b);
			}
			out->setPixel(x, y, color);
		}
	}
	return out;
}

// mDraw, sL, sT, sR, sB, destObj, dL, dT, dR, dB, transparent, effect, delay, step
// When destObj is this instance the picture goes to the stage window, with a
// wipe effect; otherwise it is stretched into destObj's bitmap. Returns 0, or
// -1 on failure. Effects 1-4 reveal `step` columns/rows at a time, waiting
// `delay` ms after each: 1 left to right, 2 right to left, 3 bottom to top,
// 4 top to bottom. The effect only clips; the picture is not moved.
void BlitPictXObj::m_draw(int nargs) {
	BlitPictXObject *me = static_cast<BlitPictXObject *>(g_lingo->_state->me.u.obj);
	int step = g_lingo->pop().asInt();
	int delay = g_lingo->pop().asInt();
	int effect = g_lingo->pop().asInt();
	int transparent = g_lingo->pop().asInt();
	int dB = g_lingo->pop().asInt();
	int dR = g_lingo->pop().asInt();
	int dT = g_lingo->pop().asInt();
	int dL = g_lingo->pop().asInt();
	Datum destObj = g_lingo->pop();
	int sB = g_lingo->pop().asInt();
	int sR = g_lingo->pop().asInt();
	int sT = g_lingo->pop().asInt();
	int sL = g_lingo->pop().asInt();

	if (!me->_bitmap || sR <= sL || sB <= sT || dR <= dL || dB <= dT) {
		warning("BlitPictXObj::m_draw: nothing to draw from %d,%d,%d,%d to %d,%d,%d,%d", sL, sT, sR, sB, dL, dT, dR, dB);
		g_lingo->push(Datum(-1));
		return;
	}
	Common::Rect srcRect(sL, sT, sR, sB);
	Common::Rect destRect(dL, dT, dR, dB);
	if (transparent >= 0 && transparent <= 255)
		warning("STUB: BlitPictXObj::m_draw: transparent colour %d", transparent);

	bool toStage = destObj.type == OBJECT && destObj.u.obj == me;
	if (!toStage) {
		if (destObj.type != OBJECT || destObj.u.obj->getName() != "BlitPict") {
			warning("BlitPictXObj::m_draw: destination is not a BlitPict object");
			g_lingo->push(Datum(-1));
			return;
		}
		BlitPictXObject *dest = static_cast<BlitPictXObject *>(destObj.u.obj);
		if (!dest->_bitmap) {
			g_lingo->push(Datum(-1));
			return;
		}
		Graphics::ManagedSurface *scaled = scaleToStage(*me->_bitmap, srcRect, destRect.width(), destRect.height(), dest->_bitmap->format);
		dest->_bitmap->blitFrom(*scaled, Common::Point(destRect.left, destRect.top));
		delete scaled;
		g_lingo->push(Datum(0));
		return;
	}

	Window *stage = g_director->getStage();
	Graphics::ManagedSurface *surface = stage->getSurface();
	Graphics::ManagedSurface *scaled = scaleToStage(*me->_bitmap, srcRect, destRect.width(), destRect.height(), surface->format);
	Common::Rect clip = destRect.findIntersectingRect(Common::Rect(surface->w, surface->h));
	if (clip.isEmpty()) {
		delete scaled;
		g_lingo->push(Datum(0));
		return;
	}

	// Copy part of the picture, in picture coordinates, to the stage
	auto blitPart = [&](Common::Rect part) {
		part.translate(destRect.left, destRect.top);
		part.clip(clip);
		if (part.isEmpty())
			return;
		surface->blitFrom(*scaled, Common::Rect(part.left - destRect.left, part.top - destRect.top, part.right - destRect.left, part.bottom - destRect.top), Common::Point(part.left, part.top));
		stage->addDirtyRect(part);
	};

	int w = destRect.width();
	int h = destRect.height();
	if (effect < 1 || effect > 8) {
		// Nothing is drawn, yet mDraw returns 0 (T_XOBJ01)
		warning("BlitPictXObj::m_draw: no effect %d, drawing nothing", effect);
	} else if (effect > 4) {
		// 5-8 go to other routines that we haven't looked at
		warning("STUB: BlitPictXObj::m_draw: effect %d", effect);
		blitPart(Common::Rect(w, h));
		g_director->draw();
	} else {
		if (step < 1)
			step = 1;
		int remaining = (effect <= 2) ? w : h;
		uint32 lastShown = g_system->getMillis();
		while (remaining > 0) {
			switch (effect) {
			case 1: blitPart(Common::Rect(w - remaining, 0, w - remaining + step, h)); break;
			case 2: blitPart(Common::Rect(remaining - step, 0, remaining, h)); break;
			case 3: blitPart(Common::Rect(0, remaining - step, w, remaining)); break;
			case 4: blitPart(Common::Rect(0, h - remaining, w, h - remaining + step)); break;
			default: break;
			}
			remaining -= step;
			// The DLL BitBlts every step straight to the screen. A blit
			// isn't free on a 1995 PC, so take at least 1 ms a step,
			// and show the progress once per screen refresh.
			g_system->delayMillis(MAX(delay, 1));
			if (remaining <= 0 || g_system->getMillis() - lastShown >= 16) {
				g_director->draw();
				lastShown = g_system->getMillis();
			}
		}
	}
	delete scaled;
	g_lingo->push(Datum(0));
}

XOBJSTUB(BlitPictXObj::m_sparkle, 0)

}
