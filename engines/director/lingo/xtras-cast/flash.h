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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_FLASH_H
#define DIRECTOR_LINGO_XTRAS_CAST_FLASH_H

#ifdef USE_RUFFLE

#include "common/array.h"
#include "common/events.h"
#include "common/hashmap.h"
#include "common/str.h"

#include "director/castmember/castmember.h"

namespace Director {

class XtraCastMember;
struct FlashInstance;

namespace Flash {

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);
// An empty member, as made by new(#flash)
CastMember *createEmptyCastMember(Cast *cast, uint16 castId);
// Setting the fileName of a member to a SWF file turns it into a Flash
// member, as importing the file does in Director (Egypt sets it on a
// new(#bitmap) member). Returns the member that takes its place, or
// nullptr when the file is no SWF or the member already plays Flash.
CastMember *replaceForFile(Cast *cast, uint16 castId, CastMember *member, const Common::String &fileName);

// Called from the score loop: advances the Flash sprites of the score by
// the time passed, redraws the changed ones and hands their getURL
// requests to the sprites' behaviors
void updateScore(Score *score, bool &redraw, bool canRunLingo);
// Mouse events over a Flash sprite go to its player as well
void processMouseEvent(Score *score, const Common::Event &event);
// Keys go to the players of every Flash sprite on the stage
void processKeyEvent(Score *score, const Common::Event &event);

} // End of namespace Flash

// "flash" asset Xtra member (Flash Asset Xtra, D6 to D8.5), played with
// Ruffle. The SWF is the member's XMED child: u32 size, u32 1, u32 SWF
// length, then the SWF; a linked member reads the SWF file named by its
// fileName instead. The xtra data is an 'FLSH' block:
//   0x24 regPoint v, 0x28 regPoint h,
//   0x2c rect top, 0x30 left, 0x34 bottom, 0x38 right
// Each sprite of the member plays on its own player, as in Director.
class FlashCastMember : public CastMember {
public:
	FlashCastMember(Cast *cast, uint16 castId);
	FlashCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	FlashCastMember(Cast *cast, uint16 castId, FlashCastMember &source);
	~FlashCastMember() override;

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new FlashCastMember(cast, castId, *this)); }

	void load() override;
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;
	bool hasOwnColors() override { return true; }
	// These inks leave out the background of the movie, the others draw it
	// all as with Copy. Measured in Director 8.0 for Windows.
	static bool drawsTransparent(InkType ink) {
		return ink == kInkTypeTransparent || ink == kInkTypeBackgndTrans || ink == kInkTypeBlend;
	}
	InkType getDrawnInk(InkType ink) override { return drawsTransparent(ink) ? kInkTypeBackgndTrans : kInkTypeCopy; }
	const Graphics::Surface *getSpriteAlpha(Channel *channel) override;
	Common::Point getRegistrationOffset() override { return _regPoint; }
	Common::Point getRegistrationOffset(int16 currentWidth, int16 currentHeight) override;
	Common::Point getRegPoint() override { return _regPoint; }

	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool callSpriteMethod(Channel *channel, const Common::String &name, const Common::Array<Datum> &args, Datum &result) override;
	bool getSpriteProp(Channel *channel, const Common::String &name, Datum &result) override;
	bool setSpriteProp(Channel *channel, const Common::String &name, const Datum &value) override;

	Common::String formatInfo() override;

	// Engine side, see Flash::updateScore()
	bool tick(Score *score, Channel *channel);
	void dispatchUrls(Score *score, Channel *channel, int spriteNum);
	void mouseEvent(Channel *channel, const Common::Event &event);
	void keyEvent(Channel *channel, const Common::Event &event);
	void beginPass();
	void endPass(Score *score);

private:
	// Member settings like directToStage, kept without changing playback
	Common::HashMap<Common::String, Datum, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _settings;
	FlashInstance *getInstance(Channel *channel, bool create = true);
	void freeInstance(FlashInstance *inst);
	void render(FlashInstance *inst, Graphics::ManagedSurface *surf);
	bool loadLinkedSwf();
	void readMovieInfo();

	Common::Array<byte> _swf;
	Common::Point _regPoint;
	uint32 _swfWidth = 0, _swfHeight = 0;
	uint32 _frameCount = 1;
	double _frameRate = 12.0;
	Common::Array<FlashInstance *> _instances;
};

} // End of namespace Director

#endif // USE_RUFFLE

#endif
