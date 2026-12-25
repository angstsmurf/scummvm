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

#include "director/director.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/images.h"
#include "director/picture.h"
#include "director/quadmap.h"
#include "director/sprite.h"
#include "director/types.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/castmember/bitmap.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/filmloop.h"
#include "director/castmember/movie.h"
#include "director/castmember/text.h"

#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macbutton.h"

namespace Director {

Channel::Channel(Score *sc, Sprite *sp, int priority) {
	_score = sc;
	if (!sp)
		_sprite = nullptr;
	else
		_sprite = new Sprite(*sp);

	_widget = nullptr;
	_widgetStretch = 0;
	_widgetEnlarged = false;
	_constraint = 0;
	_mask = nullptr;

	_priority = priority;

	_movieRate = 0.0;
	_movieTime = 0;
	_startTime = 0;
	_stopTime = 0;

	_filmLoopFrame = 0;

	_visible = true;
	_widgetDirty = true;
	_needsDraw = false;
	_hideFromStage = false;
	_lastTrail = false;
	_hasDragPosition = false;
	_hasLingoBbox = false;
	_hasMemberlessBbox = false;

	_scriptInstanceList.type = ARRAY;
	_scriptInstanceList.u.farr = new FArray;

	if (sp) {
		_startFrame = sp->_spriteInfo.startFrame;
		_endFrame = sp->_spriteInfo.endFrame;
	} else {
		_startFrame = -1;
		_endFrame = -1;
	}
}

Channel::Channel(const Channel &channel) {
	*this = channel;
}

Channel& Channel::operator=(const Channel &channel) {
	_score = channel._score;
	_sprite = channel._sprite ? new Sprite(*channel._sprite) : nullptr;

	_widget = nullptr;
	_widgetStretch = 0;
	_widgetEnlarged = false;
	_constraint = channel._constraint;
	_mask = nullptr;
	_maskColor = nullptr;
	_quadSurface = nullptr;
	_quadMask = nullptr;
	_quadValid = false;
	_quadKeySrf = nullptr;

	_priority = channel._priority;

	_movieRate = channel._movieRate;
	_movieTime = channel._movieTime;
	_startTime = channel._startTime;
	_stopTime = channel._stopTime;

	_filmLoopFrame = channel._filmLoopFrame;

	_visible = channel._visible;
	_widgetDirty = channel._widgetDirty;
	_hideFromStage = channel._hideFromStage;
	_hasDragPosition = channel._hasDragPosition;
	_dragPosition = channel._dragPosition;
	_hasLingoBbox = channel._hasLingoBbox;
	_lingoBbox = channel._lingoBbox;
	_lingoCastId = channel._lingoCastId;
	_lingoInk = channel._lingoInk;
	_hasMemberlessBbox = channel._hasMemberlessBbox;
	_memberlessBbox = channel._memberlessBbox;

	_startFrame = channel._startFrame;
	_endFrame = channel._endFrame;

	// Script instances are not copied; each channel owns its list
	if (_scriptInstanceList.type != ARRAY) {
		_scriptInstanceList.type = ARRAY;
		_scriptInstanceList.u.farr = new FArray;
	}

	return *this;
}


Channel::~Channel() {
	// A digital video cast member can outlive this channel.
	if (_score && _sprite && _sprite->_cast && _sprite->_cast->_type == kCastDigitalVideo) {
		DigitalVideoCastMember *video = (DigitalVideoCastMember *)_sprite->_cast;
		if (video->_channel == this) {
			video->setChannel(nullptr);
		}
	}

	if (_widget) {
		delete _widget;
	}

	if (_mask)
		delete _mask;
	delete _maskColor;
	delete _quadSurface;
	delete _quadMask;
	delete _quadAlpha;
	delete _quadMaskColor;
	if (_sprite)
		delete _sprite;
}

// Rich text drawn with Background Transparent ink has no background
// colour to key out: its anti-aliased text carries per-pixel alpha.
bool Channel::needsSrcAlpha(const Graphics::ManagedSurface *srf) const {
	return srf && _sprite->_cast && _sprite->_cast->_type == kCastRichText &&
		_sprite->_ink == kInkTypeBackgndTrans && srf->format.bytesPerPixel == 4 &&
		srf->format.aBits() > 0;
}

/**
 * Director 5 for Windows in 8-bit does not draw with a sprite's colour index
 * as it is: it looks the colour's RGB value up in its 15-bit colour table,
 * cutting each channel to 5 bits, so one of two very similar colours is drawn
 * as the other. The table stays the one made for the first palette the movie
 * was drawn in, while the RGB values are those of the present palette.
 * Measured in the real projector (T_PALI01). Director 4 uses the index.
 */
uint32 Channel::matchColorD5(uint32 color) {
	if (g_director->getPlatform() != Common::kPlatformWindows || g_director->getVersion() < 500 ||
			g_director->getVersion() >= 600 || g_director->_wm->_pixelformat.bytesPerPixel != 1)
		return color;

	// Black and white stay as they are
	if (color == 0 || color >= 255)
		return color;

	PaletteV4 *current = g_director->getPalette(_score->getCurrentPalette());
	PaletteV4 *first = g_director->getPalette(_score->getFirstPalette());
	if (!current || !current->palette || !first || !first->palette || (int)color >= current->length)
		return color;

	const byte *rgb = current->palette + color * 3;
	return g_director->findBlendColor(rgb[0], rgb[1], rgb[2], first->palette, first->length, true);
}

// The Mac D4 player draws 1-bit pictures like text and shapes, where the blend
// flag has no effect; only Blend ink itself blends them (0x50fd2)
bool Channel::ignoresBlendFlag() const {
	return g_director->getVersion() >= 400 && g_director->getVersion() < 500 && g_director->hasMacArithmeticInks() &&
		_sprite->getMemberType() == kBitmapSprite && _sprite->_cast && _sprite->_cast->_type == kCastBitmap &&
		((BitmapCastMember *)_sprite->_cast)->_bitsPerPixel == 1;
}

DirectorPlotData Channel::getPlotData() {
	const bool blendFlag = (_sprite->_thickness & kTHasBlend) && !ignoresBlendFlag();
	bool blendMode = blendFlag || _sprite->_ink == kInkTypeBlend;
	int blend = blendMode ? _sprite->_blendAmount : 0;
	// Blending came with Director 4; older scores have no blend byte. The
	// blend ink of the D3 players is an even mix in 8-bit.
	bool oldVersion = g_director->getVersion() < 400;
	if (oldVersion)
		blend = (_sprite->_ink == kInkTypeBlend &&
			(g_director->hasMacArithmeticInks() || g_director->hasWindowsD3Inks())) ? 127 : 0;
	InkType ink = _sprite->_ink;
	// The Mac D2 player draws an Add Pin or Subtract Pin bitmap as Matte
	if (g_director->getVersion() < 300 && !_sprite->isQDShape() && g_director->hasMacArithmeticInks() &&
			(ink == kInkTypeAddPin || ink == kInkTypeSubPin))
		ink = kInkTypeMatte;
	// The Mac D4 player leaves out the background of a blended Background
	// Transparent bitmap with a region, and has none for a sprite with its
	// stretch flag set: the whole box is blended (0x50c58, 0x50d66)
	if (blendFlag && ink == kInkTypeBackgndTrans && _sprite->_stretch && _sprite->getMemberType() == kBitmapSprite &&
			g_director->getVersion() >= 400 && g_director->getVersion() < 500 && g_director->hasMacArithmeticInks())
		ink = kInkTypeBlend;
	DirectorPlotData pd(g_director, _sprite->getMemberType(), ink, blend, _sprite->getBackColor(), _sprite->getForeColor());
	pd.blendMode = blendMode && !oldVersion;
	pd.colorWhite = g_director->getColorWhite();
	pd.colorBlack = g_director->getColorBlack();
	pd.dst = nullptr;

	pd.srf = getSurface();
	const bool warped = _sprite->isWarped();
	if (warped && pd.srf) {
		buildQuad(pd.srf, false);
		pd.srf = _quadSurface;
	}
	if (_sprite->getMemberType() == kBitmapSprite &&
		_sprite->_cast && _sprite->_cast->_type == kCastBitmap &&
		((BitmapCastMember *)_sprite->_cast)->_bitsPerPixel == 1) {
		// Add override flag for 1-bit images
		pd.oneBitImage = true;
	}
	// Videos are rendered as an overlay, ink doesn't affect them.
	if (_sprite->_cast && _sprite->_cast->_type == kCastDigitalVideo) {
		pd.ink = kInkTypeCopy;
	} else if (_sprite->_cast) {
		pd.ink = _sprite->_cast->getDrawnInk(pd.ink);
	}

	if (!pd.srf && _sprite->getMemberType() != kBitmapSprite) {
		// Shapes come colourized from macDrawPixel
		pd.ms = _sprite->getShape();
		pd.applyColor = false;
	// Disable custom fgColor/bgColor blits for videos
	} else if (_sprite->_cast && _sprite->_cast->_type == kCastDigitalVideo) {
		pd.applyColor = false;
	} else if (_sprite->_cast && _sprite->_cast->hasOwnColors()) {
		pd.applyColor = false;
		uint32 ownBack;
		if (_sprite->_cast->getOwnBackColor(ownBack, this))
			pd.backColor = ownBack;
	} else {
		pd.setApplyColor();
	}

	if (pd.ms) {
		// Shapes drawn with Copy or Matte keep the plain index
		if (pd.ms->ink == kInkTypeTransparent || pd.ms->ink == kInkTypeBackgndTrans || pd.ms->ink == kInkTypeBlend)
			pd.ms->foreColor = matchColorD5(pd.ms->foreColor);
	} else if (_sprite->getMemberType() == kBitmapSprite && _sprite->_cast && _sprite->_cast->_type == kCastBitmap) {
		pd.foreColor = matchColorD5(pd.foreColor);
		// Background Transparent looks for pixels of exactly this index
		if (ink != kInkTypeBackgndTrans)
			pd.backColor = matchColorD5(pd.backColor);
	}

	// D3 and D4 draw a picture member straight to the stage, in its own colours
	// whatever the ink (D3 0x425fe, D4 0x5e2c6)
	if (pd.srf && isPlainPicture()) {
		pd.ink = kInkTypeCopy;
		pd.foreColor = pd.colorBlack;
		pd.backColor = pd.colorWhite;
		pd.applyColor = false;
	}

	// A PICT with the transparent transfer mode is drawn without its white
	// pixels and in its own colours: the boy in the intro of Me & My World is
	// a copy ink sprite with foreColor and backColor 0
	if (pd.srf && pd.ink == kInkTypeCopy && _sprite->_cast && _sprite->_cast->_type == kCastBitmap &&
			((BitmapCastMember *)_sprite->_cast)->_isPict && ((BitmapCastMember *)_sprite->_cast)->_isTransparent) {
		pd.ink = kInkTypeBackgndTrans;
		pd.foreColor = pd.colorBlack;
		pd.backColor = pd.colorWhite;
		pd.applyColor = false;
	}

	if (needsSrcAlpha(pd.srf))
		pd.srcAlpha = true;

	// All inks but Copy draw only the letters of a #text member, and the
	// inks that calculate with the stage colors ignore a sprite blend.
	// Measured in Director 8.0 for Windows.
	if (pd.srf && ink != kInkTypeCopy && _sprite->_cast && _sprite->_cast->drawsOnlyText()) {
		pd.skipBackColor = true;
		switch (ink) {
		case kInkTypeMatte:
		case kInkTypeMask:
		case kInkTypeBlend:
		case kInkTypeBackgndTrans:
			break;
		default:
			pd.alpha = 0;
			pd.blendMode = false;
			break;
		}
	}

	// A 32-bit bitmap that follows its alpha channel draws through it with
	// any ink. F13 relies on two: Murder and Mayhem's FOR SALE sign is copy
	// ink, and Evil Genius's monitor glare is a black image with the glare in
	// its alpha, drawn notCopy so it comes out white. The Westwood press kit
	// has white images with Lightest ink.
	if (pd.srf && _sprite->_cast && _sprite->_cast->_type == kCastBitmap &&
			((BitmapCastMember *)_sprite->_cast)->hasAlpha()) {
		// With an alpha channel, Mask ink ignores the mask member: the
		// sprite looks the same as with Copy (measured in Director 8.5 and
		// MX 2004)
		if (_sprite->_ink == kInkTypeMask)
			pd.ink = kInkTypeCopy;
		if (warped)
			pd.alphaMask = _quadAlpha ? &_quadAlpha->rawSurface() : nullptr;
		else
			pd.alphaMask = ((BitmapCastMember *)_sprite->_cast)->getAlphaMask(getBbox());
	}

	if (pd.srf && !warped && !pd.alphaMask && _sprite->_cast)
		pd.alphaMask = _sprite->_cast->getSpriteAlpha(this);

	if (_sprite->_cast && _sprite->_cast->_type == kCastBitmap && ((BitmapCastMember *)_sprite->_cast)->_bitsPerPixel == 8) {
		Common::Rect bbox(getBbox());
		pd.stretched = bbox.width() != _sprite->_cast->_initialRect.width() ||
			bbox.height() != _sprite->_cast->_initialRect.height();
	}

	pd.srfMask = nullptr;
	// A D2/D3 text member on a button sprite is drawn as a button, which
	// keeps its frame like a button member does.
	if (_sprite->_cast && _sprite->_cast->_type == kCastText && !isButtonSprite(_sprite->_spriteType)) {
		// The masks have to come from this channel's own widget: another
		// channel may show the same member in another size
		TextCastMember *text = (TextCastMember *)_sprite->_cast;
		Graphics::MacText *widget = _widget ? (Graphics::MacText *)_widget : text->getWidget();

		// A margin makes the field draw its whole box with most inks
		if (text->_gutterSize && ink != kInkTypeTransparent && ink != kInkTypeReverse &&
				ink != kInkTypeGhost && ink != kInkTypeBackgndTrans)
			pd.ink = kInkTypeCopy;

		// The shadow of the text needs the masks with Copy ink too
		if (widget && (pd.ink != kInkTypeCopy || (text->_textShadow > 0 && !pd.alpha && !pd.blendMode))) {
			pd.srfMask = widget->getGlyphMask();
			pd.fieldBoxMask = widget->getCharBoxMask();
			pd.fieldBoxColors = &widget->getCharBoxColors();
			pd.fieldShadow = text->_boxShadow;
			pd.textShadow = text->_textShadow;
		}
	}

	return pd;
}

Graphics::ManagedSurface *Channel::getSurface() {
	// A sprite whose type doesn't match its member stays hidden, also when a
	// text member made itself a widget here to answer a property or a mask.
	// The intro of Total Distortion keeps its captions in bitmap sprites.
	if (_sprite && _sprite->_cast && !_sprite->checkSpriteType())
		return nullptr;

	if (_widget) {
		return _widget->getSurface();
	} else {
		return nullptr;
	}
}

const Graphics::Surface *Channel::getMask(bool forceMatte) {
	if (_sprite->isWarped() && _sprite->_cast && _sprite->getMemberType() != kTextSprite) {
		Graphics::ManagedSurface *srf = getSurface();
		if (!srf)
			return getSourceMask(forceMatte);
		buildQuad(srf, forceMatte);
		return _quadMask ? &_quadMask->rawSurface() : nullptr;
	}
	return getSourceMask(forceMatte);
}

// The movie whose casts the sprite's member numbers refer to. For a sprite of
// a linked movie member that isn't the movie in the window.
Movie *Channel::getSpriteMovie() const {
	return _sprite->_movie ? _sprite->_movie : g_director->getCurrentMovie();
}

// Valid after getMask()
const Graphics::Surface *Channel::getMaskColor() {
	if (_sprite->_ink != kInkTypeMask)
		return nullptr;
	if (_sprite->isWarped())
		return _quadMaskColor ? &_quadMaskColor->rawSurface() : nullptr;
	return _maskColor ? &_maskColor->rawSurface() : nullptr;
}

// With Mask ink, a bitmap that is drawn through its alpha channel does not use
// the pixels of the mask member, but is still cut to the mask's rectangle.
// Measured in Director 8.0 for Windows with masks of 1, 8 and 32 bits, and in
// 7.0.2 with one of 32 bits; one of 16 bits is no mask at all.
bool Channel::getAlphaMaskRect(Common::Rect &rect) {
	if (g_director->getVersion() < 700 || _sprite->_ink != kInkTypeMask || _sprite->isWarped() ||
			!_sprite->_cast || _sprite->_cast->_type != kCastBitmap || !((BitmapCastMember *)_sprite->_cast)->hasAlpha())
		return false;

	CastMember *member = getSpriteMovie()->getCastMember(CastMemberID(_sprite->_castId.member + 1, _sprite->_castId.castLib));
	if (!member || member->_type != kCastBitmap)
		return false;
	BitmapCastMember *mask = (BitmapCastMember *)member;
	if (!mask->_picture || mask->_bitsPerPixel == 16)
		return false;

	// The mask is stretched along with the sprite
	const Common::Rect bbox = getBbox();
	const Common::Rect own = _sprite->_cast->getBbox();
	if (own.isEmpty())
		return false;
	rect = mask->getBbox();
	rect.translate(-own.left, -own.top);
	rect.left = (int)floor((double)rect.left * bbox.width() / own.width() + 0.5);
	rect.right = (int)floor((double)rect.right * bbox.width() / own.width() + 0.5);
	rect.top = (int)floor((double)rect.top * bbox.height() / own.height() + 0.5);
	rect.bottom = (int)floor((double)rect.bottom * bbox.height() / own.height() + 0.5);
	rect.translate(bbox.left, bbox.top);
	return true;
}

// D7: rotation and skew in 1/100 degrees
void Channel::setTransform(int32 rotation, int32 skew, byte flip) {
	if (rotation == _sprite->_angleRot && skew == _sprite->_angleSkew && flip == (_sprite->_thickness & kTFlip))
		return;
	keepLingoBbox();
	const bool warped = _sprite->isWarped();
	_sprite->_angleRot = rotation;
	_sprite->_angleSkew = skew;
	_sprite->_thickness = (_sprite->_thickness & ~kTFlip) | (flip & kTFlip);
	// A warped bitmap has a widget of the member's own size
	if (warped != _sprite->isWarped())
		replaceWidget(CastMemberID(0, 0), true);
	setDirty();
}

// D7: the corners replace the angles and flips. The sprite keeps its position and
// size (measured in Director 8.5).
void Channel::setQuad(const float (&quad)[4][2]) {
	keepLingoBbox();
	const bool warped = _sprite->isWarped();
	memcpy(_sprite->_quad, quad, sizeof(quad));
	_sprite->_hasQuad = true;
	_sprite->setAutoPuppet(kAPBbox, true);
	replaceWidget(CastMemberID(0, 0), !warped);
}

// Warps the sprite's surface, drawn at the bbox, to its quad. Pixels outside
// the quad, or outside the ink's own matte, are left out of the mask.
void Channel::buildQuad(Graphics::ManagedSurface *srf, bool forceMatte) {
	Common::Rect bbox = getBbox();
	int w = bbox.width(), h = bbox.height();
	double q[4][2];
	if (!_sprite->getQuad(q))
		return;

	// getPlotData and getMask both ask for it on every draw
	if (_quadValid && _quadKeySrf == srf && _quadKeyBbox == bbox && _quadKeyInk == _sprite->_ink &&
			_quadKeyMatte == forceMatte && !memcmp(_quadKeyQuad, q, sizeof(_quadKeyQuad)))
		return;
	_quadValid = true;
	_quadKeySrf = srf;
	_quadKeyBbox = bbox;
	_quadKeyInk = _sprite->_ink;
	_quadKeyMatte = forceMatte;
	memcpy(_quadKeyQuad, q, sizeof(_quadKeyQuad));

	if (!_quadSurface || _quadSurface->w != w || _quadSurface->h != h || _quadSurface->format != srf->format) {
		delete _quadSurface;
		_quadSurface = new Graphics::ManagedSurface(MAX(w, 1), MAX(h, 1), srf->format);
	}
	if (!_quadMask || _quadMask->w != _quadSurface->w || _quadMask->h != _quadSurface->h) {
		delete _quadMask;
		_quadMask = new Graphics::ManagedSurface(_quadSurface->w, _quadSurface->h, Graphics::PixelFormat::createFormatCLUT8());
	}
	_quadSurface->clear();
	_quadMask->clear(0);

	// The widget keeps its size while the quad changes, so take the mask at
	// the source's size: it then stays cached and lines up with the pixels.
	const Graphics::Surface *srcMask = getSourceMask(forceMatte, srf->w, srf->h);

	const Graphics::Surface *srcAlpha = nullptr;
	delete _quadAlpha;
	_quadAlpha = nullptr;
	if (_sprite->_cast && _sprite->_cast->_type == kCastBitmap)
		srcAlpha = ((BitmapCastMember *)_sprite->_cast)->getAlphaMask(Common::Rect(srf->w, srf->h));
	if (srcAlpha) {
		_quadAlpha = new Graphics::ManagedSurface(_quadSurface->w, _quadSurface->h, Graphics::PixelFormat::createFormatCLUT8());
		_quadAlpha->clear(0);
	}

	// The shares of a 32-bit mask are warped along with the pixels
	const Graphics::ManagedSurface *srcColor = _sprite->_ink == kInkTypeMask && srcMask ? _maskColor : nullptr;
	delete _quadMaskColor;
	_quadMaskColor = nullptr;
	if (srcColor) {
		_quadMaskColor = new Graphics::ManagedSurface(_quadSurface->w, _quadSurface->h, srcColor->format);
		_quadMaskColor->clear(srcColor->format.RGBToColor(0xff, 0xff, 0xff));
	}

	// A Mask ink sprite warps the part of its picture that the mask member
	// covers (seen in D7). In D8 the mask keeps its size and place, as in a
	// sprite without a quad (T_SPRT35 to T_SPRT37).
	Common::Rect crop(srf->w, srf->h);
	if (g_director->getVersion() < 800 && _sprite->_ink == kInkTypeMask && srcMask && _sprite->_cast) {
		CastMemberID maskID(_sprite->_castId.member + 1, _sprite->_castId.castLib);
		CastMember *member = getSpriteMovie()->getCastMember(maskID);
		if (member && member->_type == kCastBitmap) {
			Common::Rect own = _sprite->_cast->getBbox(srf->w, srf->h);
			Common::Rect maskBox = ((BitmapCastMember *)member)->getBbox();
			maskBox.translate(-own.left, -own.top);
			maskBox.clip(crop);
			if (!maskBox.isEmpty())
				crop = maskBox;
		}
	}

	int bpp = srf->format.bytesPerPixel;
	QuadMapper mapper(q, crop, false);
	while (mapper.nextRow() && mapper._y < bbox.bottom) {
		const int y = mapper._y - bbox.top;
		if (y < 0)
			continue;
		for (uint i = 0; i < mapper._source.size(); i++) {
			const int x = mapper._x + (int)i - bbox.left;
			const int su = mapper._source[i].x, sv = mapper._source[i].y;
			if (x < 0 || x >= w)
				continue;
			if (srcMask && (su >= srcMask->w || sv >= srcMask->h || !*(const byte *)srcMask->getBasePtr(su, sv)))
				continue;
			memcpy(_quadSurface->getBasePtr(x, y), srf->getBasePtr(su, sv), bpp);
			*(byte *)_quadMask->getBasePtr(x, y) = 0xff;
			if (srcAlpha)
				*(byte *)_quadAlpha->getBasePtr(x, y) = *(const byte *)srcAlpha->getBasePtr(su, sv);
			if (srcColor && su < srcColor->w && sv < srcColor->h)
				_quadMaskColor->setPixel(x, y, srcColor->getPixel(su, sv));
		}
	}
}

// Adds the black pixels of a 1-bit picture to a mask
static void addToMask(Graphics::ManagedSurface &mask, const Graphics::Surface &picture, int left, int top) {
	for (int y = MAX(0, -top); y < picture.h && top + y < mask.h; y++) {
		const byte *src = (const byte *)picture.getBasePtr(0, y);
		byte *dst = (byte *)mask.getBasePtr(0, top + y);
		for (int x = MAX(0, -left); x < picture.w && left + x < mask.w; x++) {
			if (src[x])
				dst[left + x] = 0xff;
		}
	}
}

// A picture member of D3 or D4
bool Channel::isPlainPicture() const {
	return g_director->getVersion() < 500 && _sprite->_cast && _sprite->_cast->_type == kCastBitmap &&
		((const BitmapCastMember *)_sprite->_cast)->_isPict;
}

const Graphics::Surface *Channel::getSourceMask(bool forceMatte, int w, int h) {
	if (!_sprite->_cast || _sprite->getMemberType() == kTextSprite)
		return nullptr;

	if (isPlainPicture()) {
		const BitmapCastMember *pict = (const BitmapCastMember *)_sprite->_cast;
		if (pict->_pictPainted.isEmpty())
			return nullptr;
		if (w <= 0 || h <= 0) {
			w = getBbox().width();
			h = getBbox().height();
		}
		const Common::Rect dest = mapStretchedRect(pict->_pictPainted, pict->_initialRect, w, h);
		delete _mask;
		_mask = new Graphics::ManagedSurface(w, h);
		_mask->fillRect(dest, 0xff);
		return &_mask->rawSurface();
	}

	// The alpha channel of the bitmap takes the place of the mask member
	if (_sprite->_ink == kInkTypeMask && _sprite->_cast->_type == kCastBitmap &&
			((BitmapCastMember *)_sprite->_cast)->hasAlpha())
		return nullptr;

	const bool blendFlag = (_sprite->_thickness & kTHasBlend) && !ignoresBlendFlag();
	bool needsMatte = _sprite->_ink == kInkTypeMatte ||
		_sprite->_ink == kInkTypeNotCopy ||
		_sprite->_ink == kInkTypeNotTrans ||
		_sprite->_ink == kInkTypeNotReverse ||
		_sprite->_ink == kInkTypeNotGhost ||
		_sprite->_ink == kInkTypeBlend ||
		_sprite->_ink == kInkTypeAddPin ||
		_sprite->_ink == kInkTypeAdd ||
		_sprite->_ink == kInkTypeSubPin ||
		_sprite->_ink == kInkTypeLight ||
		_sprite->_ink == kInkTypeSub ||
		_sprite->_ink == kInkTypeDark ||
		((blendFlag || _sprite->_ink == kInkTypeBlend) && _sprite->_blendAmount > 0);

	if (!_sprite->isQDShape() && _sprite->_ink == kInkTypeCopy && blendFlag)
		needsMatte = true;

	// A Director 7 movie blends the white of a Copy ink sprite too. One
	// updated from an older version has this byte set and still drops it.
	if (_sprite->_ink == kInkTypeCopy && g_director->getVersion() >= 700 &&
			g_director->getCurrentMovie()->getCast()->_readRate != 1)
		needsMatte = false;

	// The Mac draws a blended Background Transparent sprite in QuickDraw's
	// transparent blend mode: every pixel of the background colour is left
	// out, enclosed ones too (Mac D4 player). Windows D4 and D5 do the same.
	if (_sprite->_ink == kInkTypeBackgndTrans &&
			(g_director->hasMacArithmeticInks() || g_director->hasWindowsD4Inks()))
		needsMatte = false;

	// The Mac D3 and D4 players make the matte of these inks a region, and there
	// is none for a sprite with its stretch flag set (setting the width from
	// Lingo does that too): the outer white is drawn like the rest. Only Matte
	// ink scales its matte. D2 keeps to the matte, and so does D4 for 1-bit
	// pictures (D4 0x50ce0; measured in Director 4.0.4).
	if (_sprite->_stretch && g_director->getVersion() >= 300 && g_director->getVersion() < 500 && g_director->hasMacArithmeticInks()) {
		const bool isD4 = g_director->getVersion() >= 400;
		const bool oneBit = _sprite->_cast->_type == kCastBitmap && ((BitmapCastMember *)_sprite->_cast)->_bitsPerPixel == 1;
		if ((_sprite->_ink >= kInkTypeNotCopy && _sprite->_ink != kInkTypeMatte && !(isD4 && oneBit)) ||
				(isD4 && !oneBit && (_sprite->_thickness & kTHasBlend)))
			needsMatte = false;
	}

	// Windows D4 and D5 leave out the matte of these inks when the sprite has
	// its stretch flag set, even at the bitmap's own size: the outer white is
	// drawn like the rest. D5 does so for a blended sprite of any ink too.
	if (_sprite->_stretch && g_director->hasWindowsD4Inks()) {
		bool blended = (_sprite->_thickness & kTHasBlend) && _sprite->_blendAmount > 0;
		if (_sprite->_ink == kInkTypeNotCopy || _sprite->_ink == kInkTypeNotTrans ||
				_sprite->_ink == kInkTypeNotReverse || _sprite->_ink == kInkTypeNotGhost ||
				_sprite->_ink == kInkTypeBlend || (blended && g_director->getVersion() >= 500))
			needsMatte = false;
	}

	// No ink but Matte (and blended Copy) uses the matte of a picture drawn at
	// another size (T_STRC02 in Win D5, D6 and D7)
	if (_sprite->_ink >= kInkTypeNotCopy && _sprite->_ink != kInkTypeMatte &&
			_sprite->_ink != kInkTypeBackgndTrans && _sprite->_cast->_type == kCastBitmap &&
			(g_director->getVersion() >= 700 ||
			(g_director->getVersion() >= 400 && g_director->getPlatform() == Common::kPlatformWindows))) {
		const Common::Rect own = _sprite->_cast->_initialRect;
		const Common::Rect box = w > 0 && h > 0 ? Common::Rect(w, h) : getBbox();
		if (own.width() != box.width() || own.height() != box.height())
			needsMatte = false;
	}

	// A blended Mask ink sprite keeps its mask (seen in D7)
	if (_sprite->_ink == kInkTypeMask && g_director->getVersion() >= 700)
		needsMatte = false;

	// The mask covers more than the picture, so the picture's matte does not fit
	const Common::Rect maskBounds = _sprite->getMaskBounds();
	if (!maskBounds.isEmpty())
		needsMatte = forceMatte = false;

	Common::Rect bbox(isEnlargedByAntiAlias() ? getDrawnRect() : getBbox());
	if (w > 0 && h > 0) {
		// The member's own box, for a mask placed by its registration point
		bbox = _sprite->_cast->getBbox(w, h);
		Common::Point pos = getPosition();
		bbox.translate(pos.x, pos.y);
	}

	if (needsMatte || forceMatte) {
		// Mattes are only supported in bitmaps for now. Shapes don't need mattes,
		// as they already have all non-enclosed white pixels transparent.
		// Matte on text has a trivial enough effect to not worry about implementing.
		if (_sprite->_cast->_type == kCastBitmap) {
			BitmapCastMember *bitmap = ((BitmapCastMember *)_sprite->_cast);
			// 1-bit images only require a matte for the matte ink type
			if (bitmap->_bitsPerPixel == 1 && _sprite->_ink != kInkTypeMatte) {
				// 1-bit images will not blend with kInkTypeCopy, whereas 8-bit images will.
				if (_sprite->_ink == kInkTypeCopy) {
                    _sprite->_blendAmount = 0;
                }
				return nullptr;
			}
			if (bitmap->_bitsPerPixel > 1 && !_sprite->_stretch && isEnlargedByAntiAlias()) {
				// The picture is stretched to the larger box, but its matte
				// is a region that is only moved to the corner (0x50da2)
				delete _mask;
				_mask = nullptr;
				const Graphics::Surface *matte = bitmap->getMatte(getBbox());
				if (!matte)
					return nullptr;
				_mask = new Graphics::ManagedSurface(bbox.width(), bbox.height());
				_mask->copyRectToSurface(*matte, 0, 0, Common::Rect(matte->w, matte->h));
				return &_mask->rawSurface();
			}
			return bitmap->getMatte(bbox);
		} else {
			return nullptr;
		}
	} else if (_sprite->_ink == kInkTypeMask) {
		// The mask of a stretched bitmap is stretched with it: make it at the
		// bitmap's own size first. Measured in Director 7.0 and 8.0 (the
		// America Online logo in Unwrap the Magic), and in 4.0, 5.0 and 6.0
		// (T_MASK01), where the box holds the mask too.
		const int drawnWidth = bbox.width(), drawnHeight = bbox.height();
		bool scaleMask = false;
		Common::Rect stretchedFrom;
		if (_sprite->_cast->_type == kCastBitmap && !bbox.isEmpty()) {
			Common::Rect own = maskBounds.isEmpty() ? _sprite->_cast->getBbox() : maskBounds;
			if (!own.isEmpty() && (own.width() != drawnWidth || own.height() != drawnHeight)) {
				if (g_director->getVersion() < 700) {
					stretchedFrom = own;
				} else {
					Common::Point pos = getPosition();
					own.translate(pos.x, pos.y);
					bbox = own;
					scaleMask = true;
				}
			}
		}

		CastMemberID maskID(_sprite->_castId.member + 1, _sprite->_castId.castLib);
		CastMember *member = getSpriteMovie()->getCastMember(maskID);

		if (member) {
			if (member->_type != kCastBitmap) {
				warning("Channel::getMask(): Requested cast mask %s, but type is %s, not bitmap", maskID.asString().c_str(), castType2str(member->_type));
				return nullptr;
			}
			BitmapCastMember *bitmap = (BitmapCastMember *)member;
			if (_mask) {
				delete _mask;
				_mask = nullptr;
			}
			delete _maskColor;
			_maskColor = nullptr;
			// Director 7 and later cannot make a mask from a 16-bit bitmap
			// and draw the whole sprite, as with Copy: the watch
			// descriptions in Unwrap the Magic. Measured in Director 8.0
			// for Windows; Iml32 of D7 to 8.5 leaves out that depth.
			if (g_director->getVersion() >= 700 && bitmap->_bitsPerPixel == 16)
				return nullptr;
			if (bitmap->_picture) {
				// D7 movies can use a 32-bit (JPEG) mask. Each colour
				// component of a mask pixel is the share of the background
				// in that component: black shows the sprite, like the black
				// pixels of a 1-bit mask, white the background.
				// Bad Milk's portal (scrunch.dxr invertPortalmask).
				const Graphics::Surface *maskSrc = &bitmap->_picture->_surface;
				const Graphics::Surface *colorSrc = nullptr;
				Graphics::Surface converted, convertedColor;
				if (bitmap->_bitsPerPixel != 1 && maskSrc->format.bytesPerPixel > 1) {
					colorSrc = maskSrc;
					converted.create(maskSrc->w, maskSrc->h, Graphics::PixelFormat::createFormatCLUT8());
					for (int y = 0; y < maskSrc->h; y++) {
						for (int x = 0; x < maskSrc->w; x++) {
							uint8 r, g, b;
							maskSrc->format.colorToRGB(maskSrc->getPixel(x, y), r, g, b);
							*(byte *)converted.getBasePtr(x, y) = (r & g & b) != 0xff ? 0xff : 0;
						}
					}
					maskSrc = &converted;
				} else if (g_director->getVersion() >= 800 && bitmap->_bitsPerPixel != 1) {
					// The palette index is the share of the sprite: the last
					// index shows it, 0 the background. The colours in the
					// palette do not matter (measured in Director 8.5 and
					// MX 2004 with 4 and 8 bits).
					const int maxIndex = (1 << MIN<int>(bitmap->_bitsPerPixel, 8)) - 1;
					converted.create(maskSrc->w, maskSrc->h, Graphics::PixelFormat::createFormatCLUT8());
					convertedColor.create(maskSrc->w, maskSrc->h, Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0));
					for (int y = 0; y < maskSrc->h; y++) {
						const byte *src = (const byte *)maskSrc->getBasePtr(0, y);
						for (int x = 0; x < maskSrc->w; x++) {
							const byte share = MIN<int>(src[x], maxIndex) * 255 / maxIndex;
							const byte back = 255 - share;
							*(byte *)converted.getBasePtr(x, y) = share ? 0xff : 0;
							convertedColor.setPixel(x, y, convertedColor.format.RGBToColor(back, back, back));
						}
					}
					maskSrc = &converted;
					colorSrc = &convertedColor;
				} else if (bitmap->_bitsPerPixel != 1) {
					warning("Channel::getMask(): Requested cast mask %s, but bitmap isn't 1bpp", maskID.asString().c_str());
					return nullptr;
				}
				// Without CopyMask the first Mac players erase the mask to white
				// and draw the black of the picture on top, also where it is
				// outside of the mask (version 2.2, 0x7eaa). They use CopyMask
				// only when the mask is inside of the picture's box and the
				// sprite is not stretched.
				const Graphics::Surface *black = nullptr;
				BitmapCastMember *own = (BitmapCastMember *)_sprite->_cast;
				const Common::Rect maskRect = own->_type == kCastBitmap ? Sprite::getMaskRect(own, bitmap) : bitmap->getBbox();
				if (usesQuickDrawScaling() && (!maskBounds.isEmpty() || _sprite->_stretch) &&
						own->_type == kCastBitmap && own->_bitsPerPixel == 1 && own->_picture)
					black = &own->_picture->_surface;

				if (!stretchedFrom.isEmpty()) {
					_mask = new Graphics::ManagedSurface(drawnWidth, drawnHeight);
					const Common::Rect dest = mapStretchedRect(maskRect, stretchedFrom, drawnWidth, drawnHeight);
					if (!dest.isEmpty()) {
						Graphics::Surface *scaled = usesQuickDrawScaling() ? scaleQuickDraw(*maskSrc, dest.width(), dest.height()) :
							scaleDirector(*maskSrc, dest.width(), dest.height());
						_mask->copyRectToSurface(*scaled, dest.left, dest.top, Common::Rect(scaled->w, scaled->h));
						scaled->free();
						delete scaled;
					}
					const Common::Rect ownDest = black ? mapStretchedRect(own->getBbox(), stretchedFrom, drawnWidth, drawnHeight) : Common::Rect();
					if (!ownDest.isEmpty()) {
						Graphics::Surface *scaled = scaleQuickDraw(*black, ownDest.width(), ownDest.height());
						addToMask(*_mask, *scaled, ownDest.left, ownDest.top);
						scaled->free();
						delete scaled;
					}
					return &_mask->rawSurface();
				}
				// reposition channel bounding box, so origin is at registration offset
				Common::Point originPos = getPosition();
				bbox.translate(-originPos.x, -originPos.y);
				// create new mask surface, with the exact dimensions of the channel.
				_mask = new Graphics::ManagedSurface(bbox.width(), bbox.height());
				// get the bounding box of the mask image (origin at registration offset)
				Common::Rect destRect = maskRect;
				// get position of channel's registration offset (origin at top left)
				Common::Point channelRegOffset(-bbox.left, -bbox.top);
				// move destination rect to sit at the channel's registration offset
				destRect.translate(channelRegOffset.x, channelRegOffset.y);
				Common::Point destOrigin(destRect.left, destRect.top);
				// clip the destination rect so it is contained within the mask bounds
				destRect.clip(_mask->getBounds());
				// make a copy of the destination rect with the origin at the top left of the mask bitmap
				Common::Rect srcRect = destRect;
				srcRect.translate(-destOrigin.x, -destOrigin.y);
				debugC(8, kDebugImages, "Channel::getMask(): cast mask %s, orig %dx%d, dest %dx%d, crop %d,%d %dx%d",  maskID.asString().c_str(), bitmap->_picture->_surface.w, bitmap->_picture->_surface.h, bbox.width(), bbox.height(), destRect.left, destRect.top, destRect.width(), destRect.height());
				_mask->copyRectToSurface(*maskSrc, destRect.left, destRect.top, srcRect);
				if (black)
					addToMask(*_mask, *black, own->getBbox().left + channelRegOffset.x, own->getBbox().top + channelRegOffset.y);
				if (colorSrc) {
					_maskColor = new Graphics::ManagedSurface(bbox.width(), bbox.height(), colorSrc->format);
					_maskColor->clear(colorSrc->format.RGBToColor(0xff, 0xff, 0xff));
					_maskColor->copyRectToSurface(*colorSrc, destRect.left, destRect.top, srcRect);
				}
				converted.free();
				convertedColor.free();
				if (scaleMask) {
					Graphics::ManagedSurface *scaled = _mask->scale(drawnWidth, drawnHeight);
					delete _mask;
					_mask = scaled;
					if (_maskColor) {
						scaled = _maskColor->scale(drawnWidth, drawnHeight);
						delete _maskColor;
						_maskColor = scaled;
					}
				}
				return &_mask->rawSurface();
			} else {
				warning("Channel::getMask(): Requested cast mask %s, but no picture found", maskID.asString().c_str());
				return nullptr;
			}
		} else {
			warning("Channel::getMask(): Requested cast mask %s, but was not found", maskID.asString().c_str());
			return nullptr;
		}
	}

	return nullptr;
}

// TODO: eliminate this function when we got the correct method to deal with sprite size
// since we didn't handle sprites very well for text cast members. thus we don't replace our text castmembers when only size changes
// for explicitly changing, we have isModified to check
bool hasTextCastMember(Sprite *sprite) {
	if (sprite && sprite->_cast)
		return sprite->_cast->_type == kCastText || sprite->_cast->_type == kCastButton;
	return false;
}

// The member whose size D8 gives as the width and height of the sprite,
// whatever size the score or Lingo stored (T_SPRT21, T_SPRT24, T_DVID08).
// Stretched sprites, shape members and buttons report the stored size, for
// which this returns nullptr.
CastMember *Channel::getReportedSizeMember() {
	if (g_director->getVersion() < 800 || _sprite->_stretch)
		return nullptr;
	// A sprite whose type Lingo set to a shape still has its member (T_SPRT29)
	if (!_sprite->_cast && _sprite->isQDShape())
		return g_director->getCurrentMovie()->getCastMember(_sprite->getLingoCastId());
	if (_sprite->_cast && _sprite->_cast->_type == kCastText && !isButtonSprite(_sprite->_spriteType))
		return _sprite->_cast;
	return _sprite->usesMemberSize() ? _sprite->_cast : nullptr;
}

int Channel::getWidth() {
	if (g_director->getVersion() >= 800 && _hasMemberlessBbox)
		return _memberlessBbox.width();
	// A field has the width of its member, without border and margin (T_TEXT01)
	if (CastMember *member = getReportedSizeMember())
		return member->getInitialRect().width();
	return _sprite->_reportedWidth >= 0 ? _sprite->_reportedWidth : _sprite->_width;
}

int Channel::getHeight() {
	if (g_director->getVersion() >= 800 && _hasMemberlessBbox)
		return _memberlessBbox.height();
	if (CastMember *member = getReportedSizeMember()) {
		// The height of the text (T_TEXT04)
		if (member->_type == kCastText)
			return ((TextCastMember *)member)->getLaidOutHeight();
		return member->getInitialRect().height();
	}
	return _sprite->_reportedHeight >= 0 ? _sprite->_reportedHeight : _sprite->_height;
}

// Lingo stores a size. From D3 on this turns the stretch flag on,
// even if the value is same that the sprite already has, and the
// sprite will be drawn at the stored size. D2 goes on drawing
// an unstretched sprite at the size of its member.
void Channel::setWidth(int w) {
	keepLingoBbox();
	_sprite->setWidth(w);
	if (g_director->getVersion() >= 300)
		_sprite->_stretch = true;
	replaceWidget();
	setNeedsDraw();
}

void Channel::setHeight(int h) {
	keepLingoBbox();
	_sprite->setHeight(h);
	if (g_director->getVersion() >= 300)
		_sprite->_stretch = true;
	replaceWidget();
	setNeedsDraw();
}

// The box is given as two corners, in any order
void Channel::setBbox(int l, int t, int r, int b) {
	uint16 version = g_director->getVersion();
	bool setStretch = version >= 300;

	// The order of the corners picks the direction of a line, except in
	// D6. Before D7, a line that keeps its direction keeps its stretch.
	if (version < 600 || version >= 700) {
		bool keepsType = false;
		if (_sprite->_spriteType == kLineTopBottomSprite) {
			if ((l < r && t < b) || (r < l && b < t))
				keepsType = true;
			else
				_sprite->_spriteType = kLineBottomTopSprite;
		} else if (_sprite->_spriteType == kLineBottomTopSprite) {
			if ((l < r && b < t) || (r < l && t < b))
				keepsType = true;
			else
				_sprite->_spriteType = kLineTopBottomSprite;
		}
		if (keepsType && version < 700)
			setStretch = false;
	}

	keepLingoBbox();
	if (setStretch)
		_sprite->_stretch = true;
	_sprite->setBbox(MIN(l, r), MIN(t, b), MAX(l, r), MAX(t, b));
	replaceWidget();
	setNeedsDraw();
}

// Lingo is about to change the sprite. The left, top, right and bottom,
// intersects and within go on using the sprite that was drawn until it is
// drawn again.
void Channel::keepLingoBbox() {
	if (_score && _score->spriteRectsFollowLingo()) {
		_hasLingoBbox = false;
		return;
	}

	if (!_hasLingoBbox) {
		_lingoBbox = getBbox();
		_lingoCastId = _sprite->_castId;
		_lingoInk = _sprite->_ink;
		_hasLingoBbox = true;
	}
}

BitmapCastMember *Channel::getDrawnMatteBitmap() {
	CastMember *cast = _sprite->_cast;
	InkType ink = _sprite->_ink;

	if (_hasLingoBbox) {
		if (_lingoCastId != _sprite->_castId)
			cast = _score->getMovie()->getCastMember(_lingoCastId);
		ink = _lingoInk;
	}

	if (ink != kInkTypeMatte || !cast || cast->_type != kCastBitmap)
		return nullptr;
	return (BitmapCastMember *)cast;
}

bool Channel::isDirty(Sprite *nextSprite) {
	// When a sprite is puppeted setTheSprite ensures that the dirty flag here is
	// set. Otherwise, we need to rerender when the position, bounding box, or
	// cast of the sprite changes.
	if (!nextSprite)
		return false;

	bool isDirtyFlag = _widgetDirty ||
		(_sprite->_cast && _sprite->_cast->isModified());

	if (_sprite && !_sprite->_puppet && !_sprite->_autoPuppet) {
		// When puppet is set, the overall dirty flag should be set when sprite is
		// modified.
		isDirtyFlag |= _sprite->_castId != nextSprite->_castId ||
			_sprite->_ink != nextSprite->_ink ||
			// Compare palette indices: in 32bpp the converted colors depend on
			// the palette active when each frame was loaded.
			_sprite->_backColorIndex != nextSprite->_backColorIndex ||
			_sprite->_foreColorIndex != nextSprite->_foreColorIndex ||
			(_sprite->_colorcode & (kColorCodeForeRGB | kColorCodeBackRGB)) != (nextSprite->_colorcode & (kColorCodeForeRGB | kColorCodeBackRGB)) ||
			_sprite->_fgColorG != nextSprite->_fgColorG || _sprite->_fgColorB != nextSprite->_fgColorB ||
			_sprite->_bgColorG != nextSprite->_bgColorG || _sprite->_bgColorB != nextSprite->_bgColorB ||
			_sprite->_editable != nextSprite->_editable ||
			// A score frame may make a sprite moveable without changing anything
			// else about it (Alice: STONE.DIR, frames 44-47).
			_sprite->_moveable != nextSprite->_moveable ||
			_sprite->_blendAmount != nextSprite->_blendAmount ||
			_sprite->getDrawThickness() != nextSprite->getDrawThickness() ||
			_sprite->_angleRot != nextSprite->_angleRot || _sprite->_angleSkew != nextSprite->_angleSkew;
		// A score frame may change only the sprite type, e.g. to show a
		// sprite that was inactive (type 0) in the previous frame (Pingu
		// KUZIRA.MMM, frames 2-3). Only a type the score wrote counts: a
		// type set by Lingo (castNum) is kept until the score changes it.
		if (nextSprite->_copyBackMask & kSCBSpriteType)
			isDirtyFlag |= _sprite->_spriteType != nextSprite->_spriteType ||
				_sprite->_enabled != nextSprite->_enabled;
		// The pattern of a shape or the trails bit can be all that changes
		// (Shatter demo: TITLE, frame 185, and SKIDDER, frame 74). The
		// original compares all bytes of the sprite but the script (1985
		// VideoWorks, 0x3328, version 2.2, 0xa94c, and D4).
		if (nextSprite->_copyBackMask & kSCBInk)
			isDirtyFlag |= _sprite->_trails != nextSprite->_trails;
		if (_sprite->isQDShape() && (nextSprite->_copyBackMask & kSCBPattern))
			isDirtyFlag |= _sprite->_pattern != nextSprite->_pattern;
		if (g_director->getVersion() < 700) {
			// A moveable sprite with a drag position stays there, see
			// updateDragPosition(); otherwise it follows the score.
			Common::Point pos = (nextSprite->_moveable && _hasDragPosition) ? _dragPosition : nextSprite->getPosition();
			isDirtyFlag |= _sprite->getPosition() != pos;
		} else if (!_sprite->_moveable) {
			isDirtyFlag |= _sprite->getPosition() != nextSprite->getPosition();
		}
		// The score may start to stretch a sprite that was not (BigSound demo:
		// the ball at the end of "short stop", frame 98). A shape always has
		// the size in the score (Macintosh Portable tour: the text selected in
		// "Cut/Paste Within App", frames 25-40).
		if ((isStretched() || nextSprite->_stretch || _sprite->isQDShape()) && !hasTextCastMember(_sprite))
			isDirtyFlag |= _sprite->_width != nextSprite->_width || _sprite->_height != nextSprite->_height;
		// A score frame may only make the box of a VideoWorks text larger, to
		// show more of its lines (Aldus FreeHand 2.0 demo: Color, frames 11-30)
		if (_widget && nextSprite->_cast && _sprite->_castId == nextSprite->_castId)
			isDirtyFlag |= needsNewTextSize(nextSprite);
	} else if (_sprite && !_sprite->_puppet) {
		// Lingo set some fields of this sprite (D6+); the score still
		// changes the others, see Sprite::replaceFrom().
		bool keepRect = _sprite->getAutoPuppet(kAPBbox) || _sprite->getAutoPuppet(kAPRect);
		bool keepLoc = keepRect || _sprite->getAutoPuppet(kAPLoc) ||
			(g_director->getVersion() >= 700 && _sprite->_moveable && nextSprite->_moveable);
		uint32 mask = nextSprite->_copyBackMask;
		if (!_sprite->getAutoPuppet(kAPCast) && !_sprite->getAutoPuppet(kAPMember) && (mask & kSCBCastId))
			isDirtyFlag |= _sprite->_castId != nextSprite->_castId;
		if (!_sprite->getAutoPuppet(kAPInk) && (mask & kSCBInk))
			isDirtyFlag |= _sprite->_ink != nextSprite->_ink;
		if (!_sprite->getAutoPuppet(kAPForeColor) && (mask & kSCBForeColor))
			isDirtyFlag |= _sprite->_foreColorIndex != nextSprite->_foreColorIndex;
		if (!_sprite->getAutoPuppet(kAPBackColor) && (mask & kSCBBackColor))
			isDirtyFlag |= _sprite->_backColorIndex != nextSprite->_backColorIndex;
		if (!keepLoc && !_sprite->getAutoPuppet(kAPLocH) && (mask & kSCBLocH))
			isDirtyFlag |= _sprite->getPosition().x != nextSprite->getPosition().x;
		if (!keepLoc && !_sprite->getAutoPuppet(kAPLocV) && (mask & kSCBLocV))
			isDirtyFlag |= _sprite->getPosition().y != nextSprite->getPosition().y;
		if (!keepRect && !_sprite->getAutoPuppet(kAPWidth) && (mask & (kSCBWidth | kSCBCastId)))
			isDirtyFlag |= _sprite->_width != nextSprite->_width;
		if (!keepRect && !_sprite->getAutoPuppet(kAPHeight) && (mask & (kSCBHeight | kSCBCastId)))
			isDirtyFlag |= _sprite->_height != nextSprite->_height;
		if (!_sprite->getAutoPuppet(kAPBlend) && (mask & kSCBBlendAmount))
			isDirtyFlag |= _sprite->_blendAmount != nextSprite->_blendAmount;
		isDirtyFlag |= _sprite->_moveable != nextSprite->_moveable;
	}

	return isDirtyFlag;
}

int Channel::getAntiAlias() const {
	// Bits 5 and 6 are the Anti-Alias setting of the score window. The Mac D3
	// and D4 players use it for bitmaps (D3 0x3816c, D4 0x54e38), the Windows
	// D4 player shows all settings alike (T_ANTI01).
	if (g_director->getVersion() < 300 || g_director->getVersion() >= 500 || g_director->getPlatform() != Common::kPlatformMacintosh)
		return 0;
	if (_sprite->getMemberType() != kBitmapSprite || !_sprite->_cast || _sprite->_cast->_type != kCastBitmap)
		return 0;
	if (_sprite->_ink != kInkTypeBackgndTrans && _sprite->_ink != kInkTypeMatte)
		return 0;
	// D4 does not smooth 1-bit pictures and blended sprites (0x50f4a, 0x50bca)
	if (g_director->getVersion() >= 400 && ((_sprite->_thickness & kTHasBlend) || ((BitmapCastMember *)_sprite->_cast)->_bitsPerPixel == 1))
		return 0;
	return (_sprite->_thickness & 0x60) >> 5;
}

// The Mac D4 player makes the box of a bitmap larger for the smoothing. When it
// then doesn't smooth it, it stretches the picture to that box (T_ANTI01).
bool Channel::isEnlargedByAntiAlias() const {
	return g_director->getVersion() >= 400 && g_director->getVersion() < 500 && g_director->getPlatform() == Common::kPlatformMacintosh &&
		_sprite->getMemberType() == kBitmapSprite && _sprite->_cast && _sprite->_cast->_type == kCastBitmap &&
		(_sprite->_thickness & 0x60) && !getAntiAlias();
}

Common::Rect Channel::getDrawnRect() {
	Common::Rect rect = getBbox();
	// The Mac D3 player smooths the edges on a larger area (0x40d48)
	if (!rect.isEmpty() && (getAntiAlias() || isEnlargedByAntiAlias()))
		rect.grow(2);
	return rect;
}

Common::Rect Channel::getRollOverBbox() {
	// In D4 and below, the rollOver command will check against whatever the last
	// contents of the sprite were, regardless of whether the score has zeroed it out.
	// A D2/D3 QuickDraw shape has no cast member, but is not blank.
	if (g_director->getVersion() < 500 && _sprite->_castId.member == 0 && !_sprite->isQDShape()) {
		return _rollOverBbox;
	}
	return getBbox();
}

bool Channel::isStretched() {
	return _sprite->_stretch;
}

bool Channel::isEmpty() {
	return (_sprite->_spriteType == kInactiveSprite);
}

// A sprite of type 16 takes its type from its cast member.
// Director 5 scores give field sprites this type.
bool Channel::isTextSprite() {
	return _sprite->getMemberType() == kTextSprite;
}

bool Channel::isActiveText() {
	if (!isTextSprite())
		return false;

	if (_widget && _widget->hasAllFocus())
		return true;

	return false;
}

CollisionTest Channel::isMouseIn(const Common::Point &pos, bool includeInvisible) {
	if (!_visible && !includeInvisible)
		return kCollisionNo;

	// D7 doesn't find the member without an image there, although its rect stays
	// and the rollOver of the sprite is still 1 (T_MCST01 in D7-unit)
	if (_hasMemberlessBbox && g_director->getVersion() >= 700)
		return kCollisionNo;

	const Common::Rect bbox = getBbox();

	if (_sprite->_cast) {
		return _sprite->_cast->isWithin(bbox, pos, _sprite->_ink);
	} else if (!bbox.contains(pos)) {
		return kCollisionNo;
	}

	return kCollisionYes;
}

bool Channel::isMatteIntersect(Channel *channel) {
	Common::Rect myBbox = getLingoBbox();
	Common::Rect yourBbox = channel->getLingoBbox();
	Common::Rect intersectRect = myBbox.findIntersectingRect(yourBbox);

	if (intersectRect.isEmpty())
		return false;
	Graphics::Surface *myMatte = nullptr;
	Graphics::Surface *yourMatte = nullptr;

	if (BitmapCastMember *bitmap = getDrawnMatteBitmap())
		myMatte = bitmap->getMatte(myBbox);
	if (BitmapCastMember *bitmap = channel->getDrawnMatteBitmap())
		yourMatte = bitmap->getMatte(yourBbox);

	// A bitmap without white pixels has no matte: all of its box is solid
	for (int i = intersectRect.top; i < intersectRect.bottom; i++) {
		const byte *my = myMatte ? (const byte *)myMatte->getBasePtr(intersectRect.left - myBbox.left, i - myBbox.top) : nullptr;
		const byte *your = yourMatte ? (const byte *)yourMatte->getBasePtr(intersectRect.left - yourBbox.left, i - yourBbox.top) : nullptr;

		for (int j = 0; j < intersectRect.width(); j++)
			if ((!my || my[j]) && (!your || your[j]))
				return true;
	}

	return false;
}

bool Channel::isMatteBoxIntersect(Channel *channel) {
	Common::Rect myBbox = getLingoBbox();
	Common::Rect yourBbox = channel->getLingoBbox();
	Common::Rect intersectRect = myBbox.findIntersectingRect(yourBbox);

	if (intersectRect.isEmpty())
		return false;
	Graphics::Surface *myMatte = nullptr;

	if (BitmapCastMember *bitmap = getDrawnMatteBitmap())
		myMatte = bitmap->getMatte(myBbox);

	if (!myMatte)
		return true;

	for (int i = intersectRect.top; i < intersectRect.bottom; i++) {
		const byte *my = (const byte *)myMatte->getBasePtr(intersectRect.left - myBbox.left, i - myBbox.top);

		for (int j = intersectRect.left; j < intersectRect.right; j++, my++)
			if (*my)
				return true;
	}

	return false;
}


// The bounding box of channel lies within my matte
bool Channel::isMatteBoxWithin(Channel *channel) {
	Common::Rect myBbox = getLingoBbox();
	Common::Rect yourBbox = channel->getLingoBbox();

	// D7 only looks at the part of the box that overlaps mine
	if (g_director->getVersion() >= 700)
		yourBbox = myBbox.findIntersectingRect(yourBbox);

	if (yourBbox.isEmpty() || !myBbox.contains(yourBbox))
		return false;
	Graphics::Surface *myMatte = nullptr;

	if (BitmapCastMember *bitmap = getDrawnMatteBitmap())
		myMatte = bitmap->getMatte(myBbox);

	if (!myMatte)
		return true;

	for (int i = yourBbox.top; i < yourBbox.bottom; i++) {
		const byte *my = (const byte *)myMatte->getBasePtr(yourBbox.left - myBbox.left, i - myBbox.top);

		for (int j = yourBbox.left; j < yourBbox.right; j++, my++)
			if (!*my)
				return false;
	}

	return true;
}

// this contains channel. i.e. myBox contain yourBox
bool Channel::isMatteWithin(Channel *channel) {
	Common::Rect myBbox = getLingoBbox();
	Common::Rect yourBbox = channel->getLingoBbox();
	Common::Rect intersectRect = myBbox.findIntersectingRect(yourBbox);

	if (!myBbox.contains(yourBbox))
		return false;
	Graphics::Surface *myMatte = nullptr;
	Graphics::Surface *yourMatte = nullptr;

	if (BitmapCastMember *bitmap = getDrawnMatteBitmap())
		myMatte = bitmap->getMatte(myBbox);
	if (BitmapCastMember *bitmap = channel->getDrawnMatteBitmap())
		yourMatte = bitmap->getMatte(yourBbox);

	for (int i = intersectRect.top; i < intersectRect.bottom; i++) {
		const byte *my = myMatte ? (const byte *)myMatte->getBasePtr(intersectRect.left - myBbox.left, i - myBbox.top) : nullptr;
		const byte *your = yourMatte ? (const byte *)yourMatte->getBasePtr(intersectRect.left - yourBbox.left, i - yourBbox.top) : nullptr;

		for (int j = 0; j < intersectRect.width(); j++)
			if (my && !my[j] && (!your || your[j]))
				return false;
	}

	return true;
}

bool Channel::isActiveVideo() {
	if (_sprite && (!_sprite->_cast || _sprite->_cast->_type != kCastDigitalVideo))
		return false;

	return true;
}

void Channel::updateVideoTime() {
	if (isActiveVideo())
		_movieTime = ((DigitalVideoCastMember *)_sprite->_cast)->getMovieCurrentTime();
}

bool Channel::isVideoDirectToStage() {
	if (!_sprite->_cast || _sprite->_cast->_type != kCastDigitalVideo)
		return false;

	// With its video turned off, the member leaves its place empty
	DigitalVideoCastMember *video = (DigitalVideoCastMember *)_sprite->_cast;
	return video->_directToStage && video->_enableVideo;
}

void Channel::setAutoType() {
	// Starting in D4, setting a sprite's castNum also sets its type
	// to an appropriate default. Before D4 it had to be set manually.
	// QDShapes have no associated cast, so their type must not change.
	if (g_director->getVersion() < 400 || _sprite->isQDShape() || _sprite->_castId == CastMemberID(0, 0))
		return;

	// In D7, a sprite in an empty channel is made black on white by its first
	// member, unless its type or one of its colors was set before that. Until
	// then, both colors read 0. Checked in D7 for Windows (T_REGP01, T_SCOL01).
	if (g_director->getVersion() >= 700 && _sprite->_spriteType == kInactiveSprite && _sprite->_cast &&
			!_sprite->_colorcode && !_sprite->_foreColorIndex && !_sprite->_backColorIndex) {
		_sprite->_foreColorIndex = 255;
		_sprite->_foreColor = g_director->_wm->_colorBlack;
	}

	_sprite->_spriteType = kCastMemberSprite;
	// From D5, the type stays 16; see Sprite::getMemberType()
	if (!_sprite->_cast || g_director->getVersion() >= 500)
		return;

	// Only bitmap, text and buttons get a more specific type
	switch (_sprite->_cast->_type) {
	case kCastBitmap:
		_sprite->_spriteType = kBitmapSprite;
		break;
	case kCastText:
		_sprite->_spriteType = kTextSprite;
		break;
	case kCastButton:
		switch (((TextCastMember *)_sprite->_cast)->_buttonType) {
		case kTypeButton:
			_sprite->_spriteType = kButtonSprite;
			break;
		case kTypeCheckBox:
			_sprite->_spriteType = kCheckboxSprite;
			break;
		case kTypeRadio:
			_sprite->_spriteType = kRadioButtonSprite;
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}
}

// Members that draw nothing on the stage and have no rect of their own
static bool hasImage(CastType type) {
	switch (type) {
	case kCastLingoScript:
	case kCastSound:
	case kCastPalette:
	case kCastTransition:
		return false;
	default:
		return true;
	}
}

void Channel::setCast(CastMemberID memberID) {
	// release previous widget
	if (_sprite->_cast)
		_sprite->_cast->releaseWidget();

	bool hasChanged = _sprite->_castId != memberID;

	// A video that leaves the channel must not go on changing it
	if (hasChanged && _sprite->_cast && _sprite->_cast->_type == kCastDigitalVideo) {
		DigitalVideoCastMember *old = (DigitalVideoCastMember *)_sprite->_cast;
		if (old->_channel == this)
			old->setChannel(nullptr);
	}

	// Real D4 to D7 (T_MCST01): a sprite given a member that has no image,
	// such as a script, keeps the rect it was last drawn with, even when its loc
	// changes, until it gets a member with an image again. The rollOver
	// and, up to D6, the mouseCast still find it there. Casino!'s ACM Lobby button relies
	// on this: it sets its sprite to a script member, then checks the
	// mouseCast.
	Common::Rect oldBbox = getLingoBbox();

	// Replace the cast member in the sprite. The stored size stays:
	// a stretched sprite keeps it, an unstretched one is drawn at the
	// size of its new member.
	_sprite->setCast(memberID);

	_hasMemberlessBbox = false;
	if (_sprite->_cast && !hasImage(_sprite->_cast->_type)) {
		_memberlessBbox = oldBbox;
		_hasMemberlessBbox = true;
	}

	// Duplicate of the special cases in setClean.
	// Maybe it makes sense to force setClean to use setCast instead?
	if (hasChanged && _sprite->_cast) {
		if (_sprite->_cast->_type == kCastDigitalVideo) {
			DigitalVideoCastMember *dv = (DigitalVideoCastMember *)_sprite->_cast;
			if (dv->loadVideoFromCast()) {
				_movieTime = 0;
				// The previous video's span must not cut this one short;
				// startVideo() sets the stop time to the new video's end
				_startTime = 0;
				_stopTime = 0;
				dv->setChannel(this);
				dv->startVideo();
			}
		} else if (_sprite->_cast->_type == kCastFilmLoop ||
					_sprite->_cast->_type == kCastMovie) {
			// brand new film loop, reset the frame counter.
			_filmLoopFrame = 1;
		}
	}

	replaceWidget();

	// Based on Director in a Nutshell, page 15
	_sprite->setAutoPuppet(kAPCast, true);
	setNeedsDraw();
}

void Channel::setClean(Sprite *nextSprite, bool partial) {
	if (!nextSprite)
		return;

	CastMemberID previousCastId(0, 0);
	bool replace = isDirty(nextSprite);

	// for dirty situation that we need to replace widget.
	// if cast are modified, then we need to replace it
	// if cast size are changed, and we may need to replace it, because we may having the scaled bitmap castmember
	// other situation, e.g. position changing, we will let channel to handle it. So we don't have to replace widget
	bool dimsChanged = !hasTextCastMember(_sprite) && (_sprite->_width != nextSprite->_width || _sprite->_height != nextSprite->_height);

	// if spriteType is changing, then we may need to re-create the widget since spriteType will guide when we creating widget
	bool spriteTypeChanged = _sprite->_spriteType != nextSprite->_spriteType;

	if (nextSprite) {
		// for the non-puppet QDShape, since we won't use isDirty to check whether the QDShape is changed.
		// so we may always keep the sprite info because we need it to draw QDShape.
		// A sprite with fields set from Lingo (D6+) takes the others from
		// the score, see Sprite::replaceFrom()
		if (_sprite->_puppet || (!nextSprite->isQDShape() && partial)) {
			// Updating scripts, etc. does not require a full re-render
			_sprite->_scriptId = nextSprite->_scriptId;
			// A new sprite span can differ from the last one in nothing
			// but its behaviors
			if (g_director->getVersion() >= 600) {
				_sprite->_behaviors = nextSprite->_behaviors;
				_sprite->_spriteInfo = nextSprite->_spriteInfo;
				_startFrame = _sprite->_spriteInfo.startFrame;
				_endFrame = _sprite->_spriteInfo.endFrame;
			}
		} else {
			previousCastId = _sprite->_castId;
			// isDirty() leaves these sprites alone; see what the score
			// changed in the fields Lingo did not set
			bool autoPuppet = _sprite->_autoPuppet != 0;
			Common::Point pos = _sprite->getPosition();
			int16 width = _sprite->_width, height = _sprite->_height;
			InkType ink = _sprite->_ink;
			uint32 foreColor = _sprite->_foreColor, backColor = _sprite->_backColor;
			byte blendAmount = _sprite->_blendAmount;
			byte flip = _sprite->_thickness & kTFlip;
			int32 angleRot = _sprite->_angleRot, angleSkew = _sprite->_angleSkew;
			bool warped = _sprite->isWarped();
			replaceSprite(nextSprite);
			// A warped bitmap has a widget of the member's own size
			dimsChanged |= warped != _sprite->isWarped();
			if (autoPuppet) {
				bool sizeChanged = width != _sprite->_width || height != _sprite->_height;
				replace |= previousCastId != _sprite->_castId || pos != _sprite->getPosition() ||
					sizeChanged || ink != _sprite->_ink || foreColor != _sprite->_foreColor ||
					backColor != _sprite->_backColor || blendAmount != _sprite->_blendAmount ||
					flip != (_sprite->_thickness & kTFlip) || angleRot != _sprite->_angleRot || angleSkew != _sprite->_angleSkew;
				dimsChanged |= sizeChanged && !hasTextCastMember(_sprite);
			}
		}
	}

	// FIXME: organize the logic here.
	// for the dirty puppet sprites, we will always replaceWidget since previousCastId is 0, but we shouldn't replace the widget of there are only position changing
	// e.g. we won't want a puppet editable text sprite changing because that will cause the loss of text.
	if (replace) {
		replaceWidget(previousCastId, dimsChanged || spriteTypeChanged);
	}

	// A widget kept across a score move must follow the sprite, or
	// it keeps catching clicks at the old place. Operation: Weather
	// Disaster moves its inventory panel below the stage for the
	// database, where it covered the article field's scroll bar.
	if (_widget && !_sprite->_hasQuad) {
		Common::Rect bbox = getBbox(true);
		if (_widgetEnlarged && !bbox.isEmpty())
			bbox.grow(2);
		Common::Rect dims = _widget->getDimensions();
		if (dims.left != bbox.left || dims.top != bbox.top) {
			dims.moveTo(bbox.left, bbox.top);
			_widget->setDimensions(dims);
		}
	}

	// The selection first: a field made editable here is activated by
	// updateTextCast(), which shows the selection it has. The Apartment's
	// Testing User sets the selection to 0 before its field is editable.
	updateGlobalAttr();
	updateTextCast();

	// reset the stop time when we are not playing video
	if (_stopTime && (!_sprite->_cast || (_sprite->_cast && _sprite->_cast->_type != kCastDigitalVideo)))
		_stopTime = 0;

	_widgetDirty = false;
}

void Channel::setStretch(bool enabled) {
	if (enabled == _sprite->_stretch)
		return;

	// Only the flag changes. It decides whether the sprite is drawn at
	// the stored size or at the size of its member.
	keepLingoBbox();
	_sprite->_stretch = enabled;
	setDirty();
	replaceWidget();
	setNeedsDraw();
}

// this is used to for setting and updating text castmember
// e.g. set editable, update dims for auto expanding
void Channel::updateTextCast() {
	if (!_sprite->_cast || _sprite->_cast->_type != kCastText)
		return;

	setEditable(_sprite->getEditable());

	if (_widget) {
		Graphics::MacText *textWidget = (Graphics::MacText *)_widget;
		// if we got auto expand text, then we update dims to sprite
		if (!textWidget->getFixDims() && (_sprite->_width != _widget->_dims.width() || _sprite->_height != _widget->_dims.height())) {
			sizeSpriteFromWidget();
			setDirty();
		}
	}
}

// Let the user type in a field that has already been drawn
void Channel::activateField() {
	updateGlobalAttr();
	updateTextCast();
	setDirty();
}

bool Channel::getEditable() {
	if (_sprite->_cast && _sprite->_cast->_type == kCastText) {
		if (_widget && (Graphics::MacText *)_widget->isEditable()) {
			return true;
		}
	}
	return false;
}

void Channel::setEditable(bool editable) {
	if (_sprite->_cast && _sprite->_cast->_type == kCastText) {
		// if the sprite is editable, then we refresh the selEnd and setStart
		if (_widget) {
			((Graphics::MacText *)_widget)->setEditable(editable);
			// we only set the first editable text member in score active
			if (editable && g_director->getVersion() < 700) {
				Graphics::MacWidget *activewidget = g_director->_wm->getActiveWidget();
				if (activewidget == nullptr || !activewidget->isEditable())
					g_director->_wm->setActiveWidget(_widget);
			}
		}
	}
}

// we may optimize this by only update those attributes when we are changing them
// but not to pass them to widgets every time
void Channel::updateGlobalAttr() {
	if (!_sprite->_cast)
		return;

	// update text info, including selEnd and selStart
	if (g_director->getVersion() < 700 && _sprite->_cast->_type == kCastText && _sprite->_editable && _widget && !((TextCastMember *)_sprite->_cast)->keepsOwnSelection())
		((Graphics::MacText *)_widget)->setSelRange(g_director->getCurrentMovie()->_selStart, g_director->getCurrentMovie()->_selEnd);

	// update button info, including checkBoxType
	if ((_sprite->_cast->_type == kCastButton || isButtonSprite(_sprite->_spriteType)) && _widget) {
		((Graphics::MacButton *)_widget)->setCheckBoxType(g_director->getCurrentMovie()->_checkBoxType);
		((Graphics::MacButton *)_widget)->setCheckBoxAccess(g_director->getCurrentMovie()->_checkBoxAccess);
	}
}

void Channel::replaceSprite(Sprite *nextSprite) {
	if (!nextSprite)
		return;

	if (nextSprite->_castId != _sprite->_castId)
		_hasMemberlessBbox = false;

	bool hasWidget = _sprite->_cast && _widget;
	// release the widget, because we may having the new one
	if (_sprite->_cast && !canKeepWidget(_sprite, nextSprite)) {
		_sprite->_cast->releaseWidget();
		hasWidget = false;
	}
	int16 width = _sprite->_width;
	int16 height = _sprite->_height;
	int16 reportedWidth = _sprite->_reportedWidth;
	int16 reportedHeight = _sprite->_reportedHeight;

	if (!(_sprite->_puppet || _sprite->getAutoPuppet(kAPCast)) && (_sprite->_castId != nextSprite->_castId)) {
		// if there's a video in the old sprite that's different, stop it before we continue
		if (_sprite->_cast && _sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)_sprite->_cast)->stopVideo();
			((DigitalVideoCastMember *)_sprite->_cast)->seekMovie(0);
			((DigitalVideoCastMember *)_sprite->_cast)->setChannel(nullptr);
		}
		// if there's a video in the new sprite that's different, start it before we continue
		if (nextSprite->_cast && nextSprite->_cast->_type == kCastDigitalVideo) {
			if (((DigitalVideoCastMember *)nextSprite->_cast)->loadVideoFromCast()) {
				_movieTime = 0;
				_movieRate = 1.0;
				((DigitalVideoCastMember *)nextSprite->_cast)->setChannel(this);
				_startTime = 0;

				_stopTime = ((DigitalVideoCastMember *)nextSprite->_cast)->getMovieTotalTime();
				((DigitalVideoCastMember *)nextSprite->_cast)->rewindVideo();
				((DigitalVideoCastMember *)nextSprite->_cast)->startVideo();
			}
		}
		// if there's a brand new film loop in the new sprite, reset the frame counter
		if (nextSprite->_cast && nextSprite->_cast->_type == kCastFilmLoop) {
			_filmLoopFrame = 1;
		}
	}

	_sprite->replaceFrom(nextSprite);
	if (!_sprite->_autoPuppet)
		_hasLingoBbox = false;

	// See updateDragPosition(). A location set from Lingo in D6 is kept
	// by its auto-puppet instead.
	if (g_director->getVersion() < 700) {
		if (!_sprite->_moveable)
			_hasDragPosition = false;
		else if (_hasDragPosition && !_sprite->getAutoPuppet(kAPLoc))
			_sprite->_startPoint = _dragPosition;
	}

	// TODO: auto expand text size is meaning less for us, not all text
	// since we are using initialRect for the text cast member now, then the sprite size is meaning less for us.
	// thus, we keep the _sprite size here
	if (hasTextCastMember(_sprite) && hasWidget) {
		_sprite->_width = width;
		_sprite->_height = height;
		_sprite->_reportedWidth = reportedWidth;
		_sprite->_reportedHeight = reportedHeight;
	}

	if (g_director->getVersion() >= 600) {
		_startFrame = _sprite->_spriteInfo.startFrame;
		_endFrame = _sprite->_spriteInfo.endFrame;
	}
}

// Before D7 the projector keeps a drag position for every channel that was
// moveable in the previous frame, and puts it over the score location
// (Mac D4: Score_applyDragPositions @ 0x41df8). It is taken from the score
// one frame after the sprite becomes moveable, unless Lingo or a drag set
// it first, and dropped once the sprite stops being moveable. Real D4:
// T_SPRT14, real D6: T_SPRT51. Without it a dragged sprite jumps back
// whenever the score rewrites its location, e.g. on every go("LOOP") in
// Alice's STONE.DIR.
void Channel::updateDragPosition(Sprite *nextSprite) {
	if (g_director->getVersion() >= 700 || !nextSprite || _sprite->_puppet)
		return;

	// _sprite still holds the previous frame here
	if (!_sprite->_moveable) {
		_hasDragPosition = false;
	} else if (!_hasDragPosition) {
		_hasDragPosition = true;
		_dragPosition = nextSprite->getPosition();
	}
}

// Lingo changed the sprite. Director compares each sprite with what is on
// the screen whenever it draws the stage, so the next updateStage shows
// the change, and not only the next frame.
void Channel::setDirty() {
	_widgetDirty = true;
	setNeedsDraw();
}

void Channel::setPosition(int x, int y, bool force) {
	Common::Point newPos(x, y);
	if (_constraint > 0 && _score && _constraint <= _score->_channels.size()) {
		Common::Rect constraintBbox = _score->_channels[_constraint]->getRollOverBbox();
		newPos.x = MIN(constraintBbox.right, MAX(constraintBbox.left, newPos.x));
		newPos.y = MIN(constraintBbox.bottom, MAX(constraintBbox.top, newPos.y));
	}
	_sprite->setPosition(newPos.x, newPos.y);
	if (g_director->getVersion() < 700) {
		// Remember where a moveable sprite was dragged or moved by Lingo,
		// see replaceSprite().
		_hasDragPosition = _sprite->_moveable;
		_dragPosition = newPos;
	}
	// Update the dimensons on the widget
	if (_widget) {
		Common::Rect dims = _widget->getDimensions();
		dims.translate(newPos.x - dims.left, newPos.y - dims.top);
		_widget->setDimensions(dims);
	}
}

// Whether the text is laid out to the size of the sprite, and that changed
bool Channel::needsNewTextSize(const Sprite *sprite) const {
	return sprite->_cast->_type == kCastText && ((TextCastMember *)sprite->_cast)->takesSpriteSize() &&
		(_widget->_dims.width() != sprite->_width || _widget->_dims.height() != sprite->_height);
}

// here is the place for deciding whether the widget can be keep or not
// here's the definition, we first need to have widgets to keep, and the cast is not modified(modified means we need to re-create the widget)
// and the castId should be same while castId should not be zero
// The ink decides how a stretched bitmap is scaled
int Channel::getStretchMode() {
	if (!_sprite || !_sprite->_cast || _sprite->_cast->_type != kCastBitmap)
		return kStretchNearest;
	const Common::Rect own = _sprite->_cast->getInitialRect(), box(getBbox(true));
	if (own.width() == box.width() && own.height() == box.height())
		return kStretchNearest;
	return ((BitmapCastMember *)_sprite->_cast)->getStretchMode(_sprite->_ink);
}

bool Channel::canKeepWidget(CastMemberID castId) {
	if (_widget && _sprite && _sprite->_cast && !_sprite->_cast->isModified() && castId.member && castId == _sprite->_castId) {
		if (_widgetMaskBounds != _sprite->getMaskBounds())
			return false;
		if (_widgetStretch != getStretchMode() || _widgetEnlarged != isEnlargedByAntiAlias())
			return false;
		return !needsNewTextSize(_sprite);
	}
	return false;
}

bool Channel::canKeepWidget(Sprite *currentSprite, Sprite *nextSprite) {
	if (_widget && currentSprite && currentSprite->_cast && nextSprite && nextSprite->_cast && !currentSprite->_cast->isModified() && currentSprite->_castId == nextSprite->_castId && currentSprite->_castId.member) {
		return !needsNewTextSize(nextSprite);
	}
	return false;
}

// currently, when we are setting hilite, we delete the widget and the re-create it
// so we may optimize this if this operation takes much time
void Channel::replaceWidget(CastMemberID previousCastId, bool force) {
	// An embedded movie is composited via getSubChannels(); its own channels
	// must not create widgets, or the shared window would draw them at the
	// embedded movie's native position.
	if (_score && _score->getMovie() && _score->getMovie()->_isEmbedded) {
		if (_widget) {
			delete _widget;
			_widget = nullptr;
		}
		return;
	}

	// A bitmap drawn through a quad is warped from the member at its own
	// size, so moving the corners needs no new widget
	bool quadBitmap = _sprite && _sprite->isWarped() && _sprite->_cast && _sprite->_cast->canTransform();
	if (!force && quadBitmap && _widget && _widgetCastId == _sprite->_castId && !_sprite->_cast->isModified()) {
		Common::Rect native = _sprite->_cast->getInitialRect();
		Graphics::ManagedSurface *srf = _widget->getSurface();
		if (srf && srf->w == native.width() && srf->h == native.height())
			return;
	}

	// if the castmember is the same, and we are not modifying anything which cannot be handle by channel. Then we don't replace the widget
	if (!force && canKeepWidget(previousCastId)) {
		debug(5, "Channel::replaceWidget(): skip deleting %s", _sprite->_castId.asString().c_str());
		return;
	}

	// A field that is being typed in stays active, with its insertion point and
	// selection, when only its looks change. Barbie and her Magical House sets
	// the textFont and textSize of its name box on every key.
	bool keepActive = false;
	Graphics::MacText::EditPosition position;
	Common::U32String oldText;
	bool isD7 = g_director->getVersion() >= 700;
	if (isD7 && _score)
		_score->storeFieldSelection();
	if (!isD7 && _widget && _widget->isEditable() && g_director->_wm->getActiveWidget() == _widget &&
			_sprite && _sprite->_cast && _sprite->_cast->_type == kCastText && _widgetCastId == _sprite->_castId) {
		Graphics::MacText *text = (Graphics::MacText *)_widget;
		keepActive = true;
		position = text->getEditPosition();
		oldText = text->getPlainText();
	}

	if (_widget) {
		delete _widget;
		_widget = nullptr;
	}
	_quadValid = false;

	if (_sprite && _sprite->_cast) {
		// use sprite type to guide us how to draw the cast
		// if the type don't match, then we will set it as transparent. i.e. don't create widget
		if (!_sprite->checkSpriteType())
			return;

		if (_sprite->_cast->needsReload()) {
			_sprite->_cast->load();
		}
		// always use the unstretched dims.
		// because only the stretched sprite will have different channel size and sprite size
		// we need the original image to scale the sprite.
		// for the scaled bitmap castmember, it has scaled dims on sprite size, so we don't have to worry about it.
		Common::Rect bbox(getBbox(true));
		_widgetEnlarged = isEnlargedByAntiAlias();
		if (_widgetEnlarged && !bbox.isEmpty())
			bbox.grow(2);
		if (quadBitmap) {
			Common::Rect native = _sprite->_cast->getInitialRect();
			if (native.width() > 0 && native.height() > 0)
				bbox = Common::Rect(bbox.left, bbox.top, bbox.left + native.width(), bbox.top + native.height());
		}
		_sprite->_cast->setModified(false);
		_widgetCastId = _sprite->_castId;
		_widgetMaskBounds = _sprite->getMaskBounds();
		_widgetStretch = getStretchMode();
		if (_score)
			_textPalette = _score->getCurrentPalette();

		_widget = _sprite->_cast->createWidget(bbox, this, _sprite->getMemberType());
		if (_widget) {
			_widget->_priority = _priority;
			if (keepActive && _sprite->getEditable() && ((Graphics::MacText *)_widget)->getPlainText() == oldText) {
				Graphics::MacText *text = (Graphics::MacText *)_widget;
				text->setEditable(true);
				g_director->_wm->setActiveWidget(text);
				text->setEditPosition(position);
			}
			if (isD7 && _score)
				_score->showFieldSelection(this);
			_widget->draw();

			// Only auto-expanding text (and buttons) size the sprite from the widget:
			// fixed text would re-add its shadow chrome each rebuild and creep larger.
			// A D2/D3 text member on a button sprite is drawn as a button too.
			// A D2 field is drawn in its member rect whatever the score
			// says (The Apartment's Selecting Text paragraph is 52 pixels
			// tall in the score and 156 in the member, and MacroMind
			// Player 2.0.1 shows all ten lines).
			if (_sprite->_cast->_type == kCastButton || isButtonSprite(_sprite->_spriteType) ||
					(_sprite->_cast->_type == kCastText && (!((Graphics::MacText *)_widget)->getFixDims() || g_director->getVersion() < 300))) {
				sizeSpriteFromWidget();
			}
		}
	}
}

// Draw and hit-test the sprite at its widget's size. The projector still
// reports the size from the score (or Lingo) as the sprite's width and
// height, although its left, top, right and bottom follow the drawn rect.
void Channel::sizeSpriteFromWidget() {
	if (_sprite->_reportedWidth < 0)
		_sprite->_reportedWidth = _sprite->_width;
	if (_sprite->_reportedHeight < 0)
		_sprite->_reportedHeight = _sprite->_height;
	_sprite->_width = _widget->_dims.width();
	_sprite->_height = _widget->_dims.height();
}

// T_TEXT09: Windows D4 matches the RGB colours of a text to the palette when
// it draws it. A palette change alone leaves the text on stage with its old
// colour indices, and only the areas redrawn after it get new ones. Colours
// that Lingo set keep their index.
void Channel::matchTextColors() {
	if (!_widget || !_score || !_sprite->_cast || !g_director->_wm->_pixelformat.isCLUT8())
		return;
	if (_sprite->_cast->_type != kCastText && _sprite->_cast->_type != kCastButton)
		return;

	CastMemberID palette = _score->getCurrentPalette();
	if (_textPalette == palette)
		return;

	_textPalette = palette;
	if (((Graphics::MacText *)_widget)->refreshTextColors(_sprite->_cast->getBackColor()))
		_widget->draw();
}

bool Channel::updateWidget() {
	if (_sprite->_cast && (_sprite->_cast->_type == kCastDigitalVideo) && _sprite->_cast->isModified()) {
		replaceWidget();
		return true;
	}

	if (_sprite->_cast && (_sprite->_cast->_type == kCastText) && _sprite->_editable) {
		if (_widget && _widget->_active) {
			// small hack: update the castID/scriptID used for keyDown events.
			// typing happens at the WM level, and this is one of the few places we can intercept it
			Movie *movie = g_director->getCurrentMovie();
			movie->_currentKeyDownCastID = _sprite->_castId;
			movie->_currentKeyDownSpriteScriptID = _sprite->_scriptId;
			movie->_currentKeyDownSpriteImmediate = _sprite->_immediate;
		}
	}

	if (_widget && _widget->needsRedraw()) {
		if (_sprite->_cast) {
			_sprite->_cast->updateFromWidget(_widget, _sprite->_editable);

		}
		_widget->draw();
		return true;
	}
	return false;
}

bool Channel::isTrail() {
	return _sprite->_trails;
}

// Whether a full "limit to field size" field in this channel drops a key
// that the keyDown scripts passed on
bool Channel::dropsTypedKey(const Common::KeyState &kbd) {
	if (!_sprite->_cast || _sprite->_cast->_type != kCastText || isButtonSprite(_sprite->_spriteType))
		return false;

	return ((TextCastMember *)_sprite->_cast)->dropsTypedKey((Graphics::MacText *)_widget, kbd);
}

// The text widget under a mouse query, or null (with a warning if the
// sprite is text but its widget is missing)
Graphics::MacText *Channel::mouseTextWidget(const char *query) {
	if (!isTextSprite())
		return nullptr;

	if (!_widget) {
		warning("Channel::%s: the text sprite has no widget", query);
		return nullptr;
	}

	return (Graphics::MacText *)_widget;
}

int Channel::getMouseChar(int x, int y) {
	Graphics::MacText *text = mouseTextWidget("getMouseChar");
	return text ? text->getMouseChar(x, y) : -1;
}

int Channel::getMouseWord(int x, int y) {
	Graphics::MacText *text = mouseTextWidget("getMouseWord");
	return text ? text->getMouseWord(x, y) : -1;
}

int Channel::getMouseItem(int x, int y) {
	Graphics::MacText *text = mouseTextWidget("getMouseItem");
	return text ? text->getMouseItem(x, y) : -1;
}

int Channel::getMouseLine(int x, int y) {
	Graphics::MacText *text = mouseTextWidget("getMouseLine");
	return text ? text->getMouseLine(x, y) : -1;
}

bool Channel::hasSubChannels() {
	if ((_sprite->_cast) && (_sprite->_cast->_type == kCastFilmLoop || _sprite->_cast->_type == kCastMovie)) {
		return true;
	}
	return false;
}

Common::Array<Channel> *Channel::getSubChannels() {
	if (_sprite->_cast) {
		Common::Rect bbox = getBbox();
		if (_sprite->_cast->_type == kCastFilmLoop)
			return ((FilmLoopCastMember *)_sprite->_cast)->getSubChannels(bbox, _filmLoopFrame);
		else if (_sprite->_cast->_type == kCastMovie)
			return ((MovieCastMember *)_sprite->_cast)->getSubChannels(bbox, _filmLoopFrame);
	}
	warning("Channel doesn't have any sub-channels");
	return nullptr;
}

CastMemberID Channel::getSubChannelSound1() {
	if (_sprite->_cast) {
		if (_sprite->_cast->_type == kCastFilmLoop)
			return ((FilmLoopCastMember *)_sprite->_cast)->getSubChannelSound1(_filmLoopFrame);
		else if (_sprite->_cast->_type == kCastMovie)
			return ((MovieCastMember *)_sprite->_cast)->getSubChannelSound1(_filmLoopFrame);
	}
	warning("Channel doesn't have any sub-channels");
	return CastMemberID();
}

CastMemberID Channel::getSubChannelSound2() {
	if (_sprite->_cast) {
		if (_sprite->_cast->_type == kCastFilmLoop)
			return ((FilmLoopCastMember *)_sprite->_cast)->getSubChannelSound2(_filmLoopFrame);
		else if (_sprite->_cast->_type == kCastMovie)
			return ((MovieCastMember *)_sprite->_cast)->getSubChannelSound2(_filmLoopFrame);
	}
	warning("Channel doesn't have any sub-channels");
	return CastMemberID();
}

Common::String Channel::formatInfo() {
	return Common::String::format("[sprite: %s], visible: %d, constraint: %d, movieRate: %f, movieTime: %d (%f), filmLoopFrame: %d, startTime: %d, stopTime: %d",
		_sprite->formatInfo().c_str(), _visible,
		_constraint, _movieRate, _movieTime, (float)(_movieTime/60.0f), _filmLoopFrame, _startTime, _stopTime);
}

} // End of namespace Director
