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

#ifndef DIRECTOR_LINGO_XLIBS_VOYAGERCD_H
#define DIRECTOR_LINGO_XLIBS_VOYAGERCD_H

namespace Director {

namespace VoyagerCDXCMD {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_CDOpen(int nargs);
void m_CDPlay(int nargs);
void m_CDPause(int nargs);
void m_CDStop(int nargs);
void m_CDSearch(int nargs);
void m_CDSearchTrack(int nargs);
void m_CDStatus(int nargs);
void m_CDElapsed(int nargs);
void m_CDElapsedTrack(int nargs);
void m_CDReadTOC(int nargs);
void m_CDTOCLines(int nargs);
void m_CDName(int nargs);

} // End of namespace VoyagerCDXCMD

} // End of namespace Director

#endif
