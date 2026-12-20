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
#include "graphics/managed_surface.h"
#include "video/qt_decoder.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/q/qttools.h"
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
ISII   mPrepMovie, file, left, top
I      mSaveBackground
I      mRestoreBackground
II     mSetMovieRate, percent
I      mGetMovieTimeScale
I      mGetMovieDuration
I      mGetMovieFrameCount
I      mGoToSegmentBeginning
I      mGoToSegmentEnd
II     mGoToMovieFrame, frame
II     mGoToMovieTime, time
III    mSelectMovieSegmentFrames, start, end
III    mSelectMovieSegmentTime, start, end
I      mSelectEntireMovie
II     mSetMovieVolume, volume
III    mMoveMovie, left, top
I      mUpdateMovieDisplay
I      mPlayMovie
I      mPauseMovie
I      mIsMovieDone
I      mChugMovie
I      mReleaseMovie
I      mAudioOn
I      mAudioOff
I      mSecondaryError
 */

namespace Director {

const char *const QTToolsXObj::xlibName = "QTTools";
const XlibFileDesc QTToolsXObj::fileNames[] = {
	{ "QTTOOLS",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",	QTToolsXObj::m_new,	0, 0,	400 },
	{ "dispose",	QTToolsXObj::m_dispose,	0, 0,	400 },
	{ "prepMovie",	QTToolsXObj::m_prepMovie,	3, 3,	400 },
	{ "saveBackground",	QTToolsXObj::m_saveBackground,	0, 0,	400 },
	{ "restoreBackground",	QTToolsXObj::m_restoreBackground,	0, 0,	400 },
	{ "setMovieRate",	QTToolsXObj::m_setMovieRate,	1, 1,	400 },
	{ "getMovieTimeScale",	QTToolsXObj::m_getMovieTimeScale,	0, 0,	400 },
	{ "getMovieDuration",	QTToolsXObj::m_getMovieDuration,	0, 0,	400 },
	{ "getMovieFrameCount",	QTToolsXObj::m_getMovieFrameCount,	0, 0,	400 },
	{ "goToSegmentBeginning",	QTToolsXObj::m_goToSegmentBeginning,	0, 0,	400 },
	{ "goToSegmentEnd",	QTToolsXObj::m_goToSegmentEnd,	0, 0,	400 },
	{ "goToMovieFrame",	QTToolsXObj::m_goToMovieFrame,	1, 1,	400 },
	{ "goToMovieTime",	QTToolsXObj::m_goToMovieTime,	1, 1,	400 },
	{ "selectMovieSegmentFrames",	QTToolsXObj::m_selectMovieSegmentFrames,	2, 2,	400 },
	{ "selectMovieSegmentTime",	QTToolsXObj::m_selectMovieSegmentTime,	2, 2,	400 },
	{ "selectEntireMovie",	QTToolsXObj::m_selectEntireMovie,	0, 0,	400 },
	{ "setMovieVolume",	QTToolsXObj::m_setMovieVolume,	1, 1,	400 },
	{ "moveMovie",	QTToolsXObj::m_moveMovie,	2, 2,	400 },
	{ "updateMovieDisplay",	QTToolsXObj::m_updateMovieDisplay,	0, 0,	400 },
	{ "playMovie",	QTToolsXObj::m_playMovie,	0, 0,	400 },
	{ "pauseMovie",	QTToolsXObj::m_pauseMovie,	0, 0,	400 },
	{ "isMovieDone",	QTToolsXObj::m_isMovieDone,	0, 0,	400 },
	{ "chugMovie",	QTToolsXObj::m_chugMovie,	0, 0,	400 },
	{ "releaseMovie",	QTToolsXObj::m_releaseMovie,	0, 0,	400 },
	{ "audioOn",	QTToolsXObj::m_audioOn,	0, 0,	400 },
	{ "audioOff",	QTToolsXObj::m_audioOff,	0, 0,	400 },
	{ "secondaryError",	QTToolsXObj::m_secondaryError,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

QTToolsXObject::QTToolsXObject(ObjectType ObjectType) :Object<QTToolsXObject>("QTTools") {
	_objType = ObjectType;
}

void QTToolsXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		QTToolsXObject::initMethods(xlibMethods);
		QTToolsXObject *xobj = new QTToolsXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void QTToolsXObj::close(ObjectType type) {
	if (type == kXObj) {
		QTToolsXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

XOBJSTUBNR(QTToolsXObj::m_dispose)
XOBJSTUB(QTToolsXObj::m_getMovieFrameCount, 0)
// These do nothing in the DLL either
XOBJSTUB(QTToolsXObj::m_goToMovieFrame, 0)
XOBJSTUB(QTToolsXObj::m_selectMovieSegmentFrames, 0)
XOBJSTUB(QTToolsXObj::m_audioOn, 1)
XOBJSTUB(QTToolsXObj::m_audioOff, 1)
XOBJSTUB(QTToolsXObj::m_secondaryError, 0)

static QTToolsXObject *getMe() {
	return static_cast<QTToolsXObject *>(g_lingo->_state->me.u.obj);
}

void QTToolsXObject::showFrame() {
	if (!_video || !_video->needsUpdate())
		return;
	const Graphics::Surface *frame = _video->decodeNextFrame();
	if (!frame)
		return;

	Window *stage = g_director->getStage();
	Graphics::ManagedSurface *surface = stage->getSurface();
	Graphics::Surface *converted = nullptr;
	if (frame->format != surface->format) {
		converted = frame->convertTo(surface->format, _video->getPalette());
		frame = converted;
	}
	surface->simpleBlitFrom(*frame, _pos);
	if (converted) {
		converted->free();
		delete converted;
	}
	stage->setDirty(true);
	g_director->draw();
}

void QTToolsXObject::seek(int time) {
	if (_video)
		_video->seek(Audio::Timestamp(0, MAX(0, time), _video->getTimeScale()));
}

void QTToolsXObject::select(int start, int end) {
	_segmentStart = start;
	_segmentEnd = end;
	if (_video)
		_video->setEndTime(Audio::Timestamp(0, MAX(0, end), _video->getTimeScale()));
}

void QTToolsXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Returns 0 if the movie is ready to play
void QTToolsXObj::m_prepMovie(int nargs) {
	QTToolsXObject *me = getMe();
	int top = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();
	Common::String name = g_lingo->pop().asString();

	me->_playing = false;
	me->_video.reset();

	Common::Path path = findPath(name);
	Common::SharedPtr<Video::QuickTimeDecoder> video(new Video::QuickTimeDecoder());
	if (path.empty() || !video->loadFile(path)) {
		warning("QTToolsXObj::m_prepMovie: can't open '%s'", name.c_str());
		g_lingo->push(Datum(-1));
		return;
	}
	if (g_director->_pixelformat.bytesPerPixel == 1)
		video->setDitheringPalette(g_director->getPalette());

	me->_video = video;
	me->_pos = Common::Point(left, top);
	me->_rate = 100;
	me->_segmentStart = 0;
	me->_segmentEnd = video->getDuration().convertToFramerate(video->getTimeScale()).totalNumberOfFrames();
	g_lingo->push(Datum(0));
}

void QTToolsXObj::m_saveBackground(int nargs) {
	QTToolsXObject *me = getMe();
	if (me->_video) {
		Graphics::ManagedSurface *surface = g_director->getStage()->getSurface();
		me->_background = Common::SharedPtr<Graphics::ManagedSurface>(
			new Graphics::ManagedSurface(me->_video->getWidth(), me->_video->getHeight(), surface->format));
		me->_background->simpleBlitFrom(*surface, Common::Point(-me->_pos.x, -me->_pos.y));
		me->_backgroundPos = me->_pos;
	}
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_restoreBackground(int nargs) {
	QTToolsXObject *me = getMe();
	if (me->_background) {
		Window *stage = g_director->getStage();
		stage->getSurface()->simpleBlitFrom(*me->_background, me->_backgroundPos);
		stage->setDirty(true);
		g_director->draw();
		me->_background.reset();
	}
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_setMovieRate(int nargs) {
	QTToolsXObject *me = getMe();
	me->_rate = g_lingo->pop().asInt();
	if (me->_video && me->_playing)
		me->_video->setRate(Common::Rational(me->_rate, 100));
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_getMovieTimeScale(int nargs) {
	QTToolsXObject *me = getMe();
	g_lingo->push(Datum(me->_video ? (int)me->_video->getTimeScale() : 0));
}

void QTToolsXObj::m_getMovieDuration(int nargs) {
	QTToolsXObject *me = getMe();
	int duration = 0;
	if (me->_video)
		duration = me->_video->getDuration().convertToFramerate(me->_video->getTimeScale()).totalNumberOfFrames();
	g_lingo->push(Datum(duration));
}

void QTToolsXObj::m_goToSegmentBeginning(int nargs) {
	QTToolsXObject *me = getMe();
	me->seek(me->_segmentStart);
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_goToSegmentEnd(int nargs) {
	QTToolsXObject *me = getMe();
	me->seek(me->_segmentEnd);
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_goToMovieTime(int nargs) {
	int time = g_lingo->pop().asInt();
	getMe()->seek(time);
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_selectMovieSegmentTime(int nargs) {
	int end = g_lingo->pop().asInt();
	int start = g_lingo->pop().asInt();
	getMe()->select(start, end);
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_selectEntireMovie(int nargs) {
	QTToolsXObject *me = getMe();
	if (me->_video)
		me->select(0, me->_video->getDuration().convertToFramerate(me->_video->getTimeScale()).totalNumberOfFrames());
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_setMovieVolume(int nargs) {
	int volume = g_lingo->pop().asInt();
	QTToolsXObject *me = getMe();
	if (me->_video)
		me->_video->setVolume(CLIP(volume, 0, 255));
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_moveMovie(int nargs) {
	QTToolsXObject *me = getMe();
	me->_pos.y = g_lingo->pop().asInt();
	me->_pos.x = g_lingo->pop().asInt();
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_updateMovieDisplay(int nargs) {
	getMe()->showFrame();
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_playMovie(int nargs) {
	QTToolsXObject *me = getMe();
	if (me->_video) {
		if (me->_video->isPaused())
			me->_video->pauseVideo(false);
		if (!me->_video->isPlaying())
			me->_video->start();
		if (me->_rate != 100)
			me->_video->setRate(Common::Rational(me->_rate, 100));
		me->_playing = true;
	}
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_pauseMovie(int nargs) {
	QTToolsXObject *me = getMe();
	if (me->_video && me->_playing && !me->_video->isPaused())
		me->_video->pauseVideo(true);
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_isMovieDone(int nargs) {
	QTToolsXObject *me = getMe();
	g_lingo->push(Datum(me->_video && me->_playing && me->_video->endOfVideo() ? 1 : 0));
}

// The scripts call this in a loop until the movie ends
void QTToolsXObj::m_chugMovie(int nargs) {
	getMe()->showFrame();
	g_system->updateScreen();
	g_director->delayMillis(5);
	g_lingo->push(Datum(1));
}

void QTToolsXObj::m_releaseMovie(int nargs) {
	QTToolsXObject *me = getMe();
	me->_playing = false;
	me->_video.reset();
	g_lingo->push(Datum(1));
}

} // End of namespace Director
