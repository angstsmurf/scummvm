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

#ifndef DIRECTOR_VIDEOCONTROLLER_H
#define DIRECTOR_VIDEOCONTROLLER_H

#include "common/array.h"
#include "common/rect.h"

namespace Common {
struct Event;
}

namespace Graphics {
class ManagedSurface;
}

namespace Director {

class Channel;
class DigitalVideoCastMember;
class Window;

// The QuickTime control bars of the digital videos in a window, shown for
// direct-to-stage members with "the controller of member" on. A bar is not a
// part of its sprite: it lies below the picture, on top of everything else,
// and its clicks never reach Lingo.
class VideoControllers {
public:
	VideoControllers(Window *window) : _window(window) {}

	// Draw the bars that changed, or that the last update drew over, and
	// clear the place of the ones that are gone
	void render(Graphics::ManagedSurface *target, bool force);

	// Returns true when a bar used the event
	bool processEvent(const Common::Event &event);

private:
	enum Part {
		kPartNone,
		kPartSpeaker,
		kPartPlay,
		kPartSlider,
		kPartStepBack,
		kPartStepForward
	};

	// Everything the look of a bar depends on
	struct Bar {
		Common::Rect rect;
		Common::Rect popup;	// the volume slider, empty when closed
		int thumb;		// left edge of the slider's thumb, from the bar's left edge
		byte volume;
		bool playing;
		Part pressed;
		int missingSpeaker;	// width of the speaker button a silent movie lacks

		bool operator==(const Bar &b) const {
			return rect == b.rect && popup == b.popup && thumb == b.thumb && volume == b.volume &&
				playing == b.playing && pressed == b.pressed && missingSpeaker == b.missingSpeaker;
		}
	};

	static DigitalVideoCastMember *getVideo(Channel *channel);
	static bool windowsLook();
	static Common::Rect getBarRect(Channel *channel);
	static int getMissingSpeakerWidth(DigitalVideoCastMember *video);
	static Part getPart(Channel *channel, const Common::Point &pos);

	Bar getBar(uint channelId);
	void draw(Graphics::ManagedSurface *target, const Bar &bar);
	void drawWindowsBar(Graphics::ManagedSurface *target, const Bar &bar);
	void drawMacBar(Graphics::ManagedSurface *target, const Bar &bar);
	void drawPopup(Graphics::ManagedSurface *target, const Bar &bar);

	void press(uint channelId, Part part, const Common::Point &pos);
	void drag(const Common::Point &pos);
	void release(const Common::Point &pos);
	void step(DigitalVideoCastMember *video, int direction);

	Window *_window;
	Common::Array<Bar> _drawn;	// what is on the screen now

	uint _pressedChannel = 0;
	Part _pressedPart = kPartNone;
	double _oldRate = 0.0;
	uint _oldTime = 0;
	byte _oldVolume = 0;
	int _popupTop = 0;
	uint32 _nextStep = 0;
};

} // End of namespace Director

#endif
