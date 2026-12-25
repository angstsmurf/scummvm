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

#include "audio/audiostream.h"
#include "common/file.h"
#include "common/macresman.h"
#include "common/system.h"

#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cursor.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sound.h"
#include "director/window.h"
#include "director/sprite.h"
#include "director/castmember/movie.h"

#include "director/lingo/lingo-builtins.h"


namespace Director {

void Lingo::freezeForGo(Window *stage) {
	// A linked movie that tells its host to go: the handler belongs to the
	// linked movie. From a mouse handler the host goes at once, see
	// runLinkedTellGo(). In a handler that the host's step of the linked
	// movie runs, the handler runs to its end, and the host goes after that
	// (Director 7 and 8.5 crash there).
	for (auto &frame : _state->callstack) {
		if (frame->tellLinkedMovie) {
			MovieCastMember *member = frame->tellLinkedMovie->_linkedMember;
			if (member) {
				member->hostWillGo();
				if (member->isDispatchingInput())
					_linkedTellGo = member;
			}
			return;
		}
	}

	stage->_skipFrameAdvance = true;
	stage->_goStartTick = MAX<uint32>(_vm->getMacTicks(), 1);

	// If there isn't already frozen Lingo (e.g. from a previous func_goto we haven't yet unfrozen),
	// freeze this script context. We'll return to it after entering the next frame.

	// Returning from a script with "play done" does not freeze the state. Instead it obliterates it.
	if (!_playDone && !_goDoesntFreeze)
		_freezeState = true;
}

void Lingo::runLinkedTellGo() {
	MovieCastMember *member = _linkedTellGo;
	_linkedTellGo = nullptr;
	if (member)
		member->runHostGo();
}

void Lingo::func_goto(Datum &frame, Datum &movie, bool calledfromgo) {
	_vm->getCurrentWindow()->_playbackPaused = false;

	if (!_vm->getCurrentMovie())
		return;

	if (movie.type == VOID && frame.type == VOID)
		return;

	Window *stage = _vm->getCurrentWindow();
	Score *score = stage->getCurrentMovie()->getScore();

	if (score->_disableGoPlayUpdateStage) {
		warning("Lingo::func_goto(): ignoring goto due to disableGoPlayUpdateStage flag");
		return;
	}

	freezeForGo(stage);

	if (movie.type != VOID) {
		Common::String movieFilenameRaw = movie.asString();

		if (!stage->setNextMovie(movieFilenameRaw))
			return;

		// If we reached here from b_go, and the movie is getting swapped out,
		// reset all of the custom event handlers.
		if (calledfromgo)
			resetLingoGo();

		if (_updateMovieEnabled) {
			// Save the movie and its external casts when branching to
			// another movie, but only those Lingo changed, like Director
			_vm->getCurrentMovie()->saveChanges();
		}

		// Director 7 sends endSprite to every sprite before stopMovie, and
		// gives the first frame of the new movie a second enterFrame when
		// the go came from startMovie (T_PREP02 in Director 7.0.2)
		if (_vm->getVersion() >= 700) {
			bool freeze = _freezeState;
			_freezeState = false;
			score->killScriptInstances(Score::kNoFrame);
			_freezeState = freeze;
			stage->_goMovieFromStartMovie = score->_inStartMovie;
		}

		score->_playState = kPlayStopped;

		stage->_nextMovie.frameS.clear();
		stage->_nextMovie.frameI = -1;

		if (frame.type == STRING) {
			debugC(3, kDebugLingoExec, "Lingo::func_goto(): going to movie \"%s\", frame \"%s\"", movieFilenameRaw.c_str(), frame.u.s->c_str());
			stage->_nextMovie.frameS = *frame.u.s;
		} else if (frame.type != VOID) {
			debugC(3, kDebugLingoExec, "Lingo::func_goto(): going to movie \"%s\", frame %d", movieFilenameRaw.c_str(), frame.asInt());
			stage->_nextMovie.frameI = frame.asInt();
		} else {
			debugC(3, kDebugLingoExec, "Lingo::func_goto(): going to start of movie \"%s\"", movieFilenameRaw.c_str());
		}

		// Set cursor to watch.
		score->_defaultCursor.readFromResource(4);
		score->renderCursor(stage->getMousePos());

		return;
	}

	if (frame.type == STRING) {
		debugC(3, kDebugLingoExec, "Lingo::func_goto(): going to frame \"%s\"", frame.u.s->c_str());
		score->setStartToLabel(*frame.u.s);
	} else {
		debugC(3, kDebugLingoExec, "Lingo::func_goto(): going to frame %d", frame.asInt());
		score->setCurrentFrame(frame.asInt());
	}

	// Since the frames are not going to be consecutive, we might run into
	// an endge case, so better kill behaviors proactively.
	// The endSprite handlers run now, inside the handler that is about to
	// freeze, so hold the freeze back until they are done
	bool freeze = _freezeState;
	_freezeState = false;
	score->killScriptInstances(score->getNextFrame());
	_freezeState = freeze;

	runLinkedTellGo();
}

void Lingo::func_gotoloop() {
	if (!_vm->getCurrentMovie())
		return;
	Window *stage = _vm->getCurrentWindow();
	stage->_playbackPaused = false;
	Score *score = stage->getCurrentMovie()->getScore();
	debugC(3, kDebugLingoExec, "Lingo::func_gotoloop(): looping frame %d", score->getCurrentFrameNum());

	score->gotoLoop();

	freezeForGo(stage);
}

void Lingo::func_gotonext() {
	if (!_vm->getCurrentMovie())
		return;

	Window *stage = _vm->getCurrentWindow();
	stage->_playbackPaused = false;
	Score *score = stage->getCurrentMovie()->getScore();
	score->gotoNext();
	debugC(3, kDebugLingoExec, "Lingo::func_gotonext(): going to next frame %d", score->getNextFrame());

	freezeForGo(stage);
}

void Lingo::func_gotoprevious() {
	if (!_vm->getCurrentMovie())
		return;

	Window *stage = _vm->getCurrentWindow();
	stage->_playbackPaused = false;
	Score *score = stage->getCurrentMovie()->getScore();
	score->gotoPrevious();
	debugC(3, kDebugLingoExec, "Lingo::func_gotoprevious(): going to previous frame %d", score->getNextFrame());

	freezeForGo(stage);
}

void Lingo::func_play(Datum &frame, Datum &movie) {
	MovieReference ref;
	Window *stage = _vm->getCurrentWindow();

	if (stage->getCurrentMovie()->getScore()->_disableGoPlayUpdateStage) {
		warning("Lingo::func_play(): ignoring play due to disableGoPlayUpdateStage flag");
		return;
	}

	// play #done
	if (frame.type == SYMBOL) {
		if (!frame.u.s->equals("done")) {
			warning("Lingo::func_play: unknown symbol: #%s", frame.u.s->c_str());
			return;
		}
		_playDone = true;
		if (stage->_movieStack.empty()) {
			// The Director 6 projector quits instead (T_PLAY02, three runs
			// under Wine, no crash). D7 goes to frame 1 again (T_PLAY02 in
			// D7-unit).
			if (_vm->getVersion() >= 600 && _vm->getVersion() < 700) {
				stage->getCurrentMovie()->getScore()->_playState = kPlayStopped;
				return;
			}
			// Without a "play" to return from, Director goes to frame 1 of the
			// movie and drops the rest of the handler. Mylk leaves its last
			// page that way.
			Datum m, f(1);
			func_goto(f, m);
			return;
		}
		ref = stage->_movieStack.back();

		stage->_movieStack.pop_back();

		// The handler that called "play" resumes before this goto takes effect
		if (stage->getLingoPlayState())
			stage->getLingoPlayState()->playReturn = ref;

		Datum m, f;

		if (ref.movie.empty()) {
			m.type = VOID;
		} else {
			m.type = STRING;
			m.u.s = new Common::String(ref.movie);
		}

		f.type = INT;
		f.u.i = ref.frameI;

		func_goto(f, m);

		return;
	}

	if (!_vm->getCurrentMovie()) {
		warning("Lingo::func_play(): no movie");
		return;
	}

	if (_state->playReturn.frameI != -1) {
		// This handler was resumed by "play done". Like D5, count from the
		// frame "play done" returns to, not from the frame it ran in.
		ref = _state->playReturn;
	} else {
		ref.frameI = _vm->getCurrentMovie()->getScore()->getCurrentFrameNum();
	}

	// If play is issued from the script channel (not a primary event or menu
	// handler), play done should return to the next frame.
	if (_state->currentChannelId == 0 && _state->currentScriptType != kEventScript)
		ref.frameI++;

	if (movie.type != VOID && ref.movie.empty()) {
		ref.movie = _vm->getCurrentMovie()->_movieArchive->getPathName().toString(g_director->_dirSeparator);
	}

	stage->_movieStack.push_back(ref);

	func_goto(frame, movie);
	_freezePlay = true;
}

void Lingo::func_cursor(Datum cursorDatum) {
	Window *stage = _vm->getCurrentWindow();
	Score *score = stage->getCurrentMovie()->getScore();
	CursorRef oldCursor = score->_defaultCursor.getRef();
	if (cursorDatum.type == ARRAY){
		score->_defaultCursor.readFromCast(cursorDatum);
	} else {
		score->_defaultCursor.readFromResource(cursorDatum);
	}
	// Setting the cursor it already has doesn't touch the hardware cursor,
	// so a cursor set by an XObject survives that.
	if (!(score->_defaultCursor == oldCursor))
		_vm->setXObjCursor(nullptr);
	score->_cursorDirty = true;
}

void Lingo::func_beep(int repeats) {
	for (int r = 1; r <= repeats; r++) {
		_vm->getCurrentWindow()->getSoundManager()->systemBeep();
		if (r < repeats)
			g_director->delayMillis(400);
	}
}

int Lingo::func_marker(int m) 	{
	if (!_vm->getCurrentMovie())
		return 0;

	Window *stage = _vm->getCurrentWindow();
	Score *score = stage->getCurrentMovie()->getScore();
	Common::SharedPtr<Archive> archive = stage->getCurrentMovie()->getArchive();
	if (archive && archive->isVideoWorks())
		return archive->getVideoWorksMarker(m, score->getCurrentFrameNum());

	int labelNumber = score->getCurrentLabelNumber();
	if (m != 0) {
		if (m < 0) {
			for (int marker = 0; marker > m; marker--)
				labelNumber = score->getPreviousLabelNumber(labelNumber);
		} else {
			for (int marker = 0; marker < m; marker++)
				labelNumber = score->getNextLabelNumber(labelNumber);
		}
	}

	return labelNumber;
}

uint16 Lingo::func_label(Datum &label) {
	Window *stage = _vm->getCurrentWindow();
	Score *score = stage->getCurrentMovie()->getScore();

	if (!score->_labels)
		return 0;

	if (label.type == STRING)
		return score->getLabel(*label.u.s);

	int num = CLIP<int>(label.asInt() - 1, 0, score->_labels->size() - 1);

	uint16 res = score->getNextLabelNumber(0);

	while (--num > 0)
		res = score->getNextLabelNumber(res);

	return res;
}

} // End of namespace Director
