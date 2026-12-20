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
#include "image/bmp.h"
#include "graphics/macgui/macwindow.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/score.h"
#include "director/util.h"
#include "director/window.h"
#include "director/castmember/bitmap.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/d/dmmwindow.h"

/**************************************************
 *
 * USED IN:
 * Sly Cooper: Thievius Raccoonus
 *
 **************************************************/

/*
-- xtra oblast
* dmm_RegWindow string regCode
* dmm_BitmapRgn string soubor
* dmm_RoundRectRgn integer x,integer y
* dmm_RectRgn integer l,integer t,integer w,integer h
* dmm_AlfaBlendWindow integer x
* dmm_TransparentColorWindow integer r, integer g, integer b
* dmm_FadeFromToWindow integer t1, integer t2, integer time, integer period
* dmm_Border boolean hide
* dmm_memberRgn string vstup
 */

/*
 * dmm_window.x32 (software@dmm.cz, written in Delphi) shapes the stage
 * window with Win32 regions. Found by disassembling the Xtra:
 *
 * - dmm_RegWindow checks the registration code on its first call and shows
 *   a nag if it is wrong; either way it enables the other handlers, which do
 *   nothing until it has been called. dmm_memberRgn is not gated.
 * - dmm_memberRgn and dmm_BitmapRgn turn an image into a region: every pixel
 *   is in it unless its red, green and blue are all at most 1 (the bitmap
 *   region builder is called with colour RGB(0, 0, 0) and tolerance 1, 1, 1).
 *   Pixel 0,0 of the image is the top left of the window.
 * - dmm_RectRgn passes its arguments straight to CreateRectRgn, so the last
 *   two are the right and bottom edge, not a size.
 * - dmm_RoundRectRgn makes CreateRoundRectRgn(1, 1, width, height, x, y) of
 *   the window rect.
 * - dmm_AlfaBlendWindow, dmm_TransparentColorWindow and
 *   dmm_FadeFromToWindow make the window a layered window on Windows 2000
 *   and later. With nothing behind the stage here, they are not emulated.
 */

namespace Director {

const char *DmmWindowXtra::xlibName = "dmm_window";
const XlibFileDesc DmmWindowXtra::fileNames[] = {
	{ "dmm_window",	nullptr },
	{ nullptr,		nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",		DmmWindowXtra::m_new,		 0, 0,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "dmm_RegWindow", DmmWindowXtra::m_dmm_RegWindow, 1, 1, 500, HBLTIN },
	{ "dmm_BitmapRgn", DmmWindowXtra::m_dmm_BitmapRgn, 1, 1, 500, HBLTIN },
	{ "dmm_RoundRectRgn", DmmWindowXtra::m_dmm_RoundRectRgn, 2, 2, 500, HBLTIN },
	{ "dmm_RectRgn", DmmWindowXtra::m_dmm_RectRgn, 4, 4, 500, HBLTIN },
	{ "dmm_AlfaBlendWindow", DmmWindowXtra::m_dmm_AlfaBlendWindow, 1, 1, 500, HBLTIN },
	{ "dmm_TransparentColorWindow", DmmWindowXtra::m_dmm_TransparentColorWindow, 3, 3, 500, HBLTIN },
	{ "dmm_FadeFromToWindow", DmmWindowXtra::m_dmm_FadeFromToWindow, 4, 4, 500, HBLTIN },
	{ "dmm_Border", DmmWindowXtra::m_dmm_Border, 1, 1, 500, HBLTIN },
	{ "dmm_memberRgn", DmmWindowXtra::m_dmm_memberRgn, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

// Set by the first dmm_RegWindow call
static bool g_dmmEnabled = false;

DmmWindowXtraObject::DmmWindowXtraObject(ObjectType ObjectType) : Object<DmmWindowXtraObject>("dmm_window") {
	_objType = ObjectType;
}

bool DmmWindowXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DmmWindowXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DmmWindowXtra::xlibName);
	warning("DmmWindowXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DmmWindowXtra::open(ObjectType type, const Common::Path &path) {
	g_dmmEnabled = false;
	DmmWindowXtraObject::initMethods(xlibMethods);
	DmmWindowXtraObject *xobj = new DmmWindowXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DmmWindowXtra::close(ObjectType type) {
	// The window keeps its region after the Xtra is closed
	DmmWindowXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DmmWindowXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

static Graphics::MacWindow *stageWindow() {
	Window *stage = g_director->getStage();
	return stage ? stage->getMacWindow() : nullptr;
}

static void stageSize(int &w, int &h) {
	Graphics::MacWindow *win = stageWindow();
	w = win ? win->getInnerDimensions().width() : 0;
	h = win ? win->getInnerDimensions().height() : 0;
}

static void setStageShape(const Common::Array<byte> &shape, int w, int h) {
	Graphics::MacWindow *win = stageWindow();
	if (win)
		win->setShape(shape, w, h);
	Window *stage = g_director->getStage();
	if (stage)
		stage->setDirty(true);
}

// The region builder of the Xtra: a pixel is outside the region only if
// red, green and blue are all within [0, 1]
static inline byte inRegion(byte r, byte g, byte b) {
	return (r > 1 || g > 1 || b > 1) ? 1 : 0;
}

static void shapeFromSurface(const Graphics::Surface &surf, const byte *palette, int paletteColors, bool oneBit) {
	// The region is only as large as the image; the window clips it
	Common::Array<byte> shape(surf.w * surf.h, 0);
	for (int y = 0; y < surf.h; y++) {
		for (int x = 0; x < surf.w; x++) {
			uint32 color = surf.getPixel(x, y);
			byte r, g, b;
			if (surf.format.isCLUT8()) {
				if (oneBit) {
					// 1-bit images are stored as 0x00 (white) and 0xff (black)
					r = g = b = (color ? 0 : 255);
				} else if (palette && (int)color < paletteColors) {
					r = palette[color * 3];
					g = palette[color * 3 + 1];
					b = palette[color * 3 + 2];
				} else {
					r = g = b = 0;
				}
			} else {
				surf.format.colorToRGB(color, r, g, b);
			}
			shape[y * surf.w + x] = inRegion(r, g, b);
		}
	}
	setStageShape(shape, surf.w, surf.h);
}

void DmmWindowXtra::m_dmm_RegWindow(int nargs) {
	// Any code enables the Xtra; a wrong one only shows a nag
	g_lingo->dropStack(nargs);
	g_dmmEnabled = true;
	g_lingo->pushVoid();
}

void DmmWindowXtra::m_dmm_BitmapRgn(int nargs) {
	Common::String fileName = g_lingo->pop().asString();
	g_lingo->pushVoid();
	if (!g_dmmEnabled)
		return;

	Common::Path path = findPath(fileName);
	Common::File file;
	if (path.empty() || !file.open(path)) {
		// The Xtra does nothing if the file is missing
		warning("DmmWindowXtra::m_dmm_BitmapRgn: file '%s' not found", fileName.c_str());
		return;
	}
	Image::BitmapDecoder decoder;
	if (!decoder.loadStream(file)) {
		warning("DmmWindowXtra::m_dmm_BitmapRgn: can't decode '%s'", fileName.c_str());
		return;
	}
	const Graphics::Surface *surf = decoder.getSurface();
	shapeFromSurface(*surf, decoder.getPalette().data(), decoder.getPalette().size(), false);
}

void DmmWindowXtra::m_dmm_RoundRectRgn(int nargs) {
	int ellipseH = g_lingo->pop().asInt();
	int ellipseW = g_lingo->pop().asInt();
	g_lingo->pushVoid();
	if (!g_dmmEnabled)
		return;

	// CreateRoundRectRgn(1, 1, width, height, x, y)
	int w, h;
	stageSize(w, h);
	if (w <= 0 || h <= 0)
		return;
	Common::Array<byte> shape(w * h, 0);
	int left = 1, top = 1, right = w, bottom = h;
	int rx = MIN(ABS(ellipseW), right - left) / 2;
	int ry = MIN(ABS(ellipseH), bottom - top) / 2;
	for (int y = top; y < bottom; y++) {
		for (int x = left; x < right; x++) {
			// Distance into the nearest corner box, measured from the
			// centre of the corner ellipse
			int dx = 0, dy = 0;
			if (x < left + rx)
				dx = left + rx - x;
			else if (x >= right - rx)
				dx = x - (right - rx - 1);
			if (y < top + ry)
				dy = top + ry - y;
			else if (y >= bottom - ry)
				dy = y - (bottom - ry - 1);
			if (dx && dy && rx && ry) {
				// Outside the ellipse (dx/rx)^2 + (dy/ry)^2 > 1
				if ((int64)dx * dx * ry * ry + (int64)dy * dy * rx * rx > (int64)rx * rx * ry * ry)
					continue;
			}
			shape[y * w + x] = 1;
		}
	}
	setStageShape(shape, w, h);
}

void DmmWindowXtra::m_dmm_RectRgn(int nargs) {
	// CreateRectRgn(l, t, w, h): the last two are the right and bottom edge
	int bottom = g_lingo->pop().asInt();
	int right = g_lingo->pop().asInt();
	int top = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();
	g_lingo->pushVoid();
	if (!g_dmmEnabled)
		return;

	Common::Rect r(MIN(left, right), MIN(top, bottom), MAX(left, right), MAX(top, bottom));
	int w, h;
	stageSize(w, h);
	if (w <= 0 || h <= 0)
		return;
	Common::Array<byte> shape(w * h, 0);
	r.clip(Common::Rect(w, h));
	for (int y = r.top; y < r.bottom; y++)
		memset(&shape[y * w + r.left], 1, r.width());
	setStageShape(shape, w, h);
}

XOBJSTUB(DmmWindowXtra::m_dmm_AlfaBlendWindow, 0)
XOBJSTUB(DmmWindowXtra::m_dmm_TransparentColorWindow, 0)
XOBJSTUB(DmmWindowXtra::m_dmm_FadeFromToWindow, 0)
XOBJSTUB(DmmWindowXtra::m_dmm_Border, 0)

void DmmWindowXtra::m_dmm_memberRgn(int nargs) {
	Datum name = g_lingo->pop();
	g_lingo->pushVoid();

	Movie *movie = g_director->getCurrentMovie();
	if (!movie)
		return;
	CastMemberID id = movie->getCastMemberIDByNameAndType(name.asString(), 0, kCastBitmap);
	CastMember *member = movie->getCastMember(id);
	if (!member || member->_type != kCastBitmap) {
		warning("DmmWindowXtra::m_dmm_memberRgn: no bitmap member '%s'", name.asString().c_str());
		return;
	}
	BitmapCastMember *bitmap = (BitmapCastMember *)member;
	bitmap->load();
	if (!bitmap->_picture) {
		warning("DmmWindowXtra::m_dmm_memberRgn: member '%s' has no image", name.asString().c_str());
		return;
	}

	const byte *palette = nullptr;
	int paletteColors = 0;
	if (bitmap->_bitsPerPixel > 1 && bitmap->_bitsPerPixel <= 8) {
		CastMemberID clut = bitmap->_clut;
		if (clut.isNull())
			clut = movie->getScore()->getCurrentPalette();
		if (clut.isNull())
			clut = movie->_defaultPalette;
		PaletteV4 *pal = g_director->getPalette(clut);
		if (pal) {
			palette = pal->palette;
			paletteColors = pal->length;
		}
	}
	shapeFromSurface(bitmap->_picture->_surface, palette, paletteColors, bitmap->_bitsPerPixel == 1);
}

} // End of namespace Director
