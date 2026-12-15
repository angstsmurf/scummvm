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

#ifndef DIRECTOR_LINGO_XLIBS_G_GAMMAXOBJ_H
#define DIRECTOR_LINGO_XLIBS_G_GAMMAXOBJ_H

namespace Director {

class GammaXObject : public Object<GammaXObject> {
public:
	GammaXObject(ObjectType objType);
};

namespace GammaXObj {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_countDevices(int nargs);
void m_mainDevice(int nargs);
void m_deviceStatus(int nargs);
void m_deviceTop(int nargs);
void m_deviceBottom(int nargs);
void m_deviceLeft(int nargs);
void m_deviceRight(int nargs);
void m_whichGamma(int nargs);
void m_mainGamma(int nargs);
void m_countGammaTables(int nargs);
void m_gammaTableSize(int nargs);
void m_readGammaTable(int nargs);
void m_readOrigGammaTable(int nargs);
void m_writeGammaTable(int nargs);
void m_fadeAbs(int nargs);
void m_fadeRel(int nargs);
void m_reset(int nargs);
void m_dispose(int nargs);

} // End of namespace GammaXObj

} // End of namespace Director

#endif
