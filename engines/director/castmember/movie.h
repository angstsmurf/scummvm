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

#ifndef DIRECTOR_CASTMEMBER_MOVIE_H
#define DIRECTOR_CASTMEMBER_MOVIE_H

#include "director/castmember/filmloop.h"
#include "director/movie.h"

namespace Director {

struct LingoState;

class MovieCastMember : public FilmLoopCastMember {
public:
	MovieCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version);
	MovieCastMember(Cast *cast, uint16 castId, MovieCastMember &source);

	~MovieCastMember();

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new MovieCastMember(cast, castId, *this)); }

	Common::Array<Channel> *getSubChannels(Common::Rect &bbox, uint frame) override;
	void load() override;

	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;

	void update();
	// The sprite of the member left the stage
	void stop();
	bool isPlaying() const;

	// Map a host-stage mouse position into the linked movie's space and
	// send the event to its scripts. False if the linked movie takes no events.
	bool routeInputEvent(LEvent event, Common::Point hostPos, const Common::Rect &bbox, bool defer);

	// The host movie was told to go to a frame from a handler of the linked movie
	void hostWillGo();
	bool isDispatchingInput() const { return _dispatchingInput; }
	void runHostGo();
	void sendQueuedInput();
	Common::Point hostToLinked(Common::Point hostPos) const;
	bool hasQueuedInput() const;

	Common::String formatInfo() override;

	// A linked movie has no score of its own in the file: its member data
	// is all there is to write, and it is the same from D5 to D10
	bool canWriteCastData() override;

	bool _enableScripts;
	Movie *_linkedMovie;

	// The linked movie's own Lingo state, swapped onto the shared window
	// while it steps to isolate its go()/freeze from the host.
	LingoState *_embeddedLingoState = nullptr;
	Common::Array<LingoState *> _embeddedFrozenStates;

protected:
	uint32 savedFlags() const override;

private:
	// What the shared window holds for the host movie while the linked one runs
	struct HostContext {
		Movie *movie;
		bool newMovieStarted;
		bool skipFrameAdvance;
	};
	void enterLinkedMovie();
	void leaveLinkedMovie();
	void swapWindowFlags();
	Common::Point mapOrigin(const Common::Rect &bbox) const;
	Common::Point mapPoint(Common::Point hostPos, const Common::Rect &bbox) const;
	bool isScaled(const Common::Rect &bbox) const;

	Common::Array<HostContext> _hostContexts;
	// The window flags of the linked movie while the host has the window
	bool _linkedNewMovieStarted = true;
	bool _linkedSkipFrameAdvance = false;
	bool _dispatchingInput = false;
	bool _inHostGo = false;
};

} // End of namespace Director

#endif
