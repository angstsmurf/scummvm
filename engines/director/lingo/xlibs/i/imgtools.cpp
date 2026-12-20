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
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/managed_surface.h"
#include "image/bmp.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/i/imgtools.h"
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
IS     mDoesIMGExist, file
PS     mReadIMG, file
IIIIIIP mIMGToStage
IIIIIIS mReadIMGToStage, flag, left, top, right, bottom, file
IIS    mReadIMGToIndex, index, file
II     mDumpIndex, index
I      mDumpAll
IIIIIII mXFERIndexToStage, flag, left, top, right, bottom, index
I      mSaveStage
I      mRestoreStage
I      mWasFocusLost
I      mCheckRedraw
I      mAudioOn
I      mAudioOff
I      mSecondaryError
 */

namespace Director {

const char *const ImgToolsXObj::xlibName = "IMGTools";
const XlibFileDesc ImgToolsXObj::fileNames[] = {
	{ "IMGTOOLS",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",	ImgToolsXObj::m_new,	0, 0,	400 },
	{ "dispose",	ImgToolsXObj::m_dispose,	0, 0,	400 },
	{ "doesIMGExist",	ImgToolsXObj::m_doesIMGExist,	1, 1,	400 },
	{ "readIMG",	ImgToolsXObj::m_readIMG,	1, 1,	400 },
	{ "IMGToStage",	ImgToolsXObj::m_IMGToStage,	6, 6,	400 },
	{ "readIMGToStage",	ImgToolsXObj::m_readIMGToStage,	6, 6,	400 },
	{ "readIMGToIndex",	ImgToolsXObj::m_readIMGToIndex,	2, 2,	400 },
	{ "dumpIndex",	ImgToolsXObj::m_dumpIndex,	1, 1,	400 },
	{ "dumpAll",	ImgToolsXObj::m_dumpAll,	0, 0,	400 },
	{ "xferIndexToStage",	ImgToolsXObj::m_xferIndexToStage,	6, 6,	400 },
	{ "saveStage",	ImgToolsXObj::m_saveStage,	0, 0,	400 },
	{ "restoreStage",	ImgToolsXObj::m_restoreStage,	0, 0,	400 },
	{ "wasFocusLost",	ImgToolsXObj::m_wasFocusLost,	0, 0,	400 },
	{ "checkRedraw",	ImgToolsXObj::m_checkRedraw,	0, 0,	400 },
	{ "audioOn",	ImgToolsXObj::m_audioOn,	0, 0,	400 },
	{ "audioOff",	ImgToolsXObj::m_audioOff,	0, 0,	400 },
	{ "secondaryError",	ImgToolsXObj::m_secondaryError,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

ImgToolsXObject::ImgToolsXObject(ObjectType ObjectType) :Object<ImgToolsXObject>("IMGTools") {
	_objType = ObjectType;
}

void ImgToolsXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		ImgToolsXObject::initMethods(xlibMethods);
		ImgToolsXObject *xobj = new ImgToolsXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void ImgToolsXObj::close(ObjectType type) {
	if (type == kXObj) {
		ImgToolsXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

XOBJSTUBNR(ImgToolsXObj::m_dispose)
// Not in the DLL
XOBJSTUB(ImgToolsXObj::m_readIMG, 0)
XOBJSTUB(ImgToolsXObj::m_IMGToStage, 0)
XOBJSTUB(ImgToolsXObj::m_audioOn, 1)
XOBJSTUB(ImgToolsXObj::m_audioOff, 1)
XOBJSTUB(ImgToolsXObj::m_secondaryError, 0)

typedef Common::SharedPtr<Graphics::ManagedSurface> SurfacePtr;

static const int kMaxIndex = 128;

static ImgToolsXObject *getMe() {
	return static_cast<ImgToolsXObject *>(g_lingo->_state->me.u.obj);
}

SurfacePtr ImgToolsXObj::loadImage(const Common::String &name) {
	Common::Path path = findPath(name);
	Common::File file;
	Image::BitmapDecoder decoder;
	if (path.empty() || !file.open(path) || !decoder.loadStream(file) || !decoder.getSurface()) {
		debugC(1, kDebugXObj, "ImgToolsXObj: can't load '%s'", name.c_str());
		return SurfacePtr();
	}

	const Graphics::Surface *src = decoder.getSurface();
	SurfacePtr image(new Graphics::ManagedSurface(src->w, src->h, g_director->getStage()->getSurface()->format));

	uint32 colors[256];
	const bool indexed = src->format.bytesPerPixel == 1;
	if (indexed) {
		const Graphics::Palette &palette = decoder.getPalette();
		for (uint i = 0; i < 256; i++) {
			byte r = 0, g = 0, b = 0;
			if (i < palette.size())
				palette.get(i, r, g, b);
			colors[i] = g_director->_wm->findBestColor(r, g, b);
		}
	}

	for (int y = 0; y < src->h; y++) {
		for (int x = 0; x < src->w; x++) {
			uint32 color = src->getPixel(x, y);
			if (indexed) {
				color = colors[color];
			} else {
				byte r, g, b;
				src->format.colorToRGB(color, r, g, b);
				color = g_director->_wm->findBestColor(r, g, b);
			}
			image->setPixel(x, y, color);
		}
	}
	return image;
}

void ImgToolsXObj::drawImage(const Graphics::ManagedSurface &image, const Common::Rect &rect) {
	Window *stage = g_director->getStage();
	if (rect.width() == image.w && rect.height() == image.h) {
		stage->getSurface()->simpleBlitFrom(image, Common::Point(rect.left, rect.top));
	} else {
		Common::ScopedPtr<Graphics::ManagedSurface> scaled(image.scale(rect.width(), rect.height()));
		stage->getSurface()->simpleBlitFrom(*scaled, Common::Point(rect.left, rect.top));
	}
	stage->setDirty(true);
	g_director->draw();
}

// The game gives some pictures a right and bottom that are smaller than the
// left and top. Those are drawn in their own size.
static Common::Rect makeRect(int left, int top, int right, int bottom, const Graphics::ManagedSurface &image) {
	if (right <= left || bottom <= top)
		return Common::Rect(left, top, left + image.w, top + image.h);
	return Common::Rect(left, top, right, bottom);
}

void ImgToolsXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	getMe()->_images = Common::SharedPtr<ImgToolsXObject::ImageMap>(new ImgToolsXObject::ImageMap());
	g_lingo->push(g_lingo->_state->me);
}

void ImgToolsXObj::m_doesIMGExist(int nargs) {
	Common::String name = g_lingo->pop().asString();
	g_lingo->push(Datum(findPath(name).empty() ? 0 : 1));
}

void ImgToolsXObj::m_readIMGToStage(int nargs) {
	Common::String name = g_lingo->pop().asString();
	int bottom = g_lingo->pop().asInt();
	int right = g_lingo->pop().asInt();
	int top = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();
	int flag = g_lingo->pop().asInt();
	if (flag & 0x70)
		warning("STUB: ImgToolsXObj::m_readIMGToStage: transition 0x%x", flag);

	SurfacePtr image = loadImage(name);
	if (image)
		drawImage(*image, makeRect(left, top, right, bottom, *image));
	g_lingo->push(Datum(image ? 1 : 0));
}

void ImgToolsXObj::m_readIMGToIndex(int nargs) {
	Common::String name = g_lingo->pop().asString();
	int index = g_lingo->pop().asInt();
	SurfacePtr image;
	if (index >= 0 && index < kMaxIndex)
		image = loadImage(name);
	if (image)
		(*getMe()->_images)[index] = image;
	g_lingo->push(Datum(image ? 1 : 0));
}

void ImgToolsXObj::m_dumpIndex(int nargs) {
	int index = g_lingo->pop().asInt();
	getMe()->_images->erase(index);
	g_lingo->push(Datum(1));
}

void ImgToolsXObj::m_dumpAll(int nargs) {
	getMe()->_images->clear();
	g_lingo->push(Datum(1));
}

void ImgToolsXObj::m_xferIndexToStage(int nargs) {
	int index = g_lingo->pop().asInt();
	int bottom = g_lingo->pop().asInt();
	int right = g_lingo->pop().asInt();
	int top = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();
	g_lingo->pop();	// flag

	SurfacePtr image = getMe()->_images->getValOrDefault(index);
	if (image)
		drawImage(*image, makeRect(left, top, right, bottom, *image));
	g_lingo->push(Datum(image ? 1 : 0));
}

void ImgToolsXObj::m_saveStage(int nargs) {
	SurfacePtr saved(new Graphics::ManagedSurface());
	saved->copyFrom(*g_director->getStage()->getSurface());
	getMe()->_savedStage = saved;
	g_lingo->push(Datum(1));
}

void ImgToolsXObj::m_restoreStage(int nargs) {
	ImgToolsXObject *me = getMe();
	if (!me->_savedStage) {
		g_lingo->push(Datum(0));
		return;
	}
	drawImage(*me->_savedStage, Common::Rect(me->_savedStage->w, me->_savedStage->h));
	me->_savedStage.reset();
	g_lingo->push(Datum(1));
}

// Both are about other programs' windows covering the stage
void ImgToolsXObj::m_wasFocusLost(int nargs) {
	g_lingo->push(Datum(0));
}

void ImgToolsXObj::m_checkRedraw(int nargs) {
	g_lingo->push(Datum(0));
}

} // End of namespace Director
