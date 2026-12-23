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

#include "common/macresman.h"
#include "common/system.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/managed_surface.h"
#include "video/smk_decoder.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/window.h"
#include "director/castmember/palette.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/d/divsmack.h"

/**************************************************
 *
 * USED IN:
 * Winnie the Pooh Preschool
 *
 **************************************************/

/*
-- xtra DIVSmack
new object me
SmackRegister object me, string key
SmackOpen object me, string filename
SmackClose object me
SmackSetTransparent object me, integer trueOrFalse
SmackSetTransparentColourIndex object me, integer index
SmackSetPalette object me, member palette
SmackSetPosition object me, integer x, integer y
SmackGetNumFrames object me
SmackGetFrameNum object me
SmackGoFrame object me, integer frame
SmackSetVolume object me, integer volume
SmackMaintenance object me
 */

/**************************************************
 The movie plays a video by calling SmackMaintenance in a loop. Each call
 shows at most one frame, straight on the screen: the stage's own picture is
 left alone, so Director's next redraw removes the video. A transparent video
 is drawn over the current picture of the stage.

 SmackGetFrameNum gives the frame that will be shown next, counted from 0. It
 goes back to 0 when the last frame has been on the screen for its full time.

 The details follow the code of the Mac Xtra.
 **************************************************/

namespace Director {

const char *const DIVSmackXtra::xlibName = "DIVSmack";
const XlibFileDesc DIVSmackXtra::fileNames[] = {
	{ "DIVSmack",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",							DIVSmackXtra::m_new,							0, 0,	500 },
	{ "SmackRegister",					DIVSmackXtra::m_SmackRegister,					1, 1,	500 },
	{ "SmackOpen",						DIVSmackXtra::m_SmackOpen,						1, 1,	500 },
	{ "SmackClose",						DIVSmackXtra::m_SmackClose,						0, 0,	500 },
	{ "SmackSetTransparent",			DIVSmackXtra::m_SmackSetTransparent,			1, 1,	500 },
	{ "SmackSetTransparentColourIndex",	DIVSmackXtra::m_SmackSetTransparentColourIndex,	1, 1,	500 },
	{ "SmackSetPalette",				DIVSmackXtra::m_SmackSetPalette,				1, 1,	500 },
	{ "SmackSetPosition",				DIVSmackXtra::m_SmackSetPosition,				2, 2,	500 },
	{ "SmackGetNumFrames",				DIVSmackXtra::m_SmackGetNumFrames,				0, 0,	500 },
	{ "SmackGetFrameNum",				DIVSmackXtra::m_SmackGetFrameNum,				0, 0,	500 },
	{ "SmackGoFrame",					DIVSmackXtra::m_SmackGoFrame,					1, 1,	500 },
	{ "SmackSetVolume",					DIVSmackXtra::m_SmackSetVolume,					1, 1,	500 },
	{ "SmackMaintenance",				DIVSmackXtra::m_SmackMaintenance,				0, 0,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};


DIVSmackXtraObject::DIVSmackXtraObject(ObjectType objType) : Object<DIVSmackXtraObject>("DIVSmack") {
	_objType = objType;
	_video = nullptr;
	_transparent = false;
	_transparentIndex = 0;
	_hasRemapPalette = false;
	memset(_remapPalette, 0, sizeof(_remapPalette));
	memset(_remap, 0, sizeof(_remap));
	_lastFrameShown = false;
	_done = false;
	_lastFrameTime = 0;
}

DIVSmackXtraObject::DIVSmackXtraObject(const DIVSmackXtraObject &obj) : Object<DIVSmackXtraObject>(obj) {
	_objType = obj.getObjType();
	// Every instance opens its own video
	_video = nullptr;
	_pos = obj._pos;
	_transparent = obj._transparent;
	_transparentIndex = obj._transparentIndex;
	_hasRemapPalette = false;
	memset(_remapPalette, 0, sizeof(_remapPalette));
	memset(_remap, 0, sizeof(_remap));
	_lastFrameShown = false;
	_done = false;
	_lastFrameTime = 0;
}

DIVSmackXtraObject::~DIVSmackXtraObject() {
	closeVideo();
}

bool DIVSmackXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DIVSmackXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DIVSmackXtra::xlibName);
	warning("DIVSmackXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

// The position and the transparency are kept for the next video
void DIVSmackXtraObject::closeVideo() {
	delete _video;
	_video = nullptr;
	_picture.free();
	_hasRemapPalette = false;
	_lastFrameShown = false;
	_done = false;
}

int DIVSmackXtraObject::getFrameNum() const {
	if (!_video || _done)
		return 0;
	// getCurFrame() is the last decoded frame, or -1
	return _lastFrameShown ? _video->getCurFrame() : _video->getCurFrame() + 1;
}

void DIVSmackXtraObject::setRemapPalette(const byte *palette, uint count) {
	memset(_remapPalette, 0, sizeof(_remapPalette));
	memcpy(_remapPalette, palette, MIN<uint>(count, 256) * 3);
	_hasRemapPalette = true;
	if (_video && _video->getCurFrame() >= 0)
		updateRemap();
}

// SmackColorRemap: the nearest colour, searching from the video's own index on
void DIVSmackXtraObject::updateRemap() {
	const byte *videoPalette = _video->getPalette();

	for (uint i = 0; i < 256; i++) {
		_remap[i] = i;
		if (!_hasRemapPalette || !videoPalette)
			continue;

		const byte *src = videoPalette + i * 3;
		const byte *same = _remapPalette + i * 3;
		if ((src[0] >> 2) == (same[0] >> 2) && (src[1] >> 2) == (same[1] >> 2) && (src[2] >> 2) == (same[2] >> 2))
			continue;

		uint best = 0xffffffff;
		for (uint j = 0; j < 256 && best; j++) {
			uint index = (i + j) & 0xff;
			const byte *dst = _remapPalette + index * 3;
			int r = dst[0] - src[0], g = dst[1] - src[1], b = dst[2] - src[2];
			uint distance = r * r + g * g + b * b;
			if (distance < best) {
				best = distance;
				_remap[i] = index;
			}
		}
	}
}

void DIVSmackXtraObject::drawFrame(const Graphics::Surface &frame) {
	Graphics::ManagedSurface *stage = g_director->getCurrentWindow()->getSurface();
	Common::Rect area(_pos.x, _pos.y, _pos.x + frame.w, _pos.y + frame.h);
	area.clip(Common::Rect(stage->w, stage->h));

	_picture.free();
	if (area.isEmpty())
		return;

	const Graphics::PixelFormat &format = stage->format;
	_picture.create(area.width(), area.height(), format);
	_picturePos = Common::Point(area.left, area.top);

	// The video holds indices into the screen's palette
	uint32 colors[256];
	const byte *palette = g_director->getPalette();
	for (uint i = 0; i < 256; i++) {
		if (format.bytesPerPixel == 1)
			colors[i] = i;
		else if (i < g_director->getPaletteColorCount())
			colors[i] = format.RGBToColor(palette[i * 3], palette[i * 3 + 1], palette[i * 3 + 2]);
		else
			colors[i] = format.RGBToColor(0, 0, 0);
	}

	for (int y = 0; y < _picture.h; y++) {
		const byte *src = (const byte *)frame.getBasePtr(area.left - _pos.x, area.top - _pos.y + y);
		if (_transparent)
			memcpy(_picture.getBasePtr(0, y), stage->getBasePtr(area.left, area.top + y), _picture.w * format.bytesPerPixel);

		for (int x = 0; x < _picture.w; x++) {
			byte index = _remap[src[x]];
			if (!_transparent || index != _transparentIndex)
				_picture.setPixel(x, y, colors[index]);
		}
	}
}

void DIVSmackXtraObject::showPicture() {
	if (!_picture.getPixels())
		return;

	Common::Point origin = g_director->getCurrentWindow()->getAbsolutePos() + _picturePos;
	Common::Rect area(origin.x, origin.y, origin.x + _picture.w, origin.y + _picture.h);
	area.clip(Common::Rect(g_system->getWidth(), g_system->getHeight()));
	if (area.isEmpty())
		return;

	g_director->_wm->copyRectToScreen(_picture.getBasePtr(area.left - origin.x, area.top - origin.y),
		_picture.pitch, area.left, area.top, area.width(), area.height());
}

// The next maintain() shows this frame
void DIVSmackXtraObject::goToFrame(uint frame) {
	if (!_video || frame >= _video->getFrameCount())
		return;

	// Decode everything before it, as the frames build on each other
	if (frame == 0)
		_video->rewind();
	else
		_video->forceSeekToFrame(frame - 1);
	_lastFrameShown = false;
	_done = false;
}

void DIVSmackXtraObject::maintain() {
	if (!_video || _done)
		return;

	if (_lastFrameShown) {
		uint32 frameTime = (Common::Rational(1000) / _video->getFrameRate()).toInt();
		if (g_system->getMillis() - _lastFrameTime >= frameTime) {
			_done = true;
			return;
		}
	} else if (_video->getCurFrame() < 0 || _video->needsUpdate()) {
		if (!_video->isPlaying())
			_video->start();

		const Graphics::Surface *frame = _video->decodeNextFrame();
		if (frame) {
			if (_video->hasDirtyPalette() || _video->getCurFrame() <= 0)
				updateRemap();
			drawFrame(*frame);
		}
		if (!frame || _video->getCurFrame() >= (int)_video->getFrameCount() - 1) {
			_lastFrameShown = true;
			_lastFrameTime = g_system->getMillis();
		}
	}

	// ScummVM can redraw the whole window between two frames, so put the
	// picture back every time
	showPicture();
}

void DIVSmackXtra::open(ObjectType type, const Common::Path &path) {
	DIVSmackXtraObject::initMethods(xlibMethods);
	DIVSmackXtraObject *xobj = new DIVSmackXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DIVSmackXtra::close(ObjectType type) {
	DIVSmackXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DIVSmackXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// The licence key of the Smacker library
void DIVSmackXtra::m_SmackRegister(int nargs) {
	g_lingo->dropStack(nargs);
}

void DIVSmackXtra::m_SmackOpen(int nargs) {
	ARGNUMCHECK(1);
	Common::String filename = g_lingo->pop().asString();
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);

	me->closeVideo();

	Common::Path path = findPath(filename);
	Common::SeekableReadStream *stream = path.empty() ? nullptr : Common::MacResManager::openFileOrDataFork(path);
	if (!stream) {
		warning("DIVSmackXtra::m_SmackOpen: cannot open '%s'", filename.c_str());
		return;
	}

	Video::SmackerDecoder *video = new Video::SmackerDecoder();
	if (!video->loadStream(stream)) {
		warning("DIVSmackXtra::m_SmackOpen: cannot play '%s'", filename.c_str());
		delete video;
		return;
	}
	me->_video = video;
}

void DIVSmackXtra::m_SmackClose(int nargs) {
	ARGNUMCHECK(0);
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);
	me->closeVideo();
	// Have the stage's own picture copied to the screen again
	g_director->getCurrentWindow()->getMacWindow()->setContentDirty(true);
}

void DIVSmackXtra::m_SmackSetTransparent(int nargs) {
	ARGNUMCHECK(1);
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);
	me->_transparent = g_lingo->pop().asInt() != 0;
}

void DIVSmackXtra::m_SmackSetTransparentColourIndex(int nargs) {
	ARGNUMCHECK(1);
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);
	me->_transparentIndex = (byte)g_lingo->pop().asInt();
}

void DIVSmackXtra::m_SmackSetPalette(int nargs) {
	ARGNUMCHECK(1);
	Datum memberRef = g_lingo->pop();
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);

	CastMember *member = g_director->getCurrentMovie()->getCastMember(memberRef.asMemberID());
	if (!member || member->_type != kCastPalette) {
		warning("DIVSmackXtra::m_SmackSetPalette: %s is not a palette", memberRef.asString(true).c_str());
		return;
	}

	PaletteV4 *palette = g_director->getPalette(static_cast<PaletteCastMember *>(member)->getPaletteId());
	if (palette)
		me->setRemapPalette(palette->palette, palette->length);
}

void DIVSmackXtra::m_SmackSetPosition(int nargs) {
	ARGNUMCHECK(2);
	int y = g_lingo->pop().asInt();
	int x = g_lingo->pop().asInt();
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);
	me->_pos = Common::Point(x, y);
}

void DIVSmackXtra::m_SmackGetNumFrames(int nargs) {
	ARGNUMCHECK(0);
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);
	g_lingo->push(Datum(me->_video ? (int)me->_video->getFrameCount() : 0));
}

void DIVSmackXtra::m_SmackGetFrameNum(int nargs) {
	ARGNUMCHECK(0);
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);
	g_lingo->push(Datum(me->getFrameNum()));
}

void DIVSmackXtra::m_SmackGoFrame(int nargs) {
	ARGNUMCHECK(1);
	int frame = g_lingo->pop().asInt();
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);
	// Counted from 1 here
	me->goToFrame(frame > 0 ? frame - 1 : 0);
}

void DIVSmackXtra::m_SmackSetVolume(int nargs) {
	ARGNUMCHECK(1);
	int volume = g_lingo->pop().asInt();
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);
	// 0 to 65536
	if (me->_video)
		me->_video->setVolume(CLIP<int>(volume >> 8, 0, 255));
}

void DIVSmackXtra::m_SmackMaintenance(int nargs) {
	ARGNUMCHECK(0);
	DIVSmackXtraObject *me = static_cast<DIVSmackXtraObject *>(g_lingo->_state->me.u.obj);
	me->maintain();
}

} // End of namespace Director
