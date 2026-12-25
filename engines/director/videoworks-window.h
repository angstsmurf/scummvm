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

#ifndef DIRECTOR_VIDEOWORKS_WINDOW_H
#define DIRECTOR_VIDEOWORKS_WINDOW_H

#include "graphics/managed_surface.h"
#include "graphics/macgui/macwindow.h"

namespace Director {

// The window that the actions "windowtitle", "windowstyle" and "display cast"
// of VideoWorks II movies open above the stage. It shows a cast member, which
// can be scrolled. The addresses are those of the "Touring Engine" 3.8.
class VideoWorksWindow : public Graphics::MacWindow {
public:
	VideoWorksWindow(int id, Graphics::MacWindowManager *wm, Graphics::MacWindow *stage, const Common::String *infoFormats);

	void setStyle(int proc, bool hasInfo, bool hasGoAway, const int *infoNumbers);
	void setWindowTitle(const Common::String &title);
	void displayCast(int castId);
	// Shows the window at the place of a sprite
	void showAt(const Common::Rect &rect);
	void hide();

	bool draw(Graphics::ManagedSurface *g, bool forceRedraw = false) override;
	bool draw(bool forceRedraw = false) override { return false; }
	bool processEvent(Common::Event &event) override;
	bool isDirty() override { return _contentIsDirty; }
	Common::Rect getLastDrawnArea() override { return _dims; }
	const Common::Rect &getInnerDimensions() override { return _port; }

private:
	enum Part {
		kPartNone,
		kPartLineBack,
		kPartLineForward,
		kPartPageBack,
		kPartPageForward,
		kPartThumb
	};

	struct ScrollBar {
		Common::Rect rect;
		int value = 0;
		int max = 0;
		int page = 0;
		int line = 0;
	};

	void setPort(const Common::Rect &port);
	void layOut();
	void updateLimits();
	void updateContent();

	int getThumbPos(bool vertical, int value) const;
	Common::Rect getThumbRect(bool vertical, int pos) const;
	Part findPart(bool vertical, const Common::Point &pos) const;
	void scroll(bool vertical, int value);

	void drawFrame(Graphics::ManagedSurface *g);
	void drawInfo(Graphics::ManagedSurface *g);
	void drawScrollBar(Graphics::ManagedSurface *g, bool vertical);
	void drawGlyph(Graphics::ManagedSurface *g, const char *const *glyph, int x, int y, bool filled);

	bool waitForEvent(Common::Event &event);
	void redraw();
	void drawOutline(const Common::Rect &port, bool growing);
	void trackCloseBox();
	void trackScrollBar(bool vertical, const Common::Point &pos);
	void trackThumb(bool vertical, const Common::Point &pos);
	void trackMove(const Common::Point &pos);
	void trackGrow(const Common::Point &pos);

	Graphics::MacWindow *_stage;
	Common::String _infoFormats[3];

	Common::Rect _port;		// What is inside the frame
	Common::Rect _content;	// The part of it that shows the cast member
	Graphics::ManagedSurface _contentSurface;
	int _castId;

	bool _hasScrollBars;
	bool _hasInfo;
	bool _hasGoAway;
	Common::String _windowTitle;
	Common::String _info[3];

	ScrollBar _bars[2];		// horizontal, vertical

	// What the mouse is doing
	bool _closeBoxPressed;
	Part _pressedPart;
	bool _pressedVertical;
	int _thumbOutline;
	bool _buttonDown;
};

} // End of namespace Director

#endif
