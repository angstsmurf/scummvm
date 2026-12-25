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

#ifndef DIRECTOR_SCORE_H
#define DIRECTOR_SCORE_H

#include "director/cursor.h"

namespace Graphics {
	struct Surface;
	class ManagedSurface;
	class Font;
	class MacWindow;
	struct ZoomBox;
}

namespace Common {
	class ReadStreamEndian;
	class MemoryReadStreamEndian;
	class SeekableReadStreamEndian;
	class SeekableWriteStream;
	class MemoryWriteStreamDynamic;
}

namespace Director {

class Window;
class Archive;
class DirectorEngine;
class DirectorSound;
class Frame;
class Movie;
struct Resource;
class Cursor;
class Channel;
class Sprite;
struct PaletteV4;
class TextCastMember;
class CastMember;
class AudioDecoder;
struct BehaviorElement;
struct SpriteInfo;

struct Label {
	Common::String comment;
	Common::String name;
	uint16 number;
	Label(Common::String name1, uint16 number1, Common::String comment1) { name = name1; number = number1; comment = comment1;}
};

class Score {
public:
	Score(Movie *movie, bool haveInteractivity);
	~Score();

	uint32 getIdleSleep() const;

	Movie *getMovie() const { return _movie; }

	void loadFrames(Common::SeekableReadStreamEndian &stream, uint16 version, bool loadSprites = false);
	bool loadFrame(int frame, bool loadCast);
	bool readOneFrame();
	void updateFrame(Frame *frame);
	Frame *getFrameData(int frameNum);
	Common::Array<CastMember *> getUsedCasts(int firstFrame, int lastFrame);

	void writeVWSCResource(Common::SeekableWriteStream *writeStream, uint32 offset);
	uint32 getVWSCResourceSize();
	bool buildD6Score(Common::MemoryWriteStreamDynamic &out);

	void loadLabels(Common::SeekableReadStreamEndian &stream);
	void loadActions(Common::SeekableReadStreamEndian &stream);
	void loadSampleSounds(uint type);

	static int compareLabels(const void *a, const void *b);
	uint16 getLabel(Common::String &label);
	Common::String *getLabelList();
	Common::String getFrameLabel(uint id);
	void setStartToLabel(Common::String &label);
	void gotoLoop();
	void gotoNext();
	void gotoPrevious();
	void startPlay();
	void step();
	bool canProcessInput() const;
	void processQueuedInput();
	bool hasQueuedInput();
	void redrawActiveField();
	void trackFieldScrollBar();
	void stopPlay();
	void setDelay(uint32 ticks);

	void setCurrentFrame(uint16 frameId);
	uint16 getCurrentFrameNum() { return _curFrameNumber; }
	int getNextFrame() { return _nextFrame; }
	uint16 getFramesNum() { return _numFrames; }

	void setPuppetTempo(int16 puppetTempo);
	bool hasPendingPuppetTempo() const { return _puppetTempo != 0; }
	void setFrameRate(int16 frameRate);
	void updateStageTempo();
	void waitInUpdateStage(uint32 startTime);
	void waitInGo(uint32 startTime);
	void finishGo();

	CastMemberID getCurrentPalette();
	CastMemberID getFirstPalette();
	const PaletteV4 *peekFirstPalette() const;
	bool hasPuppetPalette();
	bool controlsPalette();
	bool scorePaletteActive();

	Channel *getChannelById(uint16 id);
	Sprite *getSpriteById(uint16 id);
	Sprite *getOriginalSpriteById(uint16 id);

	void setSpriteCasts();

	int getPreviousLabelNumber(int referenceFrame);
	int getCurrentLabelNumber();
	int getNextLabelNumber(int referenceFrame);

	uint16 getSpriteIDOfActiveWidget();
	uint16 getSpriteIDFromPos(Common::Point pos, bool includeInvisible = false);
	uint16 getMouseSpriteIDFromPos(Common::Point pos, bool flashResponds = false);
	uint16 getActiveSpriteIDFromPos(Common::Point pos);
	uint16 getRolloverSpriteIDFromPos(Common::Point pos, bool flashResponds = false);
	bool checkSpriteRollOver(uint16 spriteId, Common::Point pos);
	uint16 getRollOverSpriteIDFromPos(Common::Point pos);

	// The keyboard focus of D7, see syncFieldFocus()
	enum FocusState { kFocusNone, kFocusOff, kFocusField, kFocusXtra };
	int getKeyboardFocusSprite();
	void setKeyboardFocusSprite(int spriteId);
	void focusField(uint16 spriteId, bool selectAll);
	void unfocusSprite(uint16 spriteId);
	bool focusNextField();
	bool syncFieldFocus();
	void storeFieldSelection();
	void holdFieldSelection();
	void showFieldSelection(Channel *channel);
	bool getFieldSelection(int &start, int &end, Common::U32String *text = nullptr);
	void setFieldSelection(int start, int end);
	void hiliteField(CastMemberID member, int start, int end);

	Common::Array<Channel *> getSpriteIntersections(const Common::Rect &r);
	Common::Array<uint> getLayerOrder();
	uint16 getSpriteIdByMemberId(CastMemberID id);
	Common::Rect getChannelDirtyRectBounds();
	bool refreshPointersForCastMemberID(CastMemberID id);
	bool refreshPointersForCastLib(uint16 castLib);

	bool renderTransition(uint16 frameId, RenderMode mode);
	void renderUnlockedStage();
	void renderFrame(uint16 frameId, RenderMode mode = kRenderModeNormal, bool sound1Changed = true, bool sound2Changed = true);
	void incrementFilmLoops();
	void updateSprites(RenderMode mode = kRenderModeNormal, bool withClean = false);
	int getPaletteFadeFrames() const;
	const byte *getPlainFadePalette() const;
	bool renderPrePaletteCycle(RenderMode mode = kRenderModeNormal);
	void setLastPalette();
	bool isPaletteColorCycling();
	void renderPaletteCycle(RenderMode mode = kRenderModeNormal);
	void renderCursor(Common::Point pos, bool forceUpdate = false);
	void updateWidgets(bool hasVideoPlayback);
	Common::Array<bool> modifiedMembers();
	void notifyVideosOfUpdate();

	void invalidateRectsForMember(CastMember *member);

	void stopSoundsForPause();
	void restartSoundsAfterPause();
	void playSoundChannel(bool puppetOnly, bool sound1Changed = true, bool sound2Changed = true);

	Common::String formatChannelInfo();

	Common::MemoryReadStreamEndian *getSpriteDetailsStream(int spriteIdx);

	// They live in lingo/lingo-events.cpp
	// For killScriptInstances(): a frame outside every span, so all end
	static const int kNoFrame = -2;
	void killScriptInstances(int frameNum);
	void createScriptInstances(int frameNum);
	void sendScriptChannelEvent(LEvent event);
	Datum createScriptInstance(BehaviorElement *behavior, int spriteNum = 0);

	// D4+: a key, or a click Lingo hasn't handled yet, ends a wait for a click
	bool keyEndsClickWait() const { return _version >= kFileVer200; }
	void inputEndsWait(bool isKey);
	bool inputEndsSoundWait(bool isKey) const;

	bool spriteRectsFollowLingo();

private:
	// How each projector version steps through frames, as measured in the
	// projectors. The comments at the call sites hold the evidence.

	// D4+ send stepMovie and enterFrame from one routine; a go inside
	// stepMovie returns to it and enterFrame goes to the frame current then
	bool enterFrameFollowsStepMovie() const { return _version >= kFileVer400; }
	// D4+ restart the frame timer when idle goes to another frame, so the
	// next poll can exit the frame before idle runs again
	bool goFromIdleRestartsTimer() const { return _version >= kFileVer400; }
	// D7 returns from the frame step while a "delay" runs, before idle
	bool delayBlocksIdle() const { return _version >= kFileVer700; }
	// D7 sends enterFrame again after a startMovie handler that went to a frame
	bool startMovieGoRepeatsEnterFrame() const { return _version >= kFileVer700; }
	// D4 and D5 keep sending exitFrame on every pass while a "delay" runs;
	// real D6 doesn't (T_EVNT32)
	bool exitFrameRepeatsDuringDelay() const { return _version >= kFileVer400 && _version < kFileVer600; }
	// D2-D5 rebuild the frame from the score on every jump, even to the
	// current frame, dropping Lingo changes to non-puppet sprites
	bool jumpRebuildsFrame() const { return _version < kFileVer600; }
	bool isWindowsD3() const;
	uint32 getFrameEndTime() const;
	bool hasD6PuppetTempo() const;
	void loadFrameTempo(bool jumping);
	void writePuppetTempo();
	void releasePuppetTempo();
	void keepTempoAfterJump(byte oldTempo);
	// D4+ stop nesting go at depth 2 (skipping stepMovie and enterFrame)
	bool hasGoNestingLimit() const { return _version >= kFileVer400; }

	bool isWaitingForNextFrame();
	void updateCurrentFrame();
	bool perFrameHookDue() const;
	void updateNextFrameTime();
	void update();
	void showVideoWorksWindow();
	friend class MovieCastMember;	// runs a go of the host for its linked movie
	void playQueuedSound();

	void screenShot();
	bool checkShotSimilarity(const Graphics::Surface *surface1, const Graphics::Surface *surface2);

	bool processFrozenScripts(bool recursion = false, int count = 0);

	void writeFrame(Common::SeekableWriteStream *writeStream, Frame frame, uint32 channelSize, uint32 mainChannelSize);

	void seekToMemberInList(int frame);

	void loadFrameSpriteDetails(bool skipLog);

	BehaviorElement loadSpriteBehavior(Common::MemoryReadStreamEndian *stream, bool skipLog);
	SpriteInfo loadSpriteInfo(int spriteId, bool skipLog);

public:
	Common::Array<Channel *> _channels;
	uint32 _frameSteps = 0;	// frames played so far, for GIFs in #lockStep
	Common::SortedArray<Label *> *_labels;
	Common::HashMap<uint16, Common::String> _actions;
	// D2/D3 score scripts the author typed as editableText or
	// moveableSprite, by action number
	Common::HashMap<uint16, ActionType> _immediateActions;
	Datum _scriptChannelScriptInstance;
	bool _inScriptChannelEvent = false;
	// The frame script of a spanless script channel that it was made from
	CastMemberID _scriptChannelScriptMember;

	Common::Array<Frame *> _scoreCache;

	// On demand frames loading
	uint32 _version;
	Frame *_currentFrame;
	uint32 _curFrameNumber;
	uint32 _numFrames;
	uint8 _currentTempo;
	CastMemberID _currentPaletteId;

	// header D4+
	uint32 _framesStreamSize;
	int32 _frame1Offset;
	int32 _numOfFrames;
	uint16 _framesVersion;
	uint16 _spriteRecordSize;
	uint16 _numChannels;
	int16 _numChannelsDisplayed;  // D7+, no-op in earlier versions
	int32 _scoreWrapperVer = 0;	// D6+ wrapper header version (e.g. -3)
	bool _spriteDetailIndexValid = false;	// D6+ index had the trailing sentinel

	int16 _maxChannelsUsed; // max channel number used in the score, used to optimize rendering

	uint _firstFramePosition;
	uint _indexStart = 0;
	uint _frameDataOffset = 0;
	Common::MemoryReadStreamEndian *_framesStream;

	int16 _currentFrameRate; // 0 or less: no delay (D6)
	int _currentDigitalVideoTimeScale;
	byte _puppetTempo; // before D6
	int16 _puppetRate; // D6
	bool _puppetRateSet; // not in the tempo channel yet
	bool _puppetRateHeld; // overrides the score until a frame is drawn
	bool _puppetRateSetBeforeDraw; // set after a frame was read, before it was drawn

	bool _puppetPalette;
	CastMemberID _firstPalette;	// the first palette this movie was drawn in
	// Director 7: the framePalette goes on reporting the old palette after
	// a puppetPalette, until the next frame (kHeldUntilFrame) or, when
	// the puppet is turned off, the next stage update
	enum { kNotHeld, kHeldUntilFrame, kHeldUntilUpdate };
	int _framePaletteHold;
	CastMemberID _heldFramePalette;
	bool _recording; // between beginRecording and endRecording
	int _paletteTransitionIndex;
	byte _paletteSnapshotBuffer[768];

	PlayState _playState;
	uint32 _nextFrameTime;
	// The linked movie members with a sprite in the last frame drawn
	Common::Array<CastMemberID> _linkedMoviesPlaying;
	uint32 _nextFrameDelay;
	LingoState *_startMovieState; // startMovie handler frozen by a go
	bool _restoreScoreTempo; // take the last rate in the score for the next frame
	Common::Array<uint> _tempoSnapshots; // frames, see keepTempoAfterJump()
	int _waitForChannel;
	int _waitForChannelCue;
	int _waitForVideoChannel;
	bool _waitForClick;
	bool _waitForClickCursor;
	bool _waitRestarted; // by an updateStage in D5
	bool _cursorDirty;
	bool _activeFade;
	bool _exitFrameCalled;
	bool _stopPlayCalled;
	Cursor _defaultCursor;
	CursorRef _currentCursor;
	bool _skipTransition;
	bool _soundsStoppedByPause = false;
	bool _frameDrawPending;	// frame entered while "the updateLock" was set
	bool _skipIdle;
	bool _idleWentToFrame;

	Common::Array<uint32> _spriteDetailOffsets;
	Common::Array<bool> _spriteDetailAccessed;

	bool _disableGoPlayUpdateStage;
	// D7: beginSprite or prepareFrame is being sent
	bool _sendingBeginOrPrepare;
	// D7: the current frame has had its mouseWithin
	bool _mouseWithinSent;

	// D6: the current frame has been loaded, but not drawn yet
	bool _frameLoadedNotDrawn;
	int _preparedFrame = 0; // frame that got stepFrame and prepareFrame before startMovie (D7)
	bool _inStartMovie = false;
	bool _perFrameHookSent;

	bool _haveInteractivity;

private:
	bool hasFieldFocus() const;
	bool focusAllowed() const;
	bool canFocusField(uint16 spriteId);
	bool focusSelectsAll(uint16 spriteId);
	void autoFocusField();
	void clearFieldFocus(FocusState state, CastMember *cast);
	void dropLostFieldFocus();
	void showMemberSelection(TextCastMember *member);
	TextCastMember *getFocusedMember();

	FocusState _focusState = kFocusNone;
	uint16 _focusSprite = 0;	// the last one focused, also after it lost the focus
	CastMemberID _focusMember;
	bool _selectionSetByLingo = false;	// newer than the one in the widget
	bool _fieldsRedrawn = false;

	DirectorEngine *_vm;
	Lingo *_lingo;
	Movie *_movie;
	Window *_window;

	uint16 _nextFrame;
	int _currentLabel;
	DirectorSound *_soundManager;

	// score frame number at the last film loop advance
	uint32 _filmLoopsLastFrame = 0;

	// true when the current frame is held by an explicit jump (e.g. go the
	// frame) rather than natural playback; in D4 this freezes film loops.
	bool _frameHeldByJump = false;

	int _previousBuildBotBuild = -1;
	bool _firstRun = true;
};

} // End of namespace Director

#endif
