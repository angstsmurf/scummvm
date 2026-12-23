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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_ANIMGIF_H
#define DIRECTOR_LINGO_XTRAS_CAST_ANIMGIF_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/rect.h"
#include "common/str.h"

#include "director/castmember/castmember.h"

namespace Director {

class XtraCastMember;

namespace AnimGif {

struct Frame {
	Common::Rect rect;		// place on the canvas
	uint32 delay = 10;		// ms
	bool restore = true;	// clear the previous frame's area first
	bool transparent = false;
	byte transparentIndex = 0;
	Common::Array<byte> pixels;		// palette indices, rect.width() per row
	Common::Array<uint32> palette;	// 0xRRGGBB, 256 entries
};

struct Image {
	int width = 0, height = 0;
	byte background = 0;
	Common::Array<Frame> frames;
};

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);
bool decode(const Common::Array<byte> &data, Image &image);

} // End of namespace AnimGif

// "animGif" member of the Animated GIF Asset Xtra (D7+).
//
// The GIF file is the member's XMED child; a linked member reads the file
// named by its fileName instead. The xtra data is big-endian uint32:
//   size (52), version (1), 0, 1, linked, directToStage, playbackMode,
//   fixedRate, regPoint x, regPoint y, centerRegPoint, width, height
//
// Behaviour follows AnimGif80.x32. Each sprite plays on its own, always
// loops (the GIF's loop count is not read), and moves on by one frame at
// most each time the stage is drawn.
class AnimGifCastMember : public CastMember {
public:
	AnimGifCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	AnimGifCastMember(Cast *cast, uint16 castId, AnimGifCastMember &source);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new AnimGifCastMember(cast, castId, *this)); }

	void load() override;
	bool isModified() override;
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;
	bool hasOwnColors() override { return true; }
	bool canTransform() const override { return true; }
	bool getOwnBackColor(uint32 &color, Channel *channel = nullptr) override;

	Common::Point getRegistrationOffset() override { return getRegPoint(); }
	Common::Point getRegistrationOffset(int16 currentWidth, int16 currentHeight) override;
	Common::Point getRegPoint() override;
	void setRegPoint(const Common::Point &point) override;

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;
	bool callSpriteMethod(Channel *channel, const Common::String &name, const Common::Array<Datum> &args, Datum &result) override;

	Common::String formatInfo() override;

private:
	enum PlaybackMode {
		kPlaybackNormal = 0,	// the delays of the GIF
		kPlaybackFixed = 1,		// fixedRate frames per second
		kPlaybackLockStep = 2	// a GIF frame per score frame
	};

	// What a sprite shows
	struct Player {
		Score *score = nullptr;
		uint frame = 0;
		bool paused = false;
		bool drawn = false;		// frame is on the canvas
		uint32 nextTime = 0;
		uint32 lastStep = 0;
		Common::Array<byte> canvas;	// indices into the frame's palette
		int ink = -1;
		uint32 backColor = 0;
	};

	bool loadLinkedFile();
	bool setImage(const Common::Array<byte> &data);
	Player &getPlayer(Channel *channel);
	bool isDue(const Player &player) const;
	void startTimer(Player &player) const;
	void drawFrame(Player &player) const;
	uint32 mapColor(uint32 rgb);
	void updateColors();

	AnimGif::Image _image;
	bool _linked = false;
	bool _directToStage = false;
	int _playbackMode = kPlaybackNormal;
	int _fixedRate = 15;
	bool _centerRegPoint = true;
	Common::Point _regPoint;

	Common::HashMap<Channel *, Player> _players;

	// Screen colours, matched against _builtPalette when that is 8-bit
	Common::HashMap<uint32, uint32> _colors;
	byte _builtPalette[768];
	bool _colorsValid = false;
	uint32 _keyColor = 0;	// no pixel has it: Background Transparent ink drops it
};

} // End of namespace Director

#endif
