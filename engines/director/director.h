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

#ifndef DIRECTOR_DIRECTOR_H
#define DIRECTOR_DIRECTOR_H

#include "common/hash-ptr.h"
#include "common/gui_options.h"

#include "graphics/macgui/macwindowmanager.h"

#include "director/types.h"
#include "director/util.h"
#include "director/detection.h"

#define GAMEOPTION_GAMMA_CORRECTION GUIO_GAMEOPTIONS1
#define GAMEOPTION_TRUE_COLOR GUIO_GAMEOPTIONS2

namespace Common {
class MacResManager;
class SeekableReadStream;
class SeekableReadStreamEndian;
}

namespace Graphics {
class Primitives;
class MacWindowManager;
struct MacPlotData;
struct WinCursorGroup;
typedef Common::Array<const byte *> MacPatterns;

class ManagedSurface;
}

namespace Director {

class Archive;
class MacArchive;
class Cast;
class Cursor;
class Debugger;
class DirectorSound;
class Lingo;
class LingoProfiler;
class Movie;
class Window;
struct Picture;
class Score;
class Channel;
class CastMember;
class Stxt;

enum {
	kDebugLingoExec	= 1,
	kDebugCompile,
	kDebugLoading,
	kDebugImages,
	kDebugText,
	kDebugEvents,
	kDebugParse,
	kDebugCompileOnly,
	kDebugSlow,
	kDebugFast,
	kDebugNoLoop,
	kDebugNoBytecode,
	kDebugFewFramesOnly,
	kDebugPreprocess,
	kDebugScreenshot,
	kDebugDesktop,
	kDebug32bpp,
	kDebugEndVideo,
	kDebugLingoStrict,
	kDebugSound,
	kDebugConsole,
	kDebugXObj,
	kDebugLingoThe,
	kDebugPaused,
	kDebugPauseOnLoad,
	kDebugSaving,
	kDebugPaths,
};

enum {
	GF_DESKTOP   = 1 << 0,
	GF_640x480   = 1 << 1,
	GF_TRUECOLOR = 1 << 2,
	GF_GAMMA     = 1 << 3,
	GF_PART_ONLY = 1 << 4,	// A folder of a game that is detected from its parent; never offered
};

struct MovieReference {
	Common::String movie;
	Common::String frameS;
	int frameI;

	MovieReference() { frameI = -1; }
};

struct StartMovie {
	Common::String startMovie;
	int16 startFrame;

};

struct StartOptions {
	StartMovie startMovie;
	Common::String startupPath;
};

struct PaletteV4 {
	CastMemberID id;
	const byte *palette;
	int length;
	// Low bytes of the 16-bit components of a Mac colour table; empty when
	// they repeat the high bytes
	Common::Array<byte> low;

	PaletteV4(CastMemberID i, const byte *p, int l) : id(i), palette(p), length(l) {}
	PaletteV4() : id(), palette(nullptr), length(0) {}
};

struct MacShape {
	InkType ink;
	byte spriteType;
	uint32 foreColor;
	uint32 backColor;
	int lineSize;
	uint pattern;

	Picture *tile;
	const Common::Rect *tileRect;

	Graphics::MacPlotData *pd;

	// Blended shapes: the shape's pixels before blending, so that overlapping
	// strokes and fill spans blend only once
	Common::Array<uint64> *blendBuf = nullptr;	// colour | 1 << 32 once drawn
	Common::Rect blendRect;
};

struct PatternTile {
	Picture *img = nullptr;
	Common::Rect rect;

	~PatternTile();
};

const int SCALE_THRESHOLD = 0x100;

class DirectorEngine : public ::Engine {
public:
	DirectorEngine(OSystem *syst, const DirectorGameDescription *gameDesc);
	~DirectorEngine() override;

	// Detection related functions

	DirectorGameGID getGameGID() const;
	const char *getGameId() const;
	uint16 getDescriptionVersion() const;
	uint16 getVersion() const { return _version; }
	void setVersion(uint16 version);
	Common::Platform getPlatform() const;
	Common::Language getLanguage() const;
	uint32 getGameFlags() const;
	bool isDemo() const;
	Common::String getTargetName() { return _targetName; }
	const char *getExtra();
	Common::String getRawEXEName() const;
	Common::String getEXEName() const;
	StartMovie getStartMovie() const;
	void parseOptions();
	Graphics::MacWindowManager *getMacWindowManager() const { return _wm; }
	bool isTrackingFieldClick() const;
	Lingo *getLingo() const { return _lingo; }
	Window *getStage() const { return _stage; }
	Window *getCurrentWindow() const { return _currentWindow; }
	Window *findWindow(const Common::String &name) const;
	Window *getOrCreateWindow(Common::String &name);
	void forgetWindow(Window *window);
	Window *getFrontWindow(const Window *except = nullptr) const;
	void queueWindowEvent(Window *window, LEvent event);
	void processAllQueuedInput();
	void processWindowEvents();
	bool isWindowRegistered(Window *window) const;
	void setCurrentWindow(Window *window);
	Window *getCursorWindow() const { return _cursorWindow; }
	void setCursorWindow(Window *window) { _cursorWindow = window; }
	Movie *getCurrentMovie() const;
	void setCurrentMovie(Movie *movie);
	Common::SharedPtr<Archive> getMainArchive() const { return _mainArchive; }
	void setMainArchive(Common::SharedPtr<Archive> archive) { _mainArchive = archive; }
	Archive *getMainResourceFork();
	Common::String getCurrentPath() const;
	Common::String getCurrentAbsolutePath();
	Common::Path getStartupPath() const;

	// graphics.cpp
	bool hasFeature(EngineFeature f) const override;
	void syncSoundSettings() override;

	void addPalette(CastMemberID &id, const byte *palette, int length, const Common::Array<byte> &low = Common::Array<byte>());
	bool setPalette(const CastMemberID &id);
	void updateScreenDepth(const PaletteV4 *pal);
	void setPalette(const byte *palette, uint16 count);
	void shiftPalette(int startIndex, int endIndex, bool reverse);
	void syncPalette();
	void setLookupPalette(const byte *palette, int count);
	void resetLookupPalette();
	void applyGamma(byte *dst, const byte *palette, int count);
	void clearPalettes();
	PaletteV4 *getPalette(CastMemberID id);
	bool hasPalette(CastMemberID id);
	void loadDefaultPalettes();

	const Common::HashMap<CastMemberID, PaletteV4> &getLoadedPalettes() { return _loadedPalettes; }
	const Common::HashMap<CastMemberID, PaletteV4> &getLoaded16Palettes() { return _loaded16Palettes; }
	const PaletteV4 &getLoaded4Palette() { return _loaded4Palette; }

	const Common::FSNode *getGameDataDir() const { return &_gameDataDir; }
	const byte *getPalette() const { return _currentPalette; }
	const byte *getIndexColorTable() const;
	uint16 getPaletteColorCount() const { return _currentPaletteLength; }

	void loadPatterns();
	void loadBuiltinTiles();
	Picture *getTile(int num);
	const Common::Rect &getTileRect(int num);
	uint32 transformColor(uint32 color);
	uint32 reverseTransformColor(uint32 color);
	uint32 findBlendColor(byte r, byte g, byte b);
	uint32 findTextColor(byte r, byte g, byte b);
	uint32 findBlendColor(byte r, byte g, byte b, const byte *pal, int count, bool truncate = false);
	bool hasMacArithmeticInks() const;
	bool hasWindowsD4Inks() const;
	byte applyMacArithmeticInk(InkType ink, byte src, byte dst);
	byte findMacColorIndex(byte r, byte g, byte b);
	byte applyMacBlend(byte src, byte dst, byte blend);
	byte applyMacColoredInk(InkType ink, byte src, byte dst, byte foreColor, byte backColor);
	byte applyImlBlend(byte src, byte dst, byte blend);
	bool hasWinBlend() const;
	bool hasWindowsD3Inks() const;
	byte applyWinD3Ink(InkType ink, byte src, byte dst);
	byte applyWinBlend(byte src, byte dst, byte blend);
	uint32 macColor16(int component) const { return (_currentPalette[component] << 8) | _currentPaletteLow[component]; }
	Graphics::MacPatterns &getPatterns();
	void setCursor(DirectorCursor type);
	void draw();

	Graphics::Primitives *getInkPrimitives();
	uint32 getColorBlack();
	uint32 getColorWhite();

	void loadKeyCodes();
	void setMachineType(int machineType);
	Common::CodePage getPlatformEncoding();

	Archive *createArchive();
	Common::SharedPtr<Archive> openArchive(const Common::Path &movie);
	void addArchiveToOpenList(const Common::Path &path);
	void registerResFile(const Common::Path &path, Common::SharedPtr<Archive> arch);
	void markArchiveStale(const Common::Path &path);
	Archive *loadEXE(const Common::Path &movie);
	Archive *loadEXEv3(Common::SeekableReadStream *stream);
	Archive *loadEXEv4(Common::SeekableReadStream *stream);
	Archive *loadEXEv5(Common::SeekableReadStream *stream);
	Archive *loadEXEv7(Common::SeekableReadStream *stream);
	Archive *loadEXERIFX(Common::SeekableReadStream *stream, uint32 offset);
	Archive *loadMac(const Common::Path &movie);

	bool desktopEnabled();

	// events.cpp
	bool pollEvent(Common::Event &event);
	bool processSysEvents(bool captureClick = false, bool skipWindowManager = false);
	void processEventQUIT();
	// Poll for an event inside a modal loop (a video, a transition, an
	// XObject tracking the mouse). A quit request is handled here, not
	// returned: it ends the polling and sets 'quit' to tell the caller to
	// leave its loop.
	bool pollModalEvent(Common::Event &event, bool &quit);
	// A quit or return-to-launcher event has been seen
	bool _quitSeen = false;
	int getMacTicks();
	Common::Array<Common::Event> _injectedEvents;
	// A key was typed while Lingo was running. The original leaves it in the
	// system queue until the frame loop next takes input, so a transition
	// played in the meantime still sees it (see Window::checkTransitionAbort).
	bool _keyHeldByLingo = false;
	// The keys that are down, by ScummVM key code
	Common::HashMap<int, bool> _heldKeys;
	bool isKeyHeld(int keycode) const { return _heldKeys.contains(keycode); }
	// Queued input from the UnitTest XObject, delivered once due (in getMillis() time)
	struct PostedEvent {
		uint32 due;
		Common::Event event;
	};
	Common::Array<PostedEvent> _postedEvents;
	void postEvent(const Common::Event &event, uint32 delay);

	// game-quirks.cpp
	bool lingoOpenWrapper(const char *target, Common::Platform platform, const Common::String &whichApplication, const Common::String &whichDocument);
	void gameQuirks(const char *target, Common::Platform platform);
	void loadSlowdownCooloff(uint32 delay = 2000);

	void delayMillis(uint32 delay);

public:
	RandomState _rnd;
	Graphics::MacWindowManager *_wm;
	// Which stand-ins for Windows fonts the font manager has, see fonts.cpp
	Common::HashMap<Common::String, bool> _winFontStandIns;
	Graphics::PixelFormat _pixelformat;

	uint32 _debugDraw = 0;

public:
	int _colorDepth;
	Common::HashMap<int, int> _KeyCodes;
	int _machineType;
	bool _centerStage;
	char _dirSeparator;
	bool _fixStageSize;
	bool _lingoDisabled; // The player has no Lingo, see Window::loadInitialMovie()
	Common::SharedPtr<Archive> _mainArchive;
	// The resource fork of a D4+ Mac projector, whose movie is in the data fork
	Archive *_mainResFork = nullptr;
	bool _mainResForkProbed = false;
	Common::Rect _fixStageRect;
	Common::List<Common::String> _extraSearchPath;
	bool _emulateMultiButtonMouse;
	// Projector to run instead of the detected main file, e.g. when the
	// detected file is an installer that a quirk mounted as an archive
	Common::String _exeNameOverride;

	// Owner of all Archive objects.
	Common::HashMap<Common::Path, Common::SharedPtr<Archive>, Common::Path::IgnoreCaseAndMac_Hash, Common::Path::IgnoreCaseAndMac_EqualTo> _allSeenResFiles;
	// Handles to resource files that were opened by OpenResFile.
	Common::HashMap<Common::Path, Common::SharedPtr<Archive>, Common::Path::IgnoreCaseAndMac_Hash, Common::Path::IgnoreCaseAndMac_EqualTo> _openResFiles;
	// List of all currently open resource files
	Common::List<Common::Path> _allOpenResFiles;
	Common::List<Movie *> _runningLinkedMovies;	// movie cast members being stepped
	// Archives in _allSeenResFiles whose file was rewritten by saveMovie,
	// to be read again from disk the next time they are opened
	Common::HashMap<Common::Path, bool, Common::Path::IgnoreCaseAndMac_Hash, Common::Path::IgnoreCaseAndMac_EqualTo> _staleResFiles;

	Common::Array<Graphics::WinCursorGroup *> _winCursor;

	// Cursor set directly by an XObject (e.g. a colour 'crsr' resource), which
	// overrides the Lingo cursor until Lingo changes the cursor again.
	Cursor *getXObjCursor() const { return _xobjCursor; }
	void setXObjCursor(Cursor *cursor);


protected:
	Common::Error run() override;
	void pauseEngineIntern(bool pause) override;

public:
	const DirectorGameDescription *_gameDescription;
	Common::HashMap<Common::String, Common::String> _cachedSaveFiles;
	Common::FSNode _gameDataDir;
	CastMemberID *_clipBoard;
	uint32 _wmMode;
	uint16 _wmWidth;
	uint16 _wmHeight;
	// The size of the computer's screen, for VideoWorks movies that don't have their own
	uint16 _videoWorksWidth;
	uint16 _videoWorksHeight;
	CastMemberID _lastPalette;
	CastMemberID _lastPuppetPalette;

	// used for quirks
	byte _fpsLimit;
	TimeDate _forceDate;
	uint32 _loadSlowdownFactor;
	uint32 _loadSlowdownCooldownTime;
	int _fileIOType;
	bool _vfwPaletteHack;
	bool _fileIOKeepFolder;
	// The projector is Director 7.0, not the later 7.0.1 or 7.0.2
	bool _isDirector700;

	uint16 _key;
	int _keyCode;
	byte _keyFlags;

	LingoProfiler *_lingoProfiler = nullptr;

private:
	byte _currentPalette[768];
	byte _currentPaletteLow[768];	// low bytes of the 16-bit Mac components
	uint16 _currentPaletteLength;
	bool _is16ColorScreen = false;
	Common::Array<byte> _inverseTable;	// Windows Director's 15-bit colour lookup, built on demand
	Common::Array<byte> _macInverseTable;	// QuickDraw's 12-bit colour lookup, built on demand
	Common::Array<byte> _winD3InverseTable;	// The Windows D3 player's 15-bit colour lookup, built on demand
	Common::Array<byte> _imlInverseTable;	// Director 7's 15-bit colour lookup on the Mac, built on demand
	Common::Array<byte> _otherInverseTable;	// the same for a palette not on screen yet
	Common::Array<byte> _otherInversePalette;
	Common::Array<byte> _textInverseTable;	// QuickDraw's lookup for the first palette of a Mac D3 movie
	Common::Array<byte> _textInversePalette;
	bool _gammaCorrection;
	Lingo *_lingo;
	uint16 _version;

	Window *_stage;
	Common::Array<Window *> _windowList;
	Common::Array<Window *> _windowsToForget;

	struct WindowEvent {
		Window *window;
		LEvent event;
	};
	Common::Array<WindowEvent> _windowEvents;	// waiting to be sent, oldest first
	Window *_currentWindow;
	Window *_cursorWindow;
	Cursor *_xobjCursor;

	Graphics::MacPatterns _director3Patterns;
	Graphics::MacPatterns _director3QuickDrawPatterns;
	PatternTile _builtinTiles[kNumBuiltinTiles];

	Common::HashMap<CastMemberID, PaletteV4> _loadedPalettes;
	byte _winD3Palettes[7][768]; // computed, referenced by _loadedPalettes
	Common::HashMap<CastMemberID, PaletteV4> _loaded16Palettes;
	PaletteV4 _loaded4Palette;

	Graphics::ManagedSurface *_surface;
	Graphics::Primitives *_primitives;

	StartOptions _options;

public:
	const Common::Array<Window *> *getWindowList() { return &_windowList; }

	int _tickBaseline;
	Common::Path _traceLogFile;

	uint16 _framesRan = 0; // used by kDebugFewFramesOnly
	bool _noFatalLingoError = false;

	bool _firstMovie = true;
};

// An extension of MacPlotData for interfacing with inks and patterns without
// needing extra surfaces.
struct DirectorPlotData {
	DirectorEngine *d = nullptr;
	Graphics::ManagedSurface *dst = nullptr;

	Common::Rect destRect;
	Common::Point srcPoint;

	Graphics::ManagedSurface *srf = nullptr;
	Graphics::ManagedSurface *srfMask = nullptr;
	// A text field: srfMask has its glyphs, fieldBoxMask the boxes around its text
	Graphics::ManagedSurface *fieldBoxMask = nullptr;
	const Common::Array<uint32> *fieldBoxColors = nullptr;
	int fieldShadow = 0;	// of the box
	int textShadow = 0;	// of the text itself
	// Mask ink with a deeper mask: the share of the destination per colour component
	const Graphics::Surface *maskColor = nullptr;
	MacShape *ms = nullptr;

	SpriteType sprite = kInactiveSprite;
	bool oneBitImage = false;
	// An 8-bit bitmap drawn at another size than its own
	bool stretched = false;
	InkType ink = kInkTypeCopy;
	uint32 colorWhite;
	uint32 colorBlack;
	int alpha = 0;
	bool blendMode = false; // drawn with the blend ink or the blend flag, whatever the amount

	uint32 backColor;
	uint32 foreColor;
	bool applyColor = false;
	bool skipBackColor = false; // leave out the pixels of backColor with any ink
	bool srcAlpha = false; // composite srf by its alpha channel (anti-aliased rich text)
	const Graphics::Surface *alphaMask = nullptr; // per-pixel source share, sized like srf (D7 32-bit bitmaps)

	// graphics.cpp
	void setApplyColor();
	uint32 preprocessColor(uint32 src);
	void inkBlitShape(Common::Rect &srcRect);
	void inkBlitSurface(Common::Rect &srcRect, const Graphics::Surface *mask);
	void inkBlitField(const Common::Rect &srcRect);
	void inkBlitAntiAliased(const Common::Rect &srcRect, const Graphics::Surface *mask, const Graphics::Surface *original, int level);

	DirectorPlotData(DirectorEngine *d_, SpriteType s, InkType i, int a, uint32 b, uint32 f) : d(d_), sprite(s), ink(i), alpha(a), backColor(b), foreColor(f) {
		colorWhite = d->_wm->_colorWhite;
		colorBlack = d->_wm->_colorBlack;
	}

	DirectorPlotData(const DirectorPlotData &old) : d(old.d), sprite(old.sprite),
	                                                ink(old.ink), alpha(old.alpha), blendMode(old.blendMode),
	                                                backColor(old.backColor), foreColor(old.foreColor),
	                                                srf(old.srf), dst(old.dst),
	                                                destRect(old.destRect), srcPoint(old.srcPoint),
	                                                colorWhite(old.colorWhite), colorBlack(old.colorBlack),
	                                                applyColor(old.applyColor), skipBackColor(old.skipBackColor), srcAlpha(old.srcAlpha),
	                                                alphaMask(old.alphaMask) {
		if (old.ms) {
			ms = new MacShape(*old.ms);
		} else {
			ms = nullptr;
		}
	}

	DirectorPlotData &operator=(const DirectorPlotData &);

	~DirectorPlotData() {
		if (ms)
			delete ms;
	}
};

// graphics.cpp
void drawMacOval(Graphics::Primitives &primitives, const Common::Rect &rect, bool filled, uint32 color, void *data);
void drawMacRoundRect(Graphics::Primitives &primitives, const Common::Rect &rect, int ovalWidth, int ovalHeight, bool filled, uint32 color, void *data);
void drawWindowsOval(Graphics::Primitives &primitives, const Common::Rect &rect, int lineSize, bool filled, uint32 color, void *data);
void drawWindowsRoundRect(Graphics::Primitives &primitives, const Common::Rect &r, int ovalWidth, int ovalHeight, int penSize, uint32 color, void *data);
void buildImagingInverseTable(Common::Array<byte> &table, const byte *pal, int n);

extern DirectorEngine *g_director;
extern Debugger *g_debugger;

} // End of namespace Director

#endif
