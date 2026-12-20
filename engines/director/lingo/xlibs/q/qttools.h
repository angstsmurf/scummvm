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

#ifndef DIRECTOR_LINGO_XLIBS_QTTOOLS_H
#define DIRECTOR_LINGO_XLIBS_QTTOOLS_H

#include "common/ptr.h"
#include "common/rect.h"

namespace Graphics {
class ManagedSurface;
}

namespace Video {
class QuickTimeDecoder;
}

namespace Director {

class QTToolsXObject : public Object<QTToolsXObject> {
public:
	QTToolsXObject(ObjectType objType);

	void showFrame();
	void seek(int time);
	void select(int start, int end);

	// Shared, because a factory instance is cloned by value.
	Common::SharedPtr<Video::QuickTimeDecoder> _video;
	Common::SharedPtr<Graphics::ManagedSurface> _background;
	Common::Point _backgroundPos;
	Common::Point _pos;
	int _rate = 100;
	int _segmentStart = 0;
	int _segmentEnd = 0;
	bool _playing = false;
};

namespace QTToolsXObj {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_dispose(int nargs);
void m_prepMovie(int nargs);
void m_saveBackground(int nargs);
void m_restoreBackground(int nargs);
void m_setMovieRate(int nargs);
void m_getMovieTimeScale(int nargs);
void m_getMovieDuration(int nargs);
void m_getMovieFrameCount(int nargs);
void m_goToSegmentBeginning(int nargs);
void m_goToSegmentEnd(int nargs);
void m_goToMovieFrame(int nargs);
void m_goToMovieTime(int nargs);
void m_selectMovieSegmentFrames(int nargs);
void m_selectMovieSegmentTime(int nargs);
void m_selectEntireMovie(int nargs);
void m_setMovieVolume(int nargs);
void m_moveMovie(int nargs);
void m_updateMovieDisplay(int nargs);
void m_playMovie(int nargs);
void m_pauseMovie(int nargs);
void m_isMovieDone(int nargs);
void m_chugMovie(int nargs);
void m_releaseMovie(int nargs);
void m_audioOn(int nargs);
void m_audioOff(int nargs);
void m_secondaryError(int nargs);

} // End of namespace QTToolsXObj

} // End of namespace Director

#endif
