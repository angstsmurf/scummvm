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

#include "graphics/macgui/macwidget.h"

#include "director/director.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/castmember/bitmap.h"
#include "director/castmember/castmember.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/movie.h"
#include "director/castmember/shape.h"
#include "director/castmember/text.h"

namespace Director {

Sprite::Sprite(Frame *frame) {
	_frame = frame;
	_score = _frame ? _frame->getScore() : nullptr;
	_movie = _score ? _score->getMovie() : nullptr;

	_matte = nullptr;
	_puppet = false;
	_autoPuppet = kAPNone; // Based on Director in a Nutshell, page 15
	_cast = nullptr;
	reset();
}

void Sprite::reset() {
	_copyBackMask = static_cast<uint32>(kSCBNoMask);
	_scriptId = CastMemberID(0, 0);
	_colorcode = 0;
	_blendAmount = 0;
	_unk3 = 0;

	_enabled = false;
	_castId = CastMemberID(0, 0);
	_pattern = 0;

	_spriteType = kInactiveSprite;
	_inkData = 0;
	_ink = kInkTypeCopy;
	_trails = false;

	if (_matte)
		delete _matte;
	_matte = nullptr;
	if (_cast) {
		_cast->decRefCount();
		_cast = nullptr;
	}

	_thickness = 0;
	_locZSet = false;
	_locZ = 0;
	_width = 0;
	_height = 0;
	_reportedWidth = -1;
	_reportedHeight = -1;
	_moveable = false;
	_editable = false;
	_immediate = false;
	_backColor = g_director->_wm->_colorWhite;
	_foreColor = g_director->_wm->_colorWhite;
	_backColorIndex = 0;
	_foreColorIndex = 0;

	_volume = 0;
	_stretch = false;

	_spriteListIdx = 0; // D6+

	// D7+
	_flags = 0;
	_fgColorG = _fgColorB = 0;
	_bgColorG = _bgColorB = 0;
	_angleRot = 0;
	_angleSkew = 0;
}

Sprite& Sprite::operator=(const Sprite &sprite) {
	if (this == &sprite) {
		return *this;
	}

	_copyBackMask = sprite._copyBackMask;
	_frame = sprite._frame;
	_score = sprite._score;
	_movie = sprite._movie;

	_scriptId = sprite._scriptId;
	_colorcode = sprite._colorcode;
	_blendAmount = sprite._blendAmount;
	_unk3 = sprite._unk3;

	_enabled = sprite._enabled;
	_castId = sprite._castId;
	_pattern = sprite._pattern;

	_spriteType = sprite._spriteType;
	_inkData = sprite._inkData;
	_ink = sprite._ink;
	_trails = sprite._trails;

	_cast = sprite._cast;
	if (_cast)
		_cast->incRefCount();

	if (_matte)
		delete _matte;
	_matte = nullptr;

	_thickness = sprite._thickness;
	_locZSet = sprite._locZSet;
	_locZ = sprite._locZ;
	_startPoint = sprite._startPoint;
	_width = sprite._width;
	_height = sprite._height;
	_reportedWidth = sprite._reportedWidth;
	_reportedHeight = sprite._reportedHeight;
	_moveable = sprite._moveable;
	_editable = sprite._editable;
	_puppet = sprite._puppet;
	_autoPuppet = sprite._autoPuppet;
	_immediate = sprite._immediate;
	_backColor = sprite._backColor;
	_foreColor = sprite._foreColor;
	_backColorIndex = sprite._backColorIndex;
	_foreColorIndex = sprite._foreColorIndex;

	_volume = sprite._volume;
	_stretch = sprite._stretch;

	_spriteInfo = sprite._spriteInfo;
	_spriteListIdx = sprite._spriteListIdx;

	_flags = sprite._flags;
	_fgColorG = sprite._fgColorG;
	_fgColorB = sprite._fgColorB;
	_bgColorG = sprite._bgColorG;
	_bgColorB = sprite._bgColorB;
	_angleRot = sprite._angleRot;
	_angleSkew = sprite._angleSkew;
	_hasQuad = sprite._hasQuad;
	memcpy(_quad, sprite._quad, sizeof(_quad));

	_behaviors = sprite._behaviors;

	return *this;
}

bool Sprite::operator==(const Sprite &sprite) {
	return _spriteType == sprite._spriteType &&
		_castId == sprite._castId &&
		_startPoint == sprite._startPoint &&
		_width == sprite._width &&
		_height == sprite._height &&
		_ink == sprite._ink &&
		_foreColorIndex == sprite._foreColorIndex &&
		_backColorIndex == sprite._backColorIndex &&
		_blendAmount == sprite._blendAmount &&
		_ink == sprite._ink &&
		getDrawThickness() == sprite.getDrawThickness();
}

bool Sprite::hasSameData(const Sprite &sprite) const {
	if (_frame != sprite._frame ||
			_score != sprite._score ||
			_movie != sprite._movie ||
			_scriptId != sprite._scriptId ||
			_colorcode != sprite._colorcode ||
			_blendAmount != sprite._blendAmount ||
			_unk3 != sprite._unk3 ||
			_enabled != sprite._enabled ||
			_castId != sprite._castId ||
			_pattern != sprite._pattern ||
			_spriteType != sprite._spriteType ||
			_inkData != sprite._inkData ||
			_ink != sprite._ink ||
			_trails != sprite._trails ||
			_cast != sprite._cast ||
			_thickness != sprite._thickness ||
			_locZSet != sprite._locZSet ||
			_locZ != sprite._locZ ||
			_startPoint != sprite._startPoint ||
			_width != sprite._width ||
			_height != sprite._height ||
			_reportedWidth != sprite._reportedWidth ||
			_reportedHeight != sprite._reportedHeight ||
			_moveable != sprite._moveable ||
			_editable != sprite._editable ||
			_puppet != sprite._puppet ||
			_autoPuppet != sprite._autoPuppet ||
			_immediate != sprite._immediate ||
			_backColor != sprite._backColor ||
			_foreColor != sprite._foreColor ||
			_backColorIndex != sprite._backColorIndex ||
			_foreColorIndex != sprite._foreColorIndex ||
			_volume != sprite._volume ||
			_stretch != sprite._stretch ||
			_spriteListIdx != sprite._spriteListIdx ||
			_flags != sprite._flags ||
			_fgColorG != sprite._fgColorG ||
			_fgColorB != sprite._fgColorB ||
			_bgColorG != sprite._bgColorG ||
			_bgColorB != sprite._bgColorB ||
			_angleRot != sprite._angleRot ||
			_angleSkew != sprite._angleSkew ||
			_hasQuad != sprite._hasQuad)
		return false;

	if (_hasQuad && memcmp(_quad, sprite._quad, sizeof(_quad)))
		return false;

	if (!(_spriteInfo == sprite._spriteInfo) || _behaviors.size() != sprite._behaviors.size())
		return false;

	for (uint i = 0; i < _behaviors.size(); i++) {
		if (!(_behaviors[i] == sprite._behaviors[i]))
			return false;
	}

	return true;
}

Sprite::Sprite(const Sprite &sprite) {
	_matte = nullptr;
	*this = sprite;
}

Sprite::~Sprite() {
	if (_cast) {
		_cast->decRefCount();
		_cast = nullptr;
	}

	if (_matte) {
		delete _matte;
		_matte = nullptr;
	}
}

bool Sprite::isQDShape() {
	return _spriteType == kRectangleSprite ||
		_spriteType == kRoundedRectangleSprite ||
		_spriteType == kOvalSprite ||
		_spriteType == kLineTopBottomSprite ||
		_spriteType == kLineBottomTopSprite ||
		_spriteType == kOutlinedRectangleSprite ||
		_spriteType == kOutlinedRoundedRectangleSprite ||
		_spriteType == kOutlinedOvalSprite ||
		_spriteType == kThickLineSprite;
}

// The area of a QuickDraw shape that a click inverts. Director calls
// InvertRect, InvertRoundRect or InvertOval, so the pattern doesn't matter.
void Sprite::createQDMatte() {
	Graphics::ManagedSurface tmp;
	tmp.create(_width, _height, g_director->_pixelformat);
	tmp.clear(g_director->_wm->_colorWhite);

	const Common::Rect area(_width, _height);
	const uint32 black = g_director->_wm->_colorBlack;
	Graphics::MacPlotData plotFill(&tmp, nullptr, &g_director->getPatterns(), 1, 0, 0, {1, 1}, black);
	Graphics::Primitives &primitives = g_director->_wm->getDrawPrimitives();

	switch (_spriteType) {
	case kOutlinedRectangleSprite:
	case kRectangleSprite:
		primitives.drawFilledRect1(area, black, &plotFill);
		break;
	case kOutlinedRoundedRectangleSprite:
	case kRoundedRectangleSprite:
		if (g_director->getPlatform() == Common::kPlatformWindows)
			drawWindowsRoundRect(primitives, area, 24, 24, 0, black, &plotFill);
		else
			primitives.drawRoundRect1(area, 12, black, true, &plotFill);
		break;
	case kOutlinedOvalSprite:
	case kOvalSprite:
		if (g_director->getPlatform() == Common::kPlatformWindows)
			drawWindowsOval(primitives, area, 0, true, black, &plotFill);
		else
			primitives.drawEllipse(area.left, area.top, area.right, area.bottom, black, true, &plotFill);
		break;
	default:
		warning("Sprite::createQDMatte Expected shape type but got type %d (%s)", _spriteType, spriteType2str(_spriteType));
		break;
	}

	// Same format as the matte of a bitmap: 0xff inside, 0 outside
	_matte = new Graphics::ManagedSurface(_width, _height, Graphics::PixelFormat::createFormatCLUT8());
	for (int y = 0; y < tmp.h; y++)
		for (int x = 0; x < tmp.w; x++)
			_matte->setPixel(x, y, tmp.getPixel(x, y) == black ? 0xff : 0);
}

const Graphics::Surface *Sprite::getQDMatte() {
	if (!isQDShape() || _ink != kInkTypeMatte)
		return nullptr;
	if (_matte && (_matte->w != _width || _matte->h != _height || _matteType != _spriteType)) {
		delete _matte;
		_matte = nullptr;
	}
	if (!_matte) {
		createQDMatte();
		_matteType = _spriteType;
	}
	return &_matte->rawSurface();
}

MacShape *Sprite::getShape() {
	if (!isQDShape() && (_cast && _cast->_type != kCastShape))
		return nullptr;

	MacShape *shape = new MacShape();

	shape->ink = _ink;
	shape->spriteType = _spriteType;
	shape->foreColor = getScoreForeColor();
	shape->backColor = getScoreBackColor();
	shape->lineSize = _thickness & kTThickness;
	shape->pattern = getPattern();
	shape->tile = nullptr;
	shape->tileRect = nullptr;

	if (shape->pattern > 56 && shape->pattern <= 64) {
		shape->tile = g_director->getTile(shape->pattern - 57);
		shape->tileRect = &g_director->getTileRect(shape->pattern - 57);
	}

	if (g_director->getVersion() >= 300 && shape->spriteType == kCastMemberSprite) {
		if (!_cast) {
			warning("Sprite::getShape(): kCastMemberSprite has no cast defined");
			delete shape;
			return nullptr;
		}

		ShapeCastMember *sc = (ShapeCastMember *)_cast;
		switch (sc->_shapeType) {
		case kShapeRectangle:
			shape->spriteType = sc->_fillType ? kRectangleSprite : kOutlinedRectangleSprite;
			break;
		case kShapeRoundRect:
			shape->spriteType = sc->_fillType ? kRoundedRectangleSprite : kOutlinedRoundedRectangleSprite;
			break;
		case kShapeOval:
			shape->spriteType = sc->_fillType ? kOvalSprite : kOutlinedOvalSprite;
			break;
		case kShapeLine:
			// Director 5 and 7 draw a line member only when it is filled
			// (T_SHPW01). Director 5 also takes the shape type from the
			// direction byte, so one that is neither 5 nor 6, as a line
			// made with new(#shape) has, draws nothing.
			if (g_director->getVersion() >= 500 && (!sc->_fillType ||
					(g_director->getVersion() < 700 && sc->_lineDirection != 5 && sc->_lineDirection != 6))) {
				delete shape;
				return nullptr;
			}
			shape->spriteType = sc->_lineDirection == 6 ? kLineBottomTopSprite : kLineTopBottomSprite;
			break;
		default:
			break;
		}
	}

	// for outlined shapes, line thickness of 1 means invisible.
	shape->lineSize -= 1;

	return shape;
}

// D7 sprites may store a colour as RGB: colorcode bit 0x10 (fore) or 0x20
// (back), R in the colour byte, G and B in extra bytes. Matched against the
// palette at draw time, so a later palette change is followed.
uint32 Sprite::getScoreForeColor() {
	if ((_colorcode & kColorCodeForeRGB) && g_director->getVersion() >= 700)
		return g_director->_wm->findBestColor(_foreColorIndex, _fgColorG, _fgColorB);
	return _foreColor;
}

uint32 Sprite::getScoreBackColor() {
	if ((_colorcode & kColorCodeBackRGB) && g_director->getVersion() >= 700)
		return g_director->_wm->findBestColor(_backColorIndex, _bgColorG, _bgColorB);
	return _backColor;
}

uint32 Sprite::getBackColor() {
	if (!_cast)
		return getScoreBackColor();

	switch (_cast->_type) {
	case kCastText:
	case kCastButton: {
		return _cast->getBackColor();
	}
	default:
		return getScoreBackColor();
	}
}

// Set the colors from a palette index. Returns true if the color changed.
// Sprites store their colors as palette indices in single bytes, so larger
// values set from Lingo wrap around. The Daedalus Encounter sets 3099 and
// 3799 in 16-bit mode to get indices 27 and 215.
static bool setSpriteColor(uint32 index, uint32 &color, uint32 &colorIndex) {
	index &= 0xff;
	uint32 newColor = g_director->transformColor(index);
	bool changed = index != colorIndex || newColor != color;
	colorIndex = index;
	color = newColor;
	return changed;
}

bool Sprite::setForeColor(uint32 index) {
	return setSpriteColor(index, _foreColor, _foreColorIndex);
}

bool Sprite::setBackColor(uint32 index) {
	return setSpriteColor(index, _backColor, _backColorIndex);
}

uint32 Sprite::getForeColor() {
	if (!_cast)
		return getScoreForeColor();

	switch (_cast->_type) {
	case kCastText:
	case kCastButton: {
		return _cast->getForeColor();
	}
	default:
		return getScoreForeColor();
	}
}

bool Sprite::getEditable() {
	if (!_cast)
		return _editable;

	return _editable || _cast->isEditable();
}

// D7: a script makes its sprite a click target only if it handles one of
// the click events (DIRAPI handler mask & 0x1800003). Sprites without one
// are passed over by the mouseDown hit test (FUN_6804fc38).
bool Sprite::scriptTakesClicks(ScriptContext *ctx) {
	return ctx && (ctx->_eventHandlers.contains(kEventMouseDown)
				|| ctx->_eventHandlers.contains(kEventMouseUp)
				|| ctx->_eventHandlers.contains(kEventRightMouseDown)
				|| ctx->_eventHandlers.contains(kEventRightMouseUp));
}

// D7: mouseEnter, mouseLeave and mouseWithin go to the topmost sprite with
// a script that handles one of them (FUN_6804fc38 mask 2), which need not
// be the click target
bool Sprite::scriptTakesRollover(ScriptContext *ctx) {
	return ctx && (ctx->_eventHandlers.contains(kEventMouseEnter)
				|| ctx->_eventHandlers.contains(kEventMouseLeave)
				|| ctx->_eventHandlers.contains(kEventMouseWithin));
}

bool Sprite::respondsToRollover() {
	for (auto &behavior : _behaviors) {
		if (scriptTakesRollover(_movie->getScriptContext(kScoreScript, behavior.memberID)))
			return true;
	}
	return scriptTakesRollover(_movie->getScriptContext(kScoreScript, _scriptId)) ||
		scriptTakesRollover(_movie->getScriptContext(kCastScript, _castId));
}

bool Sprite::respondsToMouse() {
	if (_moveable)
		return true;

	if (_cast && _cast->_type == kCastButton)
		return true;

	// A movie cast member is interactive only when its scripts are enabled:
	// its embedded movie may then have mouse handlers to route clicks into.
	if (_cast && _cast->_type == kCastMovie)
		return ((MovieCastMember *)_cast)->_enableScripts;

	// TODO: Check if we need to check against individual events like below
	// D6 counts any behavior whose script exists, whatever it handles.
	// D7 (DIRAPI FUN_6800ac9e) counts only behaviors with a click handler:
	// a full-stage mouseWithin sprite must not catch the clicks for the
	// sprites under it (Bad Milk phone carousel).
	// A behavior pointing at a cast slot without a script counts in
	// neither: the click goes to the sprite below (T_EVNT54 in the D6 and
	// D7 projectors; Egypt's image pages, over the "Zoom" labels)
	if (g_director->getVersion() >= 600) {
		bool d7 = g_director->getVersion() >= 700;
		for (auto &behavior : _behaviors) {
			ScriptContext *ctx = _movie->getScriptContext(kScoreScript, behavior.memberID);
			if (ctx && (!d7 || scriptTakesClicks(ctx)))
				return true;
		}
	}

	ScriptContext *spriteScript = _movie->getScriptContext(kScoreScript, _scriptId);
	if (spriteScript && (spriteScript->_eventHandlers.contains(kEventGeneric)
					|| spriteScript->_eventHandlers.contains(kEventMouseDown)
					|| spriteScript->_eventHandlers.contains(kEventMouseUp)))
		return true;

	ScriptContext *castScript = _movie->getScriptContext(kCastScript, _castId);
	if (castScript && (castScript->_eventHandlers.contains(kEventMouseDown)
					|| castScript->_eventHandlers.contains(kEventMouseUp)))
		return true;

	return false;
}

bool Sprite::isActive() {
	if (_moveable)
		return true;

	if (_cast && _cast->_type == kCastButton)
		return true;

	// A D6 sprite script is a behavior, and it makes the sprite take a
	// highlight like a D5 sprite script does (T_HILT01 in D6-unit).
	// D7 isn't checked.
	if (g_director->getVersion() >= 600 && g_director->getVersion() < 700) {
		for (auto &behavior : _behaviors) {
			if (_movie->getScriptContext(kScoreScript, behavior.memberID))
				return true;
		}
	}

	return (_movie->getScriptContext(kScoreScript, _scriptId) != nullptr)
		|| (_movie->getScriptContext(kCastScript, _castId) != nullptr);
}

bool Sprite::shouldHilite() {
	if (!isActive())
		return false;

	if (_moveable)
		return false;

	if (_cast) {
		// Restrict to bitmap cast members, and from D5 on to shape members
		// as well, by the same rule (T_HILT01 in D5-unit).
		// Buttons also hilite on click, but they have their own check.
		if (_cast->_type != kCastBitmap &&
				!(_cast->_type == kCastShape && g_director->getVersion() >= 500))
			return false;

		if (g_director->getVersion() >= 300) {
			// The Auto Hilite flag was introduced in D3.

			CastMemberInfo *castInfo = _cast->getInfo();
			// D6 doesn't highlight a shape member for its Auto Hilite
			// flag, only for matte ink (T_HILT01 in D6-unit: a member
			// with the flag and copy ink stays plain). Not known whether
			// a flag that is off stops a matte one.
			if (_cast->_type == kCastShape && g_director->getVersion() >= 600 &&
					g_director->getVersion() < 700)
				castInfo = nullptr;
			if (castInfo)
				return castInfo->autoHilite;

			// If there's no cast info, fall back to the old matte check.
			// In D4 or above, there should always be a cast info,
			// but in D3, it is not present unless you set a cast member's
			// name, script, etc.
		}
	} else {
		// QuickDraw shapes may also hilite on click, but not lines.
		if (!isQDShape() || _spriteType == kLineTopBottomSprite || _spriteType == kLineBottomTopSprite)
			return false;
	}

	return _ink == kInkTypeMatte;
}

// The pattern of a QuickDraw shape is stored where other sprites have
// their member, and Lingo reads it back as the member.
CastMemberID Sprite::getLingoCastId() {
	if (isQDShape() && !_cast && _pattern)
		return CastMemberID(_pattern, _castId.castLib ? _castId.castLib : DEFAULT_CAST_LIB);
	return _castId;
}

uint16 Sprite::getPattern() {
	if (!_cast) {
		if (isQDShape())
			return _pattern;
	} else if (_cast->_type == kCastShape) {
		return ((ShapeCastMember *)_cast)->_pattern;
	}

	return 0;
}

void Sprite::setPattern(uint16 pattern) {
	switch (_spriteType) {
	case kRectangleSprite:
	case kRoundedRectangleSprite:
	case kOvalSprite:
	case kLineTopBottomSprite:
	case kLineBottomTopSprite:
	case kOutlinedRectangleSprite:
	case kOutlinedRoundedRectangleSprite:
	case kOutlinedOvalSprite:
		_pattern = pattern;
		break;

	case kCastMemberSprite:
		// TODO
		warning("Sprite::setPattern(): kCastMemberSprite");
		return;

	default:
		return;
	}
}

void Sprite::setAutoPuppet(AutoPuppetProperty property, bool value) {
	// Skip this if we're not in D6 or above (auto-puppet is introduced in D6)
	if (_puppet || g_director->getVersion() < 600)
		return;

	if (value)
		_autoPuppet |= (1 << property);
	else
		_autoPuppet &= ~(1 << property);
}

bool Sprite::getAutoPuppet(AutoPuppetProperty property) {
	return (_autoPuppet & (1 << property)) != 0;
}

void Sprite::setWidth(int w) {
	_width = MAX<int>(w, 0);
	_reportedWidth = -1;

	// Based on Director in a Nutshell, page 15
	setAutoPuppet(kAPWidth, true);
}

void Sprite::setHeight(int h) {
	_height = MAX<int>(h, 0);
	_reportedHeight = -1;

	// Based on Director in a Nutshell, page 15
	setAutoPuppet(kAPHeight, true);
}

// An unstretched sprite is drawn at the size of
// its member, no matter what size the channel stores.
bool Sprite::usesMemberSize() {
	if (_cast && _cast->neverStretches())
		return true;
	if (!_cast || _stretch)
		return false;

	switch (_cast->_type) {
	case kCastShape:
	case kCastText:
	case kCastButton:
		return false;
	default:
		return true;
	}
}

// D7 gives an unstretched QuickDraw shape the size of its member too,
// and it has none
bool Sprite::isUnsizedQDShape() {
	return g_director->getVersion() >= 700 && !_cast && !_stretch && isQDShape();
}

// A field that does not grow with its text is drawn at the size of its
// member's box, whatever size the score gives the sprite
bool Sprite::isFixedField() {
	return _cast && _cast->_type == kCastText && !isButtonSprite(_spriteType) &&
		!((TextCastMember *)_cast)->growsWithText() && !((TextCastMember *)_cast)->takesSpriteSize();
}

int Sprite::getDrawnWidth() {
	if (isUnsizedQDShape())
		return 0;
	if (isFixedField())
		return ((TextCastMember *)_cast)->getFixedFieldSize().x;
	return usesMemberSize() ? _cast->getInitialRect().width() + _cast->getScrollBarWidth() : _width;
}

int Sprite::getDrawnHeight() {
	if (isUnsizedQDShape())
		return 0;
	if (isFixedField())
		return ((TextCastMember *)_cast)->getFixedFieldSize().y;
	return usesMemberSize() ? _cast->getInitialRect().height() : _height;
}

static void rotateBox(double (&quad)[4][2], const Common::Rect &box, int32 rotation, int32 skew) {
	const double rot = (rotation % 36000) * 0.00017453292519943294;
	const double both = (skew % 36000) * 0.00017453292519943294 + rot;
	const double sinX = sin(rot), cosX = cos(rot), sinY = sin(both), cosY = cos(both);
	for (int i = 0; i < 4; i++) {
		const double x = (i == 1 || i == 2) ? box.right : box.left, y = i >= 2 ? box.bottom : box.top;
		quad[i][0] = x * cosX - y * sinY;
		quad[i][1] = x * sinX + y * cosY;
	}
}

bool Sprite::isTransformed() {
	return g_director->getVersion() >= 700 && !_hasQuad && _cast && _cast->canTransform() &&
		(_angleRot % 36000 || _angleSkew % 36000 || (_thickness & kTFlip));
}

// Measured in Director 7 and 8.5, and read from Dirapi.dll 0x6806977d: the box is
// skewed and rotated clockwise around the registration point. A flip is half a turn
// of one or both of the angles.
bool Sprite::getQuad(double (&quad)[4][2]) {
	if (_hasQuad) {
		for (int i = 0; i < 4; i++) {
			quad[i][0] = _quad[i][0];
			quad[i][1] = _quad[i][1];
		}
		return true;
	}
	if (!isTransformed())
		return false;

	int32 rotation = _angleRot, skew = _angleSkew;
	if (_thickness & kTFlipH) {
		rotation += 18000;
		skew += 18000;
	}
	if (_thickness & kTFlipV)
		skew += 18000;
	const Common::Rect box = _cast->getBbox(getDrawnWidth(), getDrawnHeight());
	rotateBox(quad, box, rotation, skew);
	for (int i = 0; i < 4; i++) {
		quad[i][0] += _startPoint.x;
		quad[i][1] += _startPoint.y;
	}
	return true;
}

// Rounding errors can make the bounds of right angles one pixel bigger, and they do
// so in Director too
static Common::Rect getQuadBounds(const double (&quad)[4][2]) {
	double left = quad[0][0], top = quad[0][1], right = left, bottom = top;
	for (int i = 1; i < 4; i++) {
		left = MIN(left, quad[i][0]);
		right = MAX(right, quad[i][0]);
		top = MIN(top, quad[i][1]);
		bottom = MAX(bottom, quad[i][1]);
	}
	return Common::Rect((int16)floor(left), (int16)floor(top), (int16)ceil(right), (int16)ceil(bottom));
}

// Where the mask of a Mask ink sprite lies, relative to the registration point
// of the picture. The first Mac players line up the top left corners of the two
// paint windows (version 2.2, 0x7992), later ones the registration points.
Common::Rect Sprite::getMaskRect(const BitmapCastMember *picture, BitmapCastMember *mask) {
	if (!usesQuickDrawScaling())
		return mask->getBbox();

	Common::Rect rect = mask->_initialRect;
	rect.translate(picture->_boundingRect.left - picture->_regX - mask->_boundingRect.left,
		picture->_boundingRect.top - picture->_regY - mask->_boundingRect.top);
	return rect;
}

// Up to D6, the box of a Mask ink sprite holds both the picture and the mask,
// see getMaskRect(). Where the mask reaches outside the
// picture, the sprite is white (T_MASK01 in D4-unit and D5-unit; VideoWorks II
// 2.2 does so at 0x79f0). A mask that isn't 1-bit is ignored. Director 7 keeps
// to the picture. The result is empty when the picture's own box is enough.
Common::Rect Sprite::getMaskBounds() {
	if (g_director->getVersion() >= 700 || _ink != kInkTypeMask || !_cast || _cast->_type != kCastBitmap)
		return Common::Rect();

	Movie *movie = _movie ? _movie : g_director->getCurrentMovie();
	CastMember *member = movie ? movie->getCastMember(CastMemberID(_castId.member + 1, _castId.castLib)) : nullptr;
	if (!member || member->_type != kCastBitmap)
		return Common::Rect();
	BitmapCastMember *mask = (BitmapCastMember *)member;
	const Common::Rect own = _cast->getBbox(), other = getMaskRect((const BitmapCastMember *)_cast, mask);
	if (mask->_bitsPerPixel != 1 || !mask->_picture || own.isEmpty() || other.isEmpty() || own.contains(other))
		return Common::Rect();

	Common::Rect bounds = own;
	bounds.extend(other);
	return bounds;
}

// The bounds of the sprite on the stage, or with unstretched its box before
// it is rotated, skewed or flipped
Common::Rect Sprite::getBbox(bool unstretched) {
	if (!unstretched && isWarped()) {
		double quad[4][2];
		getQuad(quad);
		return getQuadBounds(quad);
	}

	int16 width = getDrawnWidth();
	int16 height = getDrawnHeight();
	Common::Rect result(width, height);
	// If this is a cast member, use the cast member's getBbox function
	// so we start with a rect containing the correct registration offset.
	if (_cast)
		result = _cast->getBbox(width, height);

	// A stretched sprite keeps its size, and picture and mask are squeezed into it
	if (usesMemberSize()) {
		const Common::Rect bounds = getMaskBounds();
		if (!bounds.isEmpty())
			result = bounds;
	}

	// The origin of the rect should be at the registration offset,
	// e.g. for bitmap sprites this defaults to the centre.
	// Now we move the rect to the correct spot.
	Common::Point startPos = _startPoint;
	result.translate(startPos.x, startPos.y);

	// A shape without a width or height has the rect(0, 0, 0, 0) in D7; a bitmap
	// keeps its place (T_SPRT40 in D7-unit)
	if (g_director->getVersion() >= 700 && _cast && _cast->_type == kCastShape && (!width || !height))
		return Common::Rect();
	return result;

}

// Scales with rounding, as MapPoint does
static int scaleRounded(int value, int from, int to) {
	if (!from || from == to)
		return value;
	const int product = value * to;
	return (product + (product < 0 ? -(from / 2) : from / 2)) / from;
}

// The angle plus the whole turns that take it closest to the old one
static double nearestTurn(double old, double angle) {
	const double turns = (old - angle) / 360.0;
	return trunc(turns + (turns >= 0.0 ? 0.5 : -0.5)) * 360.0 + angle;
}

// A rotated or skewed sprite is stretched into the new bounds as it is drawn, which
// changes its angles too (Dirapi.dll 0x6806985f in Director 8.5; measured in 7 as well)
bool Sprite::setTransformedBbox(int l, int t, int r, int b) {
	if (g_director->getVersion() < 700 || _hasQuad || !_cast || !_cast->canTransform())
		return false;
	const int width = getDrawnWidth(), height = getDrawnHeight();
	const bool flipH = _thickness & kTFlipH, flipV = _thickness & kTFlipV;
	// Whole turns count here
	if ((!_angleRot && !_angleSkew && !flipH && !flipV) || !width || !height)
		return false;

	const Common::Rect natural = _cast->getInitialRect();
	Common::Point reg = _cast->getRegistrationOffset();
	if (flipH)
		reg.x = natural.width() - reg.x;
	if (flipV)
		reg.y = natural.height() - reg.y;
	Common::Rect box(width, height);
	box.translate(-(reg.x * width / MAX<int>(natural.width(), 1)), -(reg.y * height / MAX<int>(natural.height(), 1)));

	double quad[4][2];
	rotateBox(quad, box, _angleRot, _angleSkew);
	for (int i = 0; i < 4; i++) {
		quad[i][0] += _startPoint.x;
		quad[i][1] += _startPoint.y;
	}
	const Common::Rect old = getQuadBounds(quad);
	const double scaleX = (double)(r - l) / MAX<int>(old.width(), 1), scaleY = (double)(b - t) / MAX<int>(old.height(), 1);
	for (int i = 0; i < 4; i++) {
		quad[i][0] *= scaleX;
		quad[i][1] *= scaleY;
	}

	const double bottomX = quad[2][0] - quad[3][0], bottomY = quad[2][1] - quad[3][1];
	const double leftX = quad[0][0] - quad[3][0], leftY = quad[0][1] - quad[3][1];
	const double rot = atan2(bottomY, bottomX) * 180.0 / M_PI;
	const double skew = 90.0 - (rot - atan2(leftY, leftX) * 180.0 / M_PI);
	const double oldRot = _angleRot / 100.0, oldSkew = _angleSkew / 100.0;
	const double newRot = nearestTurn(oldRot, rot), newSkew = nearestTurn(oldSkew, skew);

	_width = (int16)(sqrt(bottomX * bottomX + bottomY * bottomY) + 0.5);
	_height = (int16)(sqrt(leftX * leftX + leftY * leftY) + 0.5);
	_reportedWidth = _reportedHeight = -1;
	if (newRot != oldRot)
		_angleRot = (int32)(newRot * 100.0);
	if (newSkew != oldSkew)
		_angleSkew = (int32)(newSkew * 100.0);
	_startPoint.x = l + scaleRounded(_startPoint.x - old.left, old.width(), r - l);
	_startPoint.y = t + scaleRounded(_startPoint.y - old.top, old.height(), b - t);

	setAutoPuppet(kAPBbox, true);
	return true;
}

void Sprite::setBbox(int l, int t, int r, int b) {
	if (setTransformedBbox(l, t, r, b))
		return;

	_width = r - l;
	_height = b - t;
	_reportedWidth = _reportedHeight = -1;

	Common::Rect source(_width, _height);
	if (_cast) {
		source = _cast->getBbox(_width, _height);
	}
	_startPoint.x = (int16)(l - source.left);
	_startPoint.y = (int16)(t - source.top);

	if (_width < 0 || _height < 0)
		_width = _height = 0;

	// Based on Director in a Nutshell, page 15
	setAutoPuppet(kAPBbox, true);
}

Common::Point Sprite::getPosition() {
	return _startPoint;
}

void Sprite::setPosition(int x, int y) {
	// A warped sprite moves with its corners
	if (_hasQuad) {
		for (int i = 0; i < 4; i++) {
			_quad[i][0] += x - _startPoint.x;
			_quad[i][1] += y - _startPoint.y;
		}
	}
	_startPoint = Common::Point(x, y);

	// Based on Director in a Nutshell, page 15
	setAutoPuppet(kAPLoc, true);
}

SpriteType Sprite::getMemberType() {
	if (_spriteType != kCastMemberSprite || !_cast)
		return _spriteType;

	switch (_cast->_type) {
	case kCastBitmap:
		return kBitmapSprite;
	case kCastText:
		return kTextSprite;
	case kCastButton:
		switch (((TextCastMember *)_cast)->_buttonType) {
		case kTypeButton:
			return kButtonSprite;
		case kTypeCheckBox:
			return kCheckboxSprite;
		case kTypeRadio:
			return kRadioButtonSprite;
		default:
			break;
		}
		break;
	default:
		break;
	}

	return _spriteType;
}

bool Sprite::checkSpriteType() {
	// check whether the sprite type match the cast type
	// if it doesn't match, then we treat it as transparent
	// this happens in warlock-mac data/stambul/c up
	if (_spriteType == kBitmapSprite && !(_cast->_type == kCastBitmap || _cast->_type == kCastFilmLoop)) {
		if (debugChannelSet(4, kDebugImages))
			warning("Sprite::checkSpriteType: Didn't render sprite due to the sprite type mismatch with cast type");
		return false;
	}

	// Picture members (PICT) are kept as bitmap members here, but before D5
	// they have a sprite type of their own, and neither type draws a member of
	// the other kind (the "Where am I?" pages in the demo of Anatomy &
	// Anaesthesia of the Mandibular Nerve).
	if (g_director->getVersion() < 500 && (_spriteType == kBitmapSprite || _spriteType == kPictSprite)) {
		bool isPicture = _cast->_type == kCastBitmap && ((BitmapCastMember *)_cast)->_isPict;
		if (isPicture != (_spriteType == kPictSprite))
			return false;
	}

	// D5 scores give every member sprite type 16, and the D5 player draws
	// nothing for one that Lingo sets to the old bitmap type 1 (T_UPDS01 in
	// D5-unit). D6 isn't checked.
	if (_spriteType == kBitmapSprite && g_director->getVersion() >= 500 && g_director->getVersion() < 600)
		return false;

	// The other way round as well: Director 3 draws nothing for a text
	// sprite that shows a bitmap (the last page of the ClarisWorks Tour).
	// Setting the castNum in D4 changes the type, so leave D4+ alone.
	if (_spriteType == kTextSprite && _cast->_type == kCastBitmap &&
			g_director->getVersion() >= 300 && g_director->getVersion() < 400)
		return false;

	return true;
}

void Sprite::setCast(CastMemberID memberID) {
	/**
	 * There are two things we need to take into account here:
	 *   1. The cast member's type
	 *   2. The sprite's type
	 * If the two types do not align, the sprite should not render.
	 *
	 * Before D4, you needed to manually set a sprite's type along
	 * with its castNum.
	 *
	 * Starting in D4, setting a sprite's castNum also set its type
	 * to an appropriate default.
	 */

	_castId = memberID;
	if (_cast) {
		_cast->decRefCount();
	}
	_cast = _movie->getCastMember(_castId);

	if (_cast) {
		_cast->incRefCount();

		// The size of the sprite stays as stored: getBbox() takes the
		// size of the member where it applies. Only a button is sized
		// through the sprite.
		if (!_stretch && _cast->_type == kCastButton) {
			Common::Rect dims = _cast->getInitialRect();
			_width = dims.width();
			_height = dims.height();
		}

	} else {
		if (_castId.member != 0 && debugChannelSet(4, kDebugImages))
			warning("Sprite::setCast(): %s is null", memberID.asString().c_str());
	}
}


Common::String Sprite::formatInfo() {
	return Common::String::format("castId: %s, [inkData: 0x%02x [ink: %s, trails: %d, stretch: %d, line: %d], %dx%d@%d,%d type: %d (%s) fg: %08x bg: %08x], script: %s, colorcode: 0x%x, blendAmount: 0x%x, unk3: 0x%x, puppet: %d, moveable: %d",
		_castId.asString().c_str(), _inkData,
		inkType2str(_ink), _trails, _stretch, _thickness,
		_width, _height, _startPoint.x, _startPoint.y,
		_spriteType, spriteType2str(_spriteType), _foreColor, _backColor,
		_scriptId.asString().c_str(), _colorcode, _blendAmount, _unk3,
		_puppet, _moveable);
}

void Sprite::replaceFrom(Sprite *nextSprite) {
	if (!nextSprite)
		return;

	if (nextSprite->_copyBackMask & kSCBScriptId)
		_scriptId = nextSprite->_scriptId;
	// Copy all the behavior scripts
	_behaviors = nextSprite->_behaviors;
	_spriteInfo = nextSprite->_spriteInfo;
	if (nextSprite->_copyBackMask & kSCBSpriteListIdx)
		_spriteListIdx = nextSprite->_spriteListIdx;

	if (_puppet) {
		// Whole sprite is in puppet mode.
		// The only thing we want to copy over is the script ID.
		return;
	}

	// The score's rect replaces a quad set from Lingo
	bool keepRect = getAutoPuppet(kAPBbox) || getAutoPuppet(kAPRect);
	if (!keepRect)
		_hasQuad = false;

	// D7 keeps the editable that Lingo set (T_FOCP01)
	bool editable = getAutoPuppet(kAPEditable) ? _editable : nextSprite->_editable;

	bool immediate = _immediate;

	// Copy over all the sprite fields from one to another.
	// For D6+, exclude individual fields with autopuppet switched on
	if (nextSprite->_copyBackMask & kSCBSpriteType)
		_spriteType = nextSprite->_spriteType;

	if (nextSprite->_copyBackMask & kSCBEnabled)
		_enabled = nextSprite->_enabled;

	if (!getAutoPuppet(kAPInk) && (nextSprite->_copyBackMask & kSCBInk)) {
		_inkData = nextSprite->_inkData;
		_ink = nextSprite->_ink;
		_trails = nextSprite->_trails;
		// A size set from Lingo stays stretched to that size
		if (!keepRect && !getAutoPuppet(kAPWidth) && !getAutoPuppet(kAPHeight))
			_stretch = nextSprite->_stretch;
	}
	if (!getAutoPuppet(kAPForeColor) && (nextSprite->_copyBackMask & kSCBForeColor)) {
		_foreColor = nextSprite->_foreColor;
		_foreColorIndex = nextSprite->_foreColorIndex;
		_fgColorB = nextSprite->_fgColorB;
		_fgColorG = nextSprite->_fgColorG;
	}
	if (!getAutoPuppet(kAPBackColor) && (nextSprite->_copyBackMask & kSCBBackColor)) {
		_backColor = nextSprite->_backColor;
		_backColorIndex = nextSprite->_backColorIndex;
		_bgColorB = nextSprite->_bgColorB;
		_bgColorG = nextSprite->_bgColorG;
	}
	if (!getAutoPuppet(kAPCast) && !getAutoPuppet(kAPMember)) {
		if (nextSprite->_copyBackMask & kSCBCastId) {
			_castId = nextSprite->_castId;
			if (_cast)
				_cast->decRefCount();
			_cast = nextSprite->_cast;
			if (_cast)
				_cast->incRefCount();
		}
		if (nextSprite->_copyBackMask & kSCBSpriteListIdx)
			_spriteListIdx = nextSprite->_spriteListIdx;
	}
	// Separately: D4 keeps a Lingo change to the locV of a non-puppet when
	// the next frame only moves it sideways, and vice versa (T_SPRT16)
	//
	// Director 7 leaves a sprite where it is for as long as it is moveable,
	// whatever the score does with it.
	bool keepLoc = getAutoPuppet(kAPLoc) || keepRect ||
		(g_director->getVersion() >= 700 && _moveable && nextSprite->_moveable);
	if (!keepLoc) {
		if (!getAutoPuppet(kAPLocH) && (nextSprite->_copyBackMask & kSCBLocH))
			_startPoint.x = nextSprite->_startPoint.x;
		if (!getAutoPuppet(kAPLocV) && (nextSprite->_copyBackMask & kSCBLocV))
			_startPoint.y = nextSprite->_startPoint.y;
	}
	// height and width seem to be copied back if the cast ID changes (e.g. intro of sabotenman)
	if (!getAutoPuppet(kAPHeight) && !keepRect && ((nextSprite->_copyBackMask & kSCBCastId) || (nextSprite->_copyBackMask & kSCBHeight))) {
		_height = nextSprite->_height;
		_reportedHeight = -1;
	}
	if (!getAutoPuppet(kAPWidth) && !keepRect && ((nextSprite->_copyBackMask & kSCBCastId) || (nextSprite->_copyBackMask & kSCBWidth))) {
		_width = nextSprite->_width;
		_reportedWidth = -1;
	}
	if (!getAutoPuppet(kAPMoveable) && (nextSprite->_copyBackMask & kSCBMoveable)) {
		_colorcode = nextSprite->_colorcode;
		_editable = nextSprite->_editable;
		_moveable = nextSprite->_moveable;
	}
	if (!getAutoPuppet(kAPBlend) && (nextSprite->_copyBackMask & kSCBBlendAmount))
		_blendAmount = nextSprite->_blendAmount;
	if (!getAutoPuppet(kAPThickness) && (nextSprite->_copyBackMask & kSCBThickness))
		_thickness = nextSprite->_thickness;
	if (nextSprite->_copyBackMask & kSCBAngle) {
		if (!keepRect && !getAutoPuppet(kAPRotation))
			_angleRot = nextSprite->_angleRot;
		if (!keepRect && !getAutoPuppet(kAPSkew))
			_angleSkew = nextSprite->_angleSkew;
	}
	if (nextSprite->_copyBackMask & kSCBPattern)
		_pattern = nextSprite->_pattern;
	if (!getAutoPuppet(kAPLocZ))
		_locZSet = false;

	// Persist the immediate flag
	_immediate = immediate;

	_editable = editable;

}


} // End of namespace Director
