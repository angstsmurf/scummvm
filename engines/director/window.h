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

#ifndef DIRECTOR_STAGE_H
#define DIRECTOR_STAGE_H

#include "graphics/macgui/macwindow.h"

#include "director/lingo/lingo-object.h"

namespace Common {
class Error;
}

namespace Graphics {
class ManagedSurface;
class MacWindow;
class MacWindowManager;
}

namespace Director {

class Channel;
class VideoControllers;
class MacArchive;
class Window;
class VideoWorksWindow;
struct MacShape;
struct LingoState;

struct AccelOptions {
	uint repeat = 1;
	int tempo = 0;
	bool loop = false;
	bool click = false;
	bool clickStop = false;
	bool noUpdate = false;
	bool usePlayRect = false;
	Common::Rect playRect;
};

struct TransParams {
	TransitionType type;
	uint frame;
	uint duration;
	uint chunkSize;
	uint area;

	int steps;
	int stepDuration;

	int xStepSize;
	int yStepSize;

	int xpos, ypos;

	int stripSize;

	const byte *sourcePal;
	uint16 sourcePalLength;
	const byte *targetPal;
	uint16 targetPalLength;
	byte tempPal[768];

	uint32 startTime;
	uint32 nextAbortCheck;
	bool abortPending;

	TransParams() : tempPal() {
		type = kTransNone;
		frame = 0;
		duration = 250;
		chunkSize = 1;
		area = 0;
		steps = 0;
		stepDuration = 0;
		stripSize = 0;

		xStepSize = yStepSize = 0;
		xpos = ypos = 0;

		sourcePal = nullptr;
		sourcePalLength = 0;
		targetPal = nullptr;
		targetPalLength = 0;

		startTime = 0;
		nextAbortCheck = 0;
		abortPending = false;
	}

	TransParams(uint16 d, uint16 a, uint16 c, TransitionType t) :
			duration(d), area(a), chunkSize(c), type(t), tempPal() {
		frame = 0;
		steps = 0;
		stepDuration = 0;
		stripSize = 0;

		xStepSize = yStepSize = 0;
		xpos = ypos = 0;

		sourcePal = nullptr;
		sourcePalLength = 0;
		targetPal = nullptr;
		targetPalLength = 0;

		startTime = 0;
		nextAbortCheck = 0;
		abortPending = false;
	}
};

class Window : public Object<Window> {
public:
	Window(int id, bool scrollable, bool resizable, bool editable, Graphics::MacWindowManager *wm, DirectorEngine *vm, bool isStage);
	~Window();

	bool render(bool forceRedraw = false, Graphics::ManagedSurface *blitTo = nullptr);
	void drawVideoWorksFieldFrame(Graphics::ManagedSurface *blitTo);
	void renderChannel(Channel *channel, const Common::Rect &rect, Graphics::ManagedSurface *blitTo = nullptr, bool invert = false);
	void renderRect(const Common::Rect &rect, Graphics::ManagedSurface *blitTo, Channel *trailChannel, Channel *invertedChannel, const Common::Array<Channel *> *leftOut = nullptr);
	void invertChannel(Channel *channel, const Common::Rect &destRect);
	void invertHilite(Channel *channel);

	bool needsAppliedColor(DirectorPlotData *pd);
	void setStageColor(uint32 stageColor, bool forceReset = false);
	uint32 getStageColor() { return _stageColor; }

	void reset();

	// accelerator.cpp
	void playAccel(const Common::Path &path, const AccelOptions &opts);

	// transitions.cpp
	void exitTransition(TransParams &t, Graphics::ManagedSurface *nextFrame, Common::Rect clipRect);
	void stepTransition(TransParams &t, int step);
	void waitForTransitionStep(TransParams &t, uint step);
	bool checkTransitionAbort(TransParams &t);
	static bool isQueuedInputEvent(const Common::Event &event);
	void playTransition(uint frame, RenderMode mode, uint16 transDuration, uint8 transArea, uint8 transChunkSize, TransitionType transType, CastMemberID paletteId);
	void initTransParams(TransParams &t, Common::Rect &clipRect);
	void dissolveTrans(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *tmpSurface);
	void dissolveTransWin(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *nextFrame);
	void dissolvePatternsTrans(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *tmpSurface);
	void transMultiPass(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *tmpSurface);
	void transZoom(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *currentFrame, Graphics::ManagedSurface *nextFrame);

	// window.cpp
	Common::Point getMousePos();

	DirectorEngine *getVM() const { return _vm; }
	Graphics::MacWindow *getMacWindow() const { return _window; }
	VideoControllers *getVideoControllers() const { return _videoControllers; }
	Movie *getCurrentMovie() const { return _currentMovie; }
	// Temporarily retarget the current movie when stepping an embedded movie
	// so getCurrentMovie()-based context (go, globals, events) points at it.
	void setCurrentMovie(Movie *movie) { _currentMovie = movie; }
	Common::String getCurrentPath() const { return _currentPath; }
	// Sound channels are shared by the Stage and every MIAW (Director in a Nutshell),
	// so route every window through the Stage's manager.
	DirectorSound *getSoundManager() const {
		Window *stage = g_director->getStage();
		if (stage && stage != this)
			return stage->getSoundManager();
		return _soundManager;
	}

	void setVisible(bool visible, bool silent = false);
	void setVisibleD7(bool visible, bool silent, bool changed);
	bool setNextMovie(Common::String &movieFilenameRaw);

	void ensureMovieIsLoaded();

	void setWindowType(int type) { _windowType = type; updateBorderType(); }
	int getWindowType() const { return _windowType; }
	void setTitleVisible(bool titleVisible);
	Graphics::ManagedSurface *getSurface();
	Common::Rect _drawRect; // "the drawRect" set by Lingo, empty if unset
	void addDirtyRect(const Common::Rect &r);
	void resizeInner(int w, int h);
	void setInnerRect(const Common::Rect &r) { _window->setInnerDimensions(r); }
	int getId();
	void setDirty(bool dirty);
	void disableBorder();
	void center(bool toCenter = true);
	Common::Point getAbsolutePos();
	void setTitle(const Common::String &title);
	void move(int x, int y);

	// Each window has its own actorList, which a go to another movie keeps
	// (T_ACTL01 in D7)
	Datum *_actorList;

	Datum getStageRect();
	void setStageRect(Datum datum);
	void setModal(bool modal);
	bool getModal() { return _isModal; };
	void setFileName(Common::String filename);
	Common::String getFileName() { return _fileName.toString(g_director->_dirSeparator); }

	void updateBorderType();
	void zoom();

	bool step();

	// The player of 1985 VideoWorks movies
	bool _isVideoWorksPlayer = false;

	// The movies that a player from before Director 4 plays one after the other
	uint _movieListSize = 0;
	uint _movieListIndex = 0; // counted from 1
	bool _movieListRepeats = false;
	bool _movieListAdvanced = false; // the next movie is one from the list
	Common::Path _movieListPath; // the file of the current one
	Common::StringArray _movieListNames; // empty if they are in the player's file
	bool isPlayingMovieList() const;
	bool nextMovieInList();
	bool chooseVideoWorksMovie();
	bool askVideoWorksStop();
	// The window that VideoWorks II movies can open
	VideoWorksWindow *getVideoWorksWindow();

	bool loadNextMovie();
	void loadNewSharedCast(Cast *previousSharedCast);

	Common::Path getSharedCastPath();

	LingoState *getLingoState() { return _lingoState; };
	LingoState *getLingoPlayState() { return _lingoPlayState; };
	uint32 frozenLingoStateCount() { return _frozenLingoStates.size(); };
	uint32 frozenLingoRecursionCount();
	void freezeLingoState();
	void thawLingoState();
	void freezeLingoPlayState();
	bool requeueLingoPlayState();
	LingoState *getLastFrozenLingoState() { return _frozenLingoStates.empty() ? nullptr : _frozenLingoStates[_frozenLingoStates.size() - 1]; }
	void moveLingoState(Window *target);

	// Swap the window's Lingo state (current + frozen stack) with an external
	// one, so an embedded movie runs isolated and its go()/freeze does not
	// block the host's scripts.
	void swapLingoState(LingoState *&state, Common::Array<LingoState *> &frozen) {
		SWAP(_lingoState, state);
		SWAP(_frozenLingoStates, frozen);
	}

	Common::String formatWindowInfo();

	static void inkBlitFrom(Channel *channel, Common::Rect destRect, Graphics::ManagedSurface *blitTo = nullptr);
	struct SubChannelParent {
		CastMember *member;
		const SubChannelParent *parent;
	};
	static void renderSubChannels(Channel *ch, Common::Rect clip, Graphics::ManagedSurface *blitTo, const SubChannelParent *parent);

	// events.cpp
	bool processSysEvent(Common::Event &event);
	bool processWMEvent(Graphics::WindowClick click, Common::Event &event);
	void sendWindowEvent(LEvent event, bool evenIfHidden = false);
	void sendEventNow(LEvent event, bool isInputEvent = false);
	void startMovieNow();
	void stopMovieNow();
	void moveToFront();
	void moveToBack();

	// tests.cpp
	Common::HashMap<Common::String, Movie *> *scanMovies(const Common::Path &folder);
	void testFontScaling();
	void testFonts();
	void enqueueAllMovies();
	MovieReference getNextMovieFromQueue();
	void runTests();

	// resource.cpp
	Common::Error loadInitialMovie();
	void probeResources(Archive *archive);
	void loadMovieList(Archive *archive);
	void loadMacResForkLibs(const Common::Path &pathName);
	void loadMacResForkXLibs(const Common::Path &pathName);
	void loadINIStream();
	void loadXtrasFromPath();
	void loadStartMovieXLibs();
	void loadBuiltinXLibs();

	// lingo/lingo-object.cpp
	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;

	Common::Path _fileName;

public:
	Graphics::MacWindow *_window;
	Graphics::MacWindowManager *_wm;

	TransParams *_puppetTransition;

	MovieReference _nextMovie;
	bool isStage() const { return _isStage; }
	// A go to another movie is waiting to be carried out
	bool hasPendingMovieSwitch() const { return !_nextMovie.movie.empty(); }
	Common::List<MovieReference> _movieStack;
	bool _newMovieStarted;
	bool _newMovieFirstDraw;
	bool _goMovieFromStartMovie = false;
	// "the updateLock" (D5+): while set, the stage is not drawn. It stays set
	// across movie switches, like in the original.
	bool _updateLock = false;
	bool _behindStage = false;	// Moved to the back and not shown in front since
	bool _skipFrameAdvance;
	uint32 _goStartTick;	// when Lingo last called go or play, 0 if that frame is done
	bool _resetScreen;
	bool _playbackPaused;

private:
	uint32 _stageColor;

	DirectorEngine *_vm;
	DirectorSound *_soundManager;
	friend class OwnLingoState;
	LingoState *_lingoState;
	Common::Array<LingoState *> _frozenLingoStates;
	LingoState *_lingoPlayState;
	bool _isStage;
	VideoControllers *_videoControllers;
	Movie *_currentMovie;
	Common::String _currentPath;
	Common::StringArray _movieQueue;
	int16 _startFrame;

	int _windowType;
	Common::Rect _zoomedRect;	// Inner rect while zoomed, set by zoom()
	Common::Rect _unzoomedRect;	// Inner rect to go back to
	bool _isModal;
	bool _wasShown;	// Has been visible before
	bool _inOpenClose;	// Sending openWindow or closeWindow
	bool _muteWindowEvents = false;	// Being forgotten: hears no window events
	Common::String _sharedCastFilenameHint;
	Common::String _soundsFilenameHint;

private:
	VideoWorksWindow *_videoWorksWindow = nullptr;

	static void drawChannelBox(Director::Movie *currentMovie, Graphics::ManagedSurface *blitTo, int selectedChannel);
	void drawFrameCounter(Graphics::ManagedSurface *blitTo);


};

} // End of namespace Director

#endif
