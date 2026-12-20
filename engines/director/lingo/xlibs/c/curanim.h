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

#ifndef DIRECTOR_LINGO_XLIBS_CURANIM_H
#define DIRECTOR_LINGO_XLIBS_CURANIM_H

namespace Director {

class CurAnimXObject : public Object<CurAnimXObject> {
public:
	CurAnimXObject(ObjectType objType);

	static const int kNumRects = 16;	// 0 is not used

	struct CursorRect {
		int type = 0;
		int left = 0;
		int top = 0;
		int right = 0;
		int bottom = 0;
	};

	CursorRect _rects[kNumRects];
	int _shown = -1;
};

namespace CurAnimXObj {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_dispose(int nargs);
void m_initCursors(int nargs);
void m_freeCursors(int nargs);
void m_addRect(int nargs);
void m_clearRect(int nargs);
void m_clearAllRects(int nargs);
void m_cursorOn(int nargs);
void m_cursorOff(int nargs);
void m_systemCursorOn(int nargs);
void m_systemCursorOff(int nargs);
void m_doIt(int nargs);
void m_audioOn(int nargs);
void m_audioOff(int nargs);
void m_secondaryError(int nargs);

} // End of namespace CurAnimXObj

} // End of namespace Director

#endif
