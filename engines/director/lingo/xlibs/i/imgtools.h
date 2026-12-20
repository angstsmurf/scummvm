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

#ifndef DIRECTOR_LINGO_XLIBS_IMGTOOLS_H
#define DIRECTOR_LINGO_XLIBS_IMGTOOLS_H

#include "common/hashmap.h"
#include "common/ptr.h"

namespace Graphics {
class ManagedSurface;
}

namespace Director {

class ImgToolsXObject : public Object<ImgToolsXObject> {
public:
	ImgToolsXObject(ObjectType objType);

	// Shared, because a factory instance is cloned by value.
	typedef Common::HashMap<int, Common::SharedPtr<Graphics::ManagedSurface> > ImageMap;
	Common::SharedPtr<ImageMap> _images;
	Common::SharedPtr<Graphics::ManagedSurface> _savedStage;
};

namespace ImgToolsXObj {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

// Loads a BMP file in the colours of the stage; null if it fails.
Common::SharedPtr<Graphics::ManagedSurface> loadImage(const Common::String &name);

// Draws a picture on the stage, scaled to the rect if needed.
void drawImage(const Graphics::ManagedSurface &image, const Common::Rect &rect);

void m_new(int nargs);
void m_dispose(int nargs);
void m_doesIMGExist(int nargs);
void m_readIMG(int nargs);
void m_IMGToStage(int nargs);
void m_readIMGToStage(int nargs);
void m_readIMGToIndex(int nargs);
void m_dumpIndex(int nargs);
void m_dumpAll(int nargs);
void m_xferIndexToStage(int nargs);
void m_saveStage(int nargs);
void m_restoreStage(int nargs);
void m_wasFocusLost(int nargs);
void m_checkRedraw(int nargs);
void m_audioOn(int nargs);
void m_audioOff(int nargs);
void m_secondaryError(int nargs);

} // End of namespace ImgToolsXObj

} // End of namespace Director

#endif
