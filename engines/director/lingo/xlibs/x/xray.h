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

#ifndef DIRECTOR_LINGO_XLIBS_XRAY_H
#define DIRECTOR_LINGO_XLIBS_XRAY_H

#include "common/ptr.h"
#include "common/rect.h"

namespace Graphics {
class ManagedSurface;
}

namespace Director {

class XRayXObject : public Object<XRayXObject> {
public:
	XRayXObject(ObjectType objType);

	static const int kNumExitRects = 16;	// 0 is not used

	typedef Common::SharedPtr<Graphics::ManagedSurface> SurfacePtr;

	void hideCursor(bool hide);
	void eraseWindow();
	void drawWindow(const Graphics::ManagedSurface &content, const Common::Point &pos);
	void reset();
	void scan(const Common::Point &mouse);
	void drawScan();
	void startZoom(const Common::Point &mouse);
	void drawOpening();
	void drawZoom(const Common::Point &mouse);

	// Shared, because a factory instance is cloned by value.
	SurfacePtr _hidden;		// the picture seen through the scanner
	SurfacePtr _zoomed;		// the same, twice the size
	SurfacePtr _background;	// the view of the room without the window
	SurfacePtr _scan[10];
	SurfacePtr _enhance[2];
	SurfacePtr _zoom[4];

	Common::Rect _exitRects[kNumExitRects];
	int _verticalOffset = 0;

	int _sequence = 0;		// 0 = scanning, 1 = zooming in, 2 = zoomed in
	bool _cursorHidden = false;
	Common::Rect _window;	// what is drawn on the stage
	Common::Point _scanPos;
	Common::Point _zoomPos;
	Common::Point _zoomSource;
	int _lines = 0;			// sharp lines while zooming in
};

namespace XRayXObj {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_dispose(int nargs);
void m_initOverlays(int nargs);
void m_freeOverlays(int nargs);
void m_loadHidden(int nargs);
void m_unloadHidden(int nargs);
void m_addExitRect(int nargs);
void m_clearExitRect(int nargs);
void m_clearAllExitRects(int nargs);
void m_setVerticalOffset(int nargs);
void m_doIt(int nargs);
void m_whichSequence(int nargs);
void m_removeScanWindow(int nargs);
void m_audioOn(int nargs);
void m_audioOff(int nargs);
void m_secondaryError(int nargs);

} // End of namespace XRayXObj

} // End of namespace Director

#endif
