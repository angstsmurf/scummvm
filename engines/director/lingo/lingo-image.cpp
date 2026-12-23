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

// Image objects, new in Director 8. Everything here was measured in
// Director 8.5 for Windows or read from its code (Dirapi.dll 0x680a4afb to
// 0x680a8061 and the blitter in Iml32.dll) unless noted otherwise.

#include "common/array.h"
#include "graphics/primitives.h"
#include "graphics/surface.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/quadmap.h"
#include "director/castmember/bitmap.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-image.h"
#include "director/lingo/lingo-the.h"

namespace Director {

static const PaletteType kBuiltinPalettes[] = {
	kClutSystemMac, kClutRainbow, kClutGrayscale, kClutPastels, kClutVivid, kClutNTSC,
	kClutMetallic, kClutWeb216, kClutVGA, kClutSystemWin, kClutSystemWinD5
};

static const byte kOneBitPalette[] = { 0xff, 0xff, 0xff, 0, 0, 0 };

// An image made without a palette gets the movie's default palette (real
// 8.5: #systemWinDir4 in a movie whose config says so, #systemWin in a new one)
static CastMemberID defaultImagePalette() {
	Movie *movie = g_director->getCurrentMovie();
	if (movie && movie->getCast() && movie->getCast()->_defaultPalette.member != 0
			&& g_director->hasPalette(movie->getCast()->_defaultPalette))
		return movie->getCast()->_defaultPalette;
	return CastMemberID(g_director->getPlatform() == Common::kPlatformWindows ? kClutSystemWinD5 : kClutSystemMac, -1);
}

static CastMemberID paletteFromDatum(const Datum &d) {
	if (d.isCastRef())
		return *d.u.cast;
	if (d.type == SYMBOL) {
		for (auto type : kBuiltinPalettes) {
			if (d.u.s->equalsIgnoreCase(paletteType2str(type)))
				return CastMemberID(type, -1);
		}
	}
	return defaultImagePalette();
}

LingoImage::LingoImage(const Datum &d) {
	if (d.type != PICTUREREF || !d.u.picture)
		return;
	_ref = d.u.picture;
	_picture = _ref->getPicture();
	if (!_picture)
		return;

	if (!_ref->_member.isNull())
		_member = (BitmapCastMember *)g_director->getCurrentMovie()->getCastMember(_ref->_member);
	_depth = _member ? _member->_bitsPerPixel : _ref->_bitsPerPixel;
	_clut = _member ? _member->_clut : _ref->_clut;

	const int bytes = _picture->_surface.format.bytesPerPixel;
	if (bytes > 2)
		_depth = 32;
	else if (bytes == 2)
		_depth = 16;
	else if (_depth < 1 || _depth > 8)
		_depth = 8;

	if (_depth == 1) {
		_palette = kOneBitPalette;
		_paletteColors = 2;
	} else if (_depth <= 8) {
		const PaletteV4 *palette = nullptr;
		if (!_clut.isNull() && g_director->getLoadedPalettes().contains(_clut))
			palette = g_director->getPalette(_clut);
		if (palette) {
			_palette = palette->palette;
			_paletteColors = palette->length;
		} else {
			_palette = g_director->getPalette();
			_paletteColors = g_director->getPaletteColorCount();
		}
		_paletteColors = MIN(_paletteColors, 1 << _depth);
	}
}

int LingoImage::width() const {
	return _picture->_surface.w;
}

int LingoImage::height() const {
	return _picture->_surface.h;
}

bool LingoImage::useAlpha() const {
	return _depth == 32 && (_member ? _member->getUseAlpha() : _ref->_useAlpha);
}

bool LingoImage::getProp(const Common::String &propName, Datum &result) const {
	if (propName.equalsIgnoreCase("width")) {
		result = width();
	} else if (propName.equalsIgnoreCase("height")) {
		result = height();
	} else if (propName.equalsIgnoreCase("rect")) {
		result = Common::Rect(width(), height());
	} else if (propName.equalsIgnoreCase("depth")) {
		result = _depth;
	} else if (propName.equalsIgnoreCase("useAlpha")) {
		result = useAlpha() ? 1 : 0;
	} else if (propName.equalsIgnoreCase("paletteRef")) {
		const CastMemberID clut = _clut.isNull() || _depth > 8 ? defaultImagePalette() : _clut;
		if (clut.member < 0) {
			result = Datum(paletteType2str((PaletteType)clut.member));
			result.type = SYMBOL;
		} else {
			result = Datum(clut);
		}
	} else if (propName.equalsIgnoreCase("ilk")) {
		result = Datum(Common::String(_ref->_isMask ? "mask" : "image"));
		result.type = SYMBOL;
	} else {
		return false;
	}
	return true;
}

bool LingoImage::setProp(const Common::String &propName, const Datum &value) {
	if (propName.equalsIgnoreCase("useAlpha")) {
		// The original reports an error
		if (_depth != 32) {
			warning("LingoImage::setProp(): useAlpha of a %d-bit image", _depth);
			return true;
		}
		const bool useAlpha = value.asInt() != 0;
		if (_member) {
			if (_member->getUseAlpha() != useAlpha) {
				_member->setUseAlpha(useAlpha);
				_member->redrawSprites();
			}
		} else {
			_ref->_useAlpha = useAlpha;
		}
	} else if (propName.equalsIgnoreCase("paletteRef")) {
		if (_member)
			_member->setField(kThePaletteRef, value);
		else
			_ref->_clut = paletteFromDatum(value);
	} else {
		return false;
	}
	return true;
}

uint32 LingoImage::getRaw(int x, int y) const {
	const uint32 pixel = _picture->_surface.getPixel(x, y);
	if (_depth == 1)
		return pixel ? 1 : 0;
	if (_depth <= 8)
		return pixel;

	byte r, g, b;
	_picture->_surface.format.colorToRGB(pixel, r, g, b);
	if (_depth == 16)
		return ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
	const byte a = _picture->_alpha ? *(const byte *)_picture->_alpha->getBasePtr(x, y) : 0xff;
	return ((uint32)a << 24) | (r << 16) | (g << 8) | b;
}

void LingoImage::setRaw(int x, int y, uint32 value) {
	Graphics::Surface &surf = _picture->_surface;
	if (_depth == 1) {
		// Kept as in the bitmap members
		surf.setPixel(x, y, value ? 0xff : 0);
	} else if (_depth <= 8) {
		surf.setPixel(x, y, value & 0xff);
	} else if (_depth == 16) {
		const byte r = (value >> 10) & 0x1f, g = (value >> 5) & 0x1f, b = value & 0x1f;
		surf.setPixel(x, y, surf.format.RGBToColor((r << 3) | (r >> 2), (g << 3) | (g >> 2), (b << 3) | (b >> 2)));
	} else {
		surf.setPixel(x, y, surf.format.RGBToColor((value >> 16) & 0xff, (value >> 8) & 0xff, value & 0xff));
		const byte a = value >> 24;
		if (!_picture->_alpha) {
			if (a == 0xff)
				return;
			_picture->_alpha = new Graphics::Surface();
			_picture->_alpha->create(surf.w, surf.h, Graphics::PixelFormat::createFormatCLUT8());
			memset(_picture->_alpha->getPixels(), 0xff, _picture->_alpha->pitch * surf.h);
		}
		_picture->_alpha->setPixel(x, y, a);
	}
}

LingoImage::Pixel LingoImage::getPixel(int x, int y) const {
	Pixel p;
	if (_depth == 1) {
		p.c[0] = p.c[1] = p.c[2] = getRaw(x, y) ? 0 : 0xff;
	} else if (_depth <= 8) {
		const int index = _picture->_surface.getPixel(x, y);
		if (index < _paletteColors)
			memcpy(p.c, _palette + index * 3, 3);
	} else {
		_picture->_surface.format.colorToRGB(_picture->_surface.getPixel(x, y), p.c[0], p.c[1], p.c[2]);
		if (_picture->_alpha)
			p.a = *(const byte *)_picture->_alpha->getBasePtr(x, y);
	}
	return p;
}

uint32 LingoImage::toRaw(const Pixel &pixel) const {
	const byte r = pixel.c[0], g = pixel.c[1], b = pixel.c[2];
	if (_depth == 32)
		return ((uint32)pixel.a << 24) | (r << 16) | (g << 8) | b;
	if (_depth == 16)
		return ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);

	// The nearest colour. White and black prefer the ends of the palette,
	// the others the last of several equal ones.
	if (_paletteColors > 1 && r == g && g == b && (r == 0 || r == 0xff)) {
		for (int i : { _paletteColors - 1, 0 }) {
			if (_palette[i * 3] == r && _palette[i * 3 + 1] == r && _palette[i * 3 + 2] == r)
				return i;
		}
	}
	uint32 best = 0;
	int bestDistance = 0x7fffffff;
	for (int i = 0; i < _paletteColors; i++) {
		const int dr = _palette[i * 3] - r, dg = _palette[i * 3 + 1] - g, db = _palette[i * 3 + 2] - b;
		const int distance = dr * dr + dg * dg + db * db;
		if (distance <= bestDistance) {
			bestDistance = distance;
			best = i;
		}
	}
	return best;
}

bool LingoImage::equals(const LingoImage &other) const {
	if (_picture == other._picture)
		return true;
	if (width() != other.width() || height() != other.height() || _depth != other._depth || _ref->_isMask != other._ref->_isMask)
		return false;
	if (_depth <= 8 && !(_clut == other._clut) && !_ref->_isMask)
		return false;
	for (int y = 0; y < height(); y++) {
		for (int x = 0; x < width(); x++) {
			if (getRaw(x, y) != other.getRaw(x, y))
				return false;
		}
	}
	return true;
}

void LingoImage::buildInverseTable(Common::Array<byte> &table) const {
	buildImagingInverseTable(table, _palette, _paletteColors);
}

void LingoImage::setPixel(int x, int y, const Pixel &pixel) {
	setRaw(x, y, toRaw(pixel));
}

uint32 LingoImage::toRaw(const Datum &color, byte alpha) const {
	if (color.type != COLORREF)
		return (uint32)color.asInt();
	if (!color.u.color->isRGB && _depth <= 8)
		return color.u.color->index;
	Pixel pixel;
	color.u.color->getRGB(pixel.c[0], pixel.c[1], pixel.c[2]);
	pixel.a = alpha;
	return toRaw(pixel);
}

void LingoImage::changed() {
	if (_member) {
		_member->imageChanged();
		_member->redrawSprites();
	}
}

Datum LingoImage::duplicate() const {
	Datum d;
	d.type = PICTUREREF;
	d.u.picture = new PictureReference;
	d.u.picture->_picture = new Picture(*_picture);
	d.u.picture->_isImage = true;
	d.u.picture->_isMask = _ref->_isMask;
	d.u.picture->_bitsPerPixel = _depth;
	d.u.picture->_clut = _clut;
	d.u.picture->_useAlpha = useAlpha();
	return d;
}

// A new image is white
Datum LingoImage::create(int width, int height, int depth, const CastMemberID &clut) {
	Graphics::PixelFormat format;
	if (depth > 16) {
		format = Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0);
		depth = 32;
	} else if (depth > 8) {
		format = Graphics::PixelFormat(2, 5, 5, 5, 0, 10, 5, 0, 0);
		depth = 16;
	} else {
		format = Graphics::PixelFormat::createFormatCLUT8();
	}

	Picture *picture = new Picture();
	picture->_surface.create(CLIP(width, 0, 0x7fff), CLIP(height, 0, 0x7fff), format);
	if (depth > 8)
		picture->_surface.fillRect(Common::Rect(picture->_surface.w, picture->_surface.h), format.RGBToColor(0xff, 0xff, 0xff));

	Datum d;
	d.type = PICTUREREF;
	d.u.picture = new PictureReference;
	d.u.picture->_picture = picture;
	d.u.picture->_isImage = true;
	d.u.picture->_bitsPerPixel = depth;
	d.u.picture->_clut = clut;
	return d;
}

///////////////////
// Copying
///////////////////

// How much of the source goes through a mask, for each channel: a dark mask
// lets it through. The numbers of an 8-bit mask count, not its colours: 0,
// which is white in most palettes, holds everything back.
static void maskLevels(const LingoImage &mask, int x, int y, byte levels[3]) {
	if (!mask.contains(x, y)) {
		levels[0] = levels[1] = levels[2] = 0;
		return;
	}
	if (mask._depth <= 8) {
		const uint32 value = mask.getRaw(x, y);
		levels[0] = levels[1] = levels[2] = mask._depth == 1 ? (value ? 0xff : 0) : value * 0xff / ((1 << mask._depth) - 1);
		return;
	}
	const LingoImage::Pixel p = mask.getPixel(x, y);
	for (int i = 0; i < 3; i++)
		levels[i] = 0xff - p.c[i];
}

static inline byte blendChannel(byte src, byte dst, int level, bool deepMask) {
	if (level >= 0xff)
		return src;
	if (level <= 0)
		return dst;
	// A mask with colours has a routine of its own
	if (deepMask)
		return ((src * level) >> 8) + ((dst * (0x100 - level)) >> 8);
	return (src * level + dst * (0xff - level)) >> 8;
}

struct CopyParams {
	LingoImage *mask = nullptr;
	Common::Point maskOffset;
	int ink = kInkTypeCopy;
	int blend = 256;
	LingoImage::Pixel foreColor;
	LingoImage::Pixel backColor;
};

// Inks which only images have
static const int kImageInkLighten = 40;
static const int kImageInkDarken = 41;

static int inkFromDatum(const Datum &d) {
	static const struct { const char *name; int ink; } inks[] = {
		{ "transparent", kInkTypeTransparent }, { "reverse", kInkTypeReverse }, { "ghost", kInkTypeGhost },
		{ "notCopy", kInkTypeNotCopy }, { "notTransparent", kInkTypeNotTrans }, { "notReverse", kInkTypeNotReverse },
		{ "notGhost", kInkTypeNotGhost }, { "blend", kInkTypeBlend }, { "addPin", kInkTypeAddPin }, { "add", kInkTypeAdd },
		{ "subtractPin", kInkTypeSubPin }, { "backgroundTransparent", kInkTypeBackgndTrans }, { "lightest", kInkTypeLight },
		{ "subtract", kInkTypeSub }, { "darkest", kInkTypeDark }, { "lighten", kImageInkLighten }, { "darken", kImageInkDarken }
	};
	if (d.type == SYMBOL) {
		for (auto &it : inks) {
			if (d.u.s->equalsIgnoreCase(it.name))
				return it.ink;
		}
		return kInkTypeCopy;
	}
	const int ink = d.asInt();
	// Matte and mask do nothing here
	return (ink >= kInkTypeTransparent && ink <= kInkTypeNotGhost) || (ink >= kInkTypeBlend && ink <= kImageInkDarken) ? ink : kInkTypeCopy;
}

class PixelCopier {
public:
	PixelCopier(LingoImage &dst, const LingoImage &src, const CopyParams &params) : _dst(dst), _src(src), _params(params) {
		static const byte black[3] = { 0, 0, 0 };
		static const byte white[3] = { 0xff, 0xff, 0xff };
		const bool fore = memcmp(params.foreColor.c, black, 3) != 0;
		const bool back = memcmp(params.backColor.c, white, 3) != 0;
		// Back transparent has its own use for the background colour
		_tint = fore || (back && params.ink != kInkTypeBackgndTrans);

		_plain = params.ink == kInkTypeCopy || (params.ink == kInkTypeBackgndTrans && params.blend == 256);
		// Between images with the same palette most inks work on the indices.
		// Only Copy and Not Copy with colours, Not Copy, Blend and the
		// arithmetic inks look at the colours.
		_sameIndices = dst._depth == src._depth && dst._depth <= 8 && dst._clut == src._clut && !params.mask;
		if (params.ink == kInkTypeCopy)
			_sameIndices = _sameIndices && (!_tint || dst._depth == 1);
		else if (params.ink == kInkTypeBackgndTrans)
			_sameIndices = _sameIndices && params.blend == 256;
		else if (params.ink > kInkTypeNotGhost || params.ink == kInkTypeNotCopy)
			_sameIndices = false;
		if (_sameIndices) {
			_foreIndex = nearestIndex(params.foreColor);
			_backIndex = nearestIndex(params.backColor);
		}
		_deepMask = params.mask && params.mask->_depth > 8;
		// The alpha channel is copied like the colours into an image which uses its own
		_alphaBlend = src.useAlpha() && !dst.useAlpha();
		_average = !params.mask && params.ink != kInkTypeBackgndTrans;
	}

	// Copies the source pixels from sx, sy up to ex, ey to one pixel, as their average
	void copy(int dx, int dy, int sx, int sy, int ex, int ey) {
		if (!_dst.contains(dx, dy) || !_src.contains(sx, sy))
			return;

		byte levels[3] = { 0xff, 0xff, 0xff };
		if (_params.mask)
			maskLevels(*_params.mask, sx - _params.maskOffset.x, sy - _params.maskOffset.y, levels);

		LingoImage::Pixel p = _src.getPixel(sx, sy);
		if (_params.ink == kInkTypeBackgndTrans && !memcmp(p.c, _params.backColor.c, 3))
			return;
		const bool averaged = _average && (ex > sx + 1 || ey > sy + 1);
		if (averaged)
			p = average(sx, sy, MIN(ex, _src.width()), MIN(ey, _src.height()));

		if (_alphaBlend) {
			for (auto &level : levels)
				level = level * p.a / 0xff;
		}
		if (!levels[0] && !levels[1] && !levels[2])
			return;
		const bool opaque = levels[0] == 0xff && levels[1] == 0xff && levels[2] == 0xff;
		if (_sameIndices && !averaged) {
			const uint32 index = applyIndexInk(_src.getRaw(sx, sy), _dst.getRaw(dx, dy));
			_dst.setRaw(dx, dy, index & ((1 << _dst._depth) - 1));
			return;
		}

		LingoImage::Pixel old;
		if (!opaque || !_plain)
			old = _dst.getPixel(dx, dy);
		for (int i = 0; i < 3; i++)
			p.c[i] = blendChannel(applyInk(p.c[i], old.c[i], _params.foreColor.c[i], _params.backColor.c[i]), old.c[i], levels[i], _deepMask);
		if (!opaque)
			p.a = blendChannel(p.a, old.a, levels[1], _deepMask);
		_dst.setRaw(dx, dy, toRaw(p));
	}

private:
	// The inks on palette indices. White is 0 there, black has all bits set.
	uint32 applyIndexInk(uint32 s, uint32 d) const {
		const uint32 fore = _foreIndex, back = _backIndex;
		switch (_params.ink) {
		case kInkTypeTransparent:
			return (s & fore) | (~s & d);
		case kInkTypeReverse:
			return s ^ d;
		case kInkTypeGhost:
			// Once there is a background colour, this is the same as
			// Transparent in the original
			return isWhite(_params.backColor) ? ~s & d : (s & fore) | (~s & d);
		case kInkTypeNotTrans:
			return (~s & fore) | (s & d);
		case kInkTypeNotReverse:
			return ~s ^ d;
		case kInkTypeNotGhost:
			return (~s & back) | (s & d);
		case kInkTypeBackgndTrans:
			return _tint ? (s & fore) | (~s & back) : s;
		default:
			return _tint ? (s & fore) | (~s & back) : s;
		}
	}

	static bool isWhite(const LingoImage::Pixel &p) {
		return (p.c[0] & p.c[1] & p.c[2]) == 0xff;
	}

	// The colours take the place of black and white in the source
	byte applyInk(byte s, byte d, byte fore, byte back) const {
		const byte n = ~s;
		switch (_params.ink) {
		case kInkTypeTransparent:
			return (n & fore) | (s & d);
		case kInkTypeReverse:
			return d ^ n;
		case kInkTypeGhost:
			return (n | d) & (s | back);
		case kInkTypeNotCopy:
			return (n | fore) & (s | back);
		case kInkTypeNotTrans:
			return (n & d) | (s & fore);
		case kInkTypeNotReverse:
			return d ^ s;
		case kInkTypeNotGhost:
			return (n | back) & (s | d);
		case kInkTypeAddPin:
			return MIN(d + s, 0xff);
		case kInkTypeAdd:
			return d + s;
		case kInkTypeSubPin:
			return MAX(d - s, 0);
		case kInkTypeSub:
			return d - s;
		case kInkTypeLight:
			return MAX(d, s);
		case kInkTypeDark:
			return MIN(d, s);
		case kImageInkLighten:
		case kImageInkDarken: {
			const int factor = back == 0xff ? 0x100 : back;
			return MIN(((s * factor) >> 8) + fore + (_params.ink == kImageInkLighten ? 0x100 - factor : 0), 0xff);
		}
		default:
			break;
		}
		if (_tint)
			s = (n | back) & (s | fore);
		return _params.blend < 256 ? (s * _params.blend + d * (256 - _params.blend)) >> 8 : s;
	}

private:
	LingoImage::Pixel average(int sx, int sy, int ex, int ey) const {
		uint32 sum[4] = { 0, 0, 0, 0 };
		uint32 count = 0;
		// The other direction may be stretched
		ex = MAX(ex, sx + 1);
		ey = MAX(ey, sy + 1);
		for (int y = sy; y < ey; y++) {
			for (int x = sx; x < ex; x++) {
				const LingoImage::Pixel p = _src.getPixel(x, y);
				for (int i = 0; i < 3; i++)
					sum[i] += p.c[i];
				sum[3] += p.a;
				count++;
			}
		}
		LingoImage::Pixel result;
		for (int i = 0; i < 3; i++)
			result.c[i] = sum[i] / count;
		result.a = sum[3] / count;
		return result;
	}

	uint32 toRaw(const LingoImage::Pixel &p) {
		if (_dst._depth == 1)
			return (p.c[0] >> 3) + (p.c[1] >> 3) + (p.c[2] >> 3) < 0x2f ? 1 : 0;
		if (_dst._depth > 8)
			return _dst.toRaw(p);
		if (_inverseTable.empty())
			_dst.buildInverseTable(_inverseTable);
		// Rounded to 5 bits, but not behind a mask
		const int round = _params.mask ? 0 : 4;
		const int r = MIN(p.c[0] + round, 0xff) >> 3, g = MIN(p.c[1] + round, 0xff) >> 3, b = MIN(p.c[2] + round, 0xff) >> 3;
		return _inverseTable[(r << 10) | (g << 5) | b];
	}

	// White and black are the first and the last index here
	uint32 nearestIndex(const LingoImage::Pixel &p) const {
		if (isWhite(p))
			return 0;
		if (!p.c[0] && !p.c[1] && !p.c[2])
			return (1 << _dst._depth) - 1;
		return _dst.toRaw(p);
	}

	LingoImage &_dst;
	const LingoImage &_src;
	const CopyParams &_params;
	bool _tint;
	bool _plain;		// the old pixel doesn't matter
	bool _sameIndices;	// the ink works on palette indices
	bool _deepMask;
	uint32 _foreIndex = 0;
	uint32 _backIndex = 0;
	bool _alphaBlend;
	bool _average;
	Common::Array<byte> _inverseTable;
};

static void copyToRect(PixelCopier &copier, const LingoImage &dst, const Common::Rect &to, const Common::Rect &from) {
	const int64 dw = to.width(), dh = to.height(), sw = from.width(), sh = from.height();
	if (dw <= 0 || dh <= 0 || sw <= 0 || sh <= 0)
		return;
	for (int y = MAX<int>(0, -to.top); y < dh && to.top + y < dst.height(); y++) {
		const int sy = y * sh / dh, ey = (y + 1) * sh / dh;
		for (int x = MAX<int>(0, -to.left); x < dw && to.left + x < dst.width(); x++) {
			const int sx = x * sw / dw, ex = (x + 1) * sw / dw;
			copier.copy(to.left + x, to.top + y, from.left + sx, from.top + sy, from.left + ex, from.top + ey);
		}
	}
}

static void copyToQuad(PixelCopier &copier, const LingoImage &dst, const double (&quad)[4][2], const Common::Rect &from, bool fast) {
	QuadMapper mapper(quad, from, fast);
	while (mapper.nextRow() && mapper._y < dst.height()) {
		if (mapper._y < 0)
			continue;
		for (uint i = 0; i < mapper._source.size(); i++) {
			const int x = mapper._x + (int)i;
			const Common::Point &p = mapper._source[i];
			if (x >= 0 && x < dst.width())
				copier.copy(x, mapper._y, p.x, p.y, p.x + 1, p.y + 1);
		}
	}
}

// The white pixels connected to the edges are left out. If the image uses its
// alpha channel, pixels below the threshold count as white.
static Datum makeMatte(const LingoImage &image, int threshold) {
	Datum result = LingoImage::create(image.width(), image.height(), 8, CastMemberID(kClutGrayscale, -1));
	result.u.picture->_isMask = true;
	LingoImage matte(result);
	const int w = image.width(), h = image.height();
	const bool useAlpha = image.useAlpha();

	threshold &= 0xff;
	matte._picture->_surface.fillRect(Common::Rect(w, h), 0xff);
	Common::Array<Common::Point> seeds;
	auto visit = [&](int x, int y) {
		if (x < 0 || y < 0 || x >= w || y >= h || !matte.getRaw(x, y))
			return;
		const LingoImage::Pixel p = image.getPixel(x, y);
		if ((p.c[0] & p.c[1] & p.c[2]) != 0xff && (!useAlpha || p.a >= threshold))
			return;
		matte.setRaw(x, y, 0);
		seeds.push_back(Common::Point(x, y));
	};
	for (int x = 0; x < w; x++) {
		visit(x, 0);
		visit(x, h - 1);
	}
	for (int y = 0; y < h; y++) {
		visit(0, y);
		visit(w - 1, y);
	}
	while (!seeds.empty()) {
		const Common::Point p = seeds.back();
		seeds.pop_back();
		visit(p.x - 1, p.y);
		visit(p.x + 1, p.y);
		visit(p.x, p.y - 1);
		visit(p.x, p.y + 1);
	}
	return result;
}

///////////////////
// Builtins
///////////////////

static Common::Array<Datum> popArgs(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	return args;
}

static bool checkImage(const LingoImage &image, const Datum &d, const char *name) {
	if (image.isValid())
		return true;
	g_lingo->lingoError("%s: image expected, got %s", name, d.type2str());
	g_lingo->pushVoid();
	return false;
}

static bool wrongArgs(const char *name) {
	g_lingo->lingoError("%s: wrong arguments", name);
	g_lingo->pushVoid();
	return false;
}

static double coordinate(const Datum &d) {
	return d.type == FLOAT ? d.u.f : d.asInt();
}

static int roundedCoordinate(const Datum &d) {
	return (int)floor(CLIP<double>(coordinate(d), -0x7fff, 0x7fff) + 0.5);
}

static bool isNumber(const Datum &d) {
	return d.type == INT || d.type == FLOAT;
}

// Takes a position, given as a point or as two numbers, from the arguments
static bool takePoint(const Common::Array<Datum> &args, uint &next, Common::Point &pos) {
	if (next < args.size() && args[next].type == POINT) {
		const Common::Array<Datum> &v = args[next++].u.farr->arr;
		pos = Common::Point(roundedCoordinate(v[0]), roundedCoordinate(v[1]));
		return true;
	}
	if (next + 1 < args.size() && isNumber(args[next]) && isNumber(args[next + 1])) {
		pos = Common::Point(roundedCoordinate(args[next]), roundedCoordinate(args[next + 1]));
		next += 2;
		return true;
	}
	return false;
}

// Not every rect is a valid one: those become empty
static Common::Rect orderedRect(int left, int top, int right, int bottom) {
	return left <= right && top <= bottom ? Common::Rect(left, top, right, bottom) : Common::Rect();
}

static bool rectFromDatum(const Datum &d, Common::Rect &rect) {
	if ((d.type != RECT && d.type != ARRAY) || d.u.farr->arr.size() != 4)
		return false;
	int v[4];
	for (int i = 0; i < 4; i++)
		v[i] = roundedCoordinate(d.u.farr->arr[i]);
	rect = orderedRect(v[0], v[1], v[2], v[3]);
	return true;
}

// Takes an area, given as a rect, two points or four numbers, from the arguments
static bool takeCorners(const Common::Array<Datum> &args, uint &next, Common::Point &from, Common::Point &to) {
	if (next < args.size() && args[next].type == RECT) {
		const Common::Array<Datum> &v = args[next++].u.farr->arr;
		from = Common::Point(roundedCoordinate(v[0]), roundedCoordinate(v[1]));
		to = Common::Point(roundedCoordinate(v[2]), roundedCoordinate(v[3]));
		return true;
	}
	return takePoint(args, next, from) && takePoint(args, next, to);
}

static Datum listProperty(const Datum &list, const char *name) {
	for (auto &it : list.u.parr->arr) {
		if (it.p.asString().equalsIgnoreCase(name))
			return it.v;
	}
	return Datum();
}

// image(width, height, depth [, alphaDepth] [, palette]): VOID for a size or
// depth that doesn't exist
void LB::b_image(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	CastMemberID clut = defaultImagePalette();
	bool useAlpha = false;
	for (uint i = 3; i < args.size(); i++) {
		if (args[i].type == SYMBOL || args[i].isCastRef())
			clut = paletteFromDatum(args[i]);
		else if (args[i].type == INT)
			useAlpha = args[i].u.i != 0;
	}
	const int width = args[0].asInt(), height = args[1].asInt(), depth = args[2].asInt();
	if (width < 0 || height < 0 || (depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16 && depth != 24 && depth != 32)) {
		g_lingo->pushVoid();
		return;
	}
	Datum d = LingoImage::create(width, height, depth, clut);
	d.u.picture->_useAlpha = useAlpha && depth > 16;
	g_lingo->push(d);
}

// image.getPixel(x, y [, #integer]) or image.getPixel(point [, #integer]):
// a colour, a palette index up to 8 bits, or the raw value. 0 outside of the
// image.
void LB::b_getPixel(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	LingoImage image(args[0]);
	if (!checkImage(image, args[0], "getPixel"))
		return;
	uint next = 1;
	Common::Point pos;
	if (!takePoint(args, next, pos)) {
		wrongArgs("getPixel");
		return;
	}
	const bool asInteger = next < args.size() && args[next].type == SYMBOL && args[next].u.s->equalsIgnoreCase("integer");

	if (!image.contains(pos.x, pos.y)) {
		g_lingo->push(Datum(0));
	} else if (asInteger) {
		g_lingo->push(Datum((int)image.getRaw(pos.x, pos.y)));
	} else if (image._depth <= 8) {
		g_lingo->push(Datum(ColorRef((int)image.getRaw(pos.x, pos.y))));
	} else {
		const LingoImage::Pixel p = image.getPixel(pos.x, pos.y);
		// The low bits of a 16-bit colour are left at 0
		const byte bits = image._depth == 16 ? 0xf8 : 0xff;
		g_lingo->push(Datum(ColorRef(p.c[0] & bits, p.c[1] & bits, p.c[2] & bits)));
	}
}

// image.setPixel(x, y, color), or with a raw value: 0 outside of the image. A
// colour object keeps the alpha value.
void LB::b_setPixel(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	LingoImage image(args[0]);
	if (!checkImage(image, args[0], "setPixel"))
		return;
	uint next = 1;
	Common::Point pos;
	if (!takePoint(args, next, pos) || next >= args.size()) {
		wrongArgs("setPixel");
		return;
	}
	if (!image.contains(pos.x, pos.y)) {
		g_lingo->push(Datum(0));
		return;
	}
	image.setRaw(pos.x, pos.y, image.toRaw(args[next], image.getPixel(pos.x, pos.y).a));
	image.changed();
	g_lingo->push(Datum(1));
}

// Collects the pixels of a shape
class MaskPrimitives final : public Graphics::Primitives {
public:
	MaskPrimitives(int width, int height) : _width(width), _height(height), _mask(width * height, false) {}

	void drawPoint(int x, int y, uint32 color, void *data) override {
		if (x >= 0 && y >= 0 && x < _width && y < _height)
			_mask[y * _width + x] = color != 0;
	}
	bool isSet(int x, int y) const { return _mask[y * _width + x]; }

private:
	int _width, _height;
	Common::Array<bool> _mask;
};

enum ImageShape {
	kImageShapeRect,
	kImageShapeRoundRect,
	kImageShapeOval,
	kImageShapeLine
};

static ImageShape shapeFromDatum(const Datum &d, ImageShape shape) {
	if (d.type != SYMBOL)
		return shape;
	if (d.u.s->equalsIgnoreCase("rect"))
		return kImageShapeRect;
	if (d.u.s->equalsIgnoreCase("roundRect"))
		return kImageShapeRoundRect;
	if (d.u.s->equalsIgnoreCase("oval"))
		return kImageShapeOval;
	if (d.u.s->equalsIgnoreCase("line"))
		return kImageShapeLine;
	return shape;
}

static void fillGdiRect(MaskPrimitives &mask, const Common::Rect &rect, uint32 color) {
	for (int y = rect.top; y < rect.bottom; y++) {
		for (int x = rect.left; x < rect.right; x++)
			mask.drawPoint(x, y, color, nullptr);
	}
}

// Fills an ellipse, or a rect with the quarters of an ellipse as corners, the
// way GDI does. The original leaves this to Windows; the steps here are those
// of Wine's GDI, which it was measured with.
static void fillGdiEllipse(MaskPrimitives &mask, const Common::Rect &rect, int width, int height, uint32 color) {
	width = MIN<int>(width, rect.width());
	height = MIN<int>(height, rect.height());
	const int64 a = width - 1, b = height - 1;
	int64 dx = 4 * b * b * (1 - a), dy = 4 * a * a * (1 + b % 2);
	int64 err = dx + dy + a * a * (b % 2);
	int x = width - 1, y = height / 2;

	// How far the lower right quarter reaches in each row
	Common::Array<int> reach(height, -1);
	while (x >= width / 2) {
		const int64 e2 = 2 * err;
		if (y < height)
			reach[y] = MAX(reach[y], x);
		if (e2 >= dx) {
			x--;
			dx += 8 * b * b;
			err += dx;
		}
		if (e2 <= dy) {
			y++;
			dy += 8 * a * a;
			err += dy;
		}
	}

	for (int row = 0; row < rect.height(); row++) {
		const int fromEnd = MIN(row, rect.height() - 1 - row);
		const int inset = fromEnd < height / 2 ? width - 1 - reach[height - 1 - fromEnd] : 0;
		for (int column = inset; column < rect.width() - inset; column++)
			mask.drawPoint(rect.left + column, rect.top + row, color, nullptr);
	}
}

static void fillShape(MaskPrimitives &mask, ImageShape shape, const Common::Rect &rect, int radius, uint32 color) {
	if (rect.isEmpty())
		return;
	if (rect.width() == 1 || rect.height() == 1 || shape == kImageShapeRect || (shape == kImageShapeRoundRect && radius < 1))
		fillGdiRect(mask, rect, color);
	else if (shape == kImageShapeOval)
		fillGdiEllipse(mask, rect, rect.width(), rect.height(), color);
	else
		fillGdiEllipse(mask, rect, radius * 2, radius * 2, color);
}

static const int kImageRoundRectRadius = 12;

// Draws a shape: the border is what a shape smaller by the line size leaves
// uncovered
static void drawShape(LingoImage &image, ImageShape shape, const Common::Rect &rect, int lineSize, const uint32 *fill, const uint32 *border) {
	MaskPrimitives outer(image.width(), image.height()), inner(image.width(), image.height());
	fillShape(outer, shape, rect, kImageRoundRectRadius, 1);
	lineSize = CLIP(lineSize, 0, 0x7fff);
	if (rect.width() > lineSize * 2 && rect.height() > lineSize * 2)
		fillShape(inner, shape, Common::Rect(rect.left + lineSize, rect.top + lineSize, rect.right - lineSize, rect.bottom - lineSize), kImageRoundRectRadius - lineSize, 1);

	Common::Rect area(rect);
	area.clip(Common::Rect(image.width(), image.height()));
	for (int y = area.top; y < area.bottom; y++) {
		for (int x = area.left; x < area.right; x++) {
			if (!outer.isSet(x, y))
				continue;
			const uint32 *color = inner.isSet(x, y) ? fill : border;
			if (color)
				image.setRaw(x, y, *color);
		}
	}
}

// The end of a line is the last pixel within the area. Lines thicker than a
// pixel have round ends inside of it.
static void drawImageLine(LingoImage &image, Common::Point from, Common::Point to, int lineSize, uint32 color) {
	if (lineSize < 1)
		return;
	if (from.y > to.y)
		SWAP(from, to);
	if (from.y == to.y && from.x != to.x)
		to.y = MIN(to.y + lineSize, 0x7fff);
	else if (from.x == to.x && from.y != to.y)
		to.x = MIN(to.x + lineSize, 0x7fff);

	const int before = lineSize / 2, after = lineSize - before;
	int x1 = from.x, y1 = from.y + before, x2 = to.x, y2 = to.y - after;
	if (x1 <= x2) {
		x1 += before;
		x2 -= after;
	} else {
		x1 -= after;
		x2 += before;
	}

	if (lineSize == 1) {
		const int dx = ABS(x2 - x1), dy = ABS(y2 - y1);
		const int sx = x2 < x1 ? -1 : 1, sy = y2 < y1 ? -1 : 1;
		const int steps = MAX(dx, dy);
		for (int i = 0; i <= steps; i++) {
			// Halves go to the side of the first point
			const int x = x1 + sx * (steps ? (2 * i * dx + steps - 1) / (2 * steps) : 0);
			const int y = y1 + sy * (steps ? (2 * i * dy + steps - 1) / (2 * steps) : 0);
			if (image.contains(x, y))
				image.setRaw(x, y, color);
		}
		return;
	}

	// A thick pen of GDI, again with the steps of Wine: a bar with a circle
	// at each end
	MaskPrimitives mask(image.width(), image.height());
	const int half = lineSize / 2, otherHalf = (lineSize + 1) / 2;
	const int dx = x2 - x1, dy = y2 - y1;
	if (dx == 0 || dy == 0) {
		const Common::Point p1(MIN(x1, x2), MIN(y1, y2)), p2(MAX(x1, x2), MAX(y1, y2));
		fillGdiRect(mask, dx == 0 ? Common::Rect(p1.x - half, p1.y, p1.x + otherHalf, p2.y) : Common::Rect(p1.x, p1.y - half, p2.x, p1.y + otherHalf), 1);
	} else {
		const double length = sqrt((double)dx * dx + (double)dy * dy);
		const int wx = (int)ceil(lineSize * ABS(dy) / length), wy = (int)ceil(lineSize * ABS(dx) / length);
		const int nx = wx / 2, fx = (wx + 1) / 2, ny = wy / 2, fy = (wy + 1) / 2;
		int px[4], py[4];
		if ((dx > 0) == (dy > 0)) {
			px[0] = x1 - nx; py[0] = y1 + ny;
			px[1] = x1 + fx; py[1] = y1 - fy;
			px[2] = x2 + fx; py[2] = y2 - fy;
			px[3] = x2 - nx; py[3] = y2 + ny;
		} else {
			px[0] = x1 + fx; py[0] = y1 + fy;
			px[1] = x1 - nx; py[1] = y1 - ny;
			px[2] = x2 - nx; py[2] = y2 - ny;
			px[3] = x2 + fx; py[3] = y2 + fy;
		}
		for (int y = 0; y < image.height(); y++) {
			double left = 0, right = 0;
			bool crossed = false;
			for (int i = 0; i < 4; i++) {
				const int j = (i + 1) & 3;
				if ((py[i] <= y) == (py[j] <= y))
					continue;
				const double x = px[i] + (double)(px[j] - px[i]) * (y - py[i]) / (py[j] - py[i]);
				left = crossed ? MIN(left, x) : x;
				right = crossed ? MAX(right, x) : x;
				crossed = true;
			}
			if (crossed) {
				for (int x = (int)ceil(left); x < (int)ceil(right); x++)
					mask.drawPoint(x, y, 1, nullptr);
			}
		}
	}
	fillGdiEllipse(mask, Common::Rect(x1 - half, y1 - half, x1 + otherHalf, y1 + otherHalf), lineSize, lineSize, 1);
	fillGdiEllipse(mask, Common::Rect(x2 - half, y2 - half, x2 + otherHalf, y2 + otherHalf), lineSize, lineSize, 1);

	for (int y = 0; y < image.height(); y++) {
		for (int x = 0; x < image.width(); x++) {
			if (mask.isSet(x, y))
				image.setRaw(x, y, color);
		}
	}
}

struct ShapeParams {
	Datum color = Datum(ColorRef(0xff, 0xff, 0xff));
	Datum backColor = Datum(ColorRef(0xff, 0xff, 0xff));
	int lineSize;
	ImageShape shape;
};

// [color] [, [#color: c, #bgColor: c, #lineSize: n, #shapeType: s]]. Only a
// colour object counts as a colour.
static void takeShapeParams(const Common::Array<Datum> &args, uint next, ShapeParams &params) {
	if (next < args.size() && args[next].type == COLORREF)
		params.color = args[next++];
	if (next >= args.size() || args[next].type != PARRAY)
		return;
	const Datum color = listProperty(args[next], "color"), backColor = listProperty(args[next], "bgColor");
	if (color.type == COLORREF)
		params.color = color;
	if (backColor.type == COLORREF)
		params.backColor = backColor;
	const Datum lineSize = listProperty(args[next], "lineSize");
	if (isNumber(lineSize))
		params.lineSize = roundedCoordinate(lineSize);
	params.shape = shapeFromDatum(listProperty(args[next], "shapeType"), params.shape);
}

// image.fill(area [, color] [, properties]): 0 if the area is outside of the
// image. With one point only this is floodFill.
void LB::b_fillImage(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	LingoImage image(args[0]);
	if (!checkImage(image, args[0], "fill"))
		return;
	if (args.size() > 2 && args[1].type == POINT && args[2].type != POINT) {
		for (auto &arg : args)
			g_lingo->push(arg);
		b_floodFill(nargs);
		return;
	}
	uint next = 1;
	Common::Point from, to;
	if (!takeCorners(args, next, from, to)) {
		wrongArgs("fill");
		return;
	}
	ShapeParams params;
	params.lineSize = 0;
	params.shape = kImageShapeRect;
	takeShapeParams(args, next, params);

	// The border of a rect goes around the part inside of the image. Below 8
	// bits a rect has none.
	Common::Rect rect = orderedRect(from.x, from.y, to.x, to.y);
	if (params.shape == kImageShapeRect) {
		rect.clip(Common::Rect(image.width(), image.height()));
		if (rect.isEmpty()) {
			g_lingo->push(Datum(0));
			return;
		}
		if (image._depth < 8)
			params.lineSize = 0;
	}

	const uint32 fill = image.toRaw(params.color, 0xff), border = image.toRaw(params.backColor, 0xff);
	if (params.shape == kImageShapeRect && params.lineSize < 1) {
		for (int y = rect.top; y < rect.bottom; y++) {
			for (int x = rect.left; x < rect.right; x++)
				image.setRaw(x, y, fill);
		}
	} else {
		drawShape(image, params.shape, rect, params.lineSize, &fill, &border);
	}
	image.changed();
	g_lingo->push(Datum(1));
}

// image.draw(area [, color] [, properties]): a line from corner to corner, or
// the outline of another shape
void LB::b_drawImage(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	LingoImage image(args[0]);
	if (!checkImage(image, args[0], "draw"))
		return;
	uint next = 1;
	Common::Point from, to;
	if (!takeCorners(args, next, from, to)) {
		wrongArgs("draw");
		return;
	}
	ShapeParams params;
	params.lineSize = 1;
	params.shape = kImageShapeLine;
	takeShapeParams(args, next, params);

	const uint32 color = image.toRaw(params.color, 0xff);
	if (params.shape == kImageShapeLine)
		drawImageLine(image, from, to, params.lineSize, color);
	else
		drawShape(image, params.shape, orderedRect(from.x, from.y, to.x, to.y), params.lineSize, nullptr, &color);
	image.changed();
	g_lingo->push(Datum(1));
}

// image.floodFill(point, color), or with two numbers for the point. A colour
// object clears the alpha channel of the area, which Lingo relies on when it
// looks for rgb(255, 0, 255) as 16711935 afterwards.
//
// This is the seed fill from Graphics Gems, without the second of its two
// first segments. The first pixel thus keeps its colour, but not its alpha
// value, when the fill doesn't come back to it from the row below.
void LB::b_floodFill(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	LingoImage image(args[0]);
	if (!checkImage(image, args[0], "floodFill"))
		return;
	uint next = 1;
	Common::Point pos;
	if (!takePoint(args, next, pos) || next >= args.size()) {
		wrongArgs("floodFill");
		return;
	}
	if (image.contains(pos.x, pos.y)) {
		struct Segment {
			int y, x1, x2, dy;
		};
		const int w = image.width(), h = image.height();
		const uint32 colorMask = image._depth == 32 ? 0xffffff : 0xffffffff;
		const uint32 oldColor = image.getRaw(pos.x, pos.y) & colorMask;
		const uint32 raw = image.toRaw(args[next], 0);
		Common::Array<Segment> segments;
		auto push = [&](int y, int x1, int x2, int dy) {
			if (y + dy >= 0 && y + dy < h)
				segments.push_back({ y, x1, x2, dy });
		};
		auto matches = [&](int x, int y) {
			const uint32 pixel = image.getRaw(x, y) & colorMask;
			return pixel == oldColor && pixel != (raw & colorMask);
		};

		image.setRaw(pos.x, pos.y, oldColor);
		push(pos.y, pos.x, pos.x, 1);
		while (!segments.empty()) {
			const Segment s = segments.back();
			segments.pop_back();
			const int y = s.y + s.dy;
			int x = s.x1, left = s.x1;
			for (; x >= 0 && matches(x, y); x--)
				image.setRaw(x, y, raw);
			bool inside = x < s.x1;
			if (inside) {
				left = x + 1;
				if (left < s.x1)
					push(y, left, s.x1 - 1, -s.dy);
				x = s.x1 + 1;
			}
			do {
				if (inside) {
					for (; x < w && matches(x, y); x++)
						image.setRaw(x, y, raw);
					push(y, left, x - 1, s.dy);
					if (x > s.x2 + 1)
						push(y, s.x2 + 1, x - 1, -s.dy);
				}
				for (x++; x <= s.x2 && !matches(x, y); x++)
					;
				left = x;
				inside = true;
			} while (x <= s.x2);
		}
		image.changed();
	}
	g_lingo->push(Datum(1));
}

static void colorToPixel(const Datum &d, LingoImage::Pixel &pixel) {
	if (d.type == COLORREF)
		d.u.color->getRGB(pixel.c[0], pixel.c[1], pixel.c[2]);
	else if (d.type == INT)
		ColorRef(d.u.i & 0xff).getRGB(pixel.c[0], pixel.c[1], pixel.c[2]);
}

// image.copyPixels(source, destRect or destQuad, sourceRect [, properties])
void LB::b_copyPixels(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	LingoImage dst(args[0]);
	if (!checkImage(dst, args[0], "copyPixels"))
		return;
	Datum source = args[1];
	if (!checkImage(LingoImage(source), source, "copyPixels"))
		return;
	if (LingoImage(source)._picture == dst._picture)
		source = LingoImage(source).duplicate();
	LingoImage src(source);

	Common::Rect from;
	if (!rectFromDatum(args[3], from)) {
		wrongArgs("copyPixels");
		return;
	}

	CopyParams params;
	params.backColor.c[0] = params.backColor.c[1] = params.backColor.c[2] = 0xff;
	Datum maskDatum;
	bool fastQuads = false;
	// Anything but a property list is ignored here
	if (args.size() > 4 && args[4].type == PARRAY) {
		for (auto &it : args[4].u.parr->arr) {
			const Common::String name = it.p.asString();
			if (name.equalsIgnoreCase("maskImage")) {
				maskDatum = it.v;
			} else if (name.equalsIgnoreCase("maskOffset")) {
				if (it.v.type == POINT)
					params.maskOffset = it.v.asPoint();
			} else if (name.equalsIgnoreCase("blend")) {
				if (it.v.type == INT)
					params.blend = (CLIP(it.v.u.i, 0, 100) * 256 + 50) / 100;
			} else if (name.equalsIgnoreCase("blendLevel")) {
				if (it.v.type == INT)
					params.blend = (CLIP(it.v.u.i, 0, 255) * 256 + 128) / 255;
			} else if (name.equalsIgnoreCase("ink")) {
				params.ink = inkFromDatum(it.v);
			} else if (name.equalsIgnoreCase("color")) {
				colorToPixel(it.v, params.foreColor);
			} else if (name.equalsIgnoreCase("bgColor")) {
				colorToPixel(it.v, params.backColor);
			} else if (name.equalsIgnoreCase("useFastQuads")) {
				fastQuads = it.v.asInt() != 0;
			} else if (!name.equalsIgnoreCase("dither")) {
				warning("LB::b_copyPixels(): unhandled property #%s", name.c_str());
			}
		}
	}
	// A blend level replaces the other inks
	if (params.ink == kInkTypeBlend && params.blend == 256)
		params.ink = kInkTypeCopy;
	else if (params.blend < 256 && params.ink != kInkTypeBackgndTrans)
		params.ink = kInkTypeBlend;

	if (maskDatum.type == PICTUREREF && LingoImage(maskDatum)._picture == dst._picture)
		maskDatum = LingoImage(maskDatum).duplicate();
	LingoImage mask(maskDatum);
	if (mask.isValid())
		params.mask = &mask;

	// Only what is inside of the source and the mask is copied
	Common::Rect inside(from);
	if (!from.isEmpty()) {
		inside.clip(Common::Rect(src.width(), src.height()));
		if (params.mask && !inside.isEmpty()) {
			Common::Rect maskRect(mask.width(), mask.height());
			maskRect.translate(params.maskOffset.x, params.maskOffset.y);
			inside.clip(maskRect);
		}
	}

	PixelCopier copier(dst, src, params);
	Common::Rect to;
	const Datum &target = args[2];
	if (target.type == ARRAY && target.u.farr->arr.size() == 4 && target.u.farr->arr[0].type == POINT) {
		double quad[4][2];
		for (int i = 0; i < 4; i++) {
			const Datum &corner = target.u.farr->arr[i];
			if (corner.type != POINT) {
				wrongArgs("copyPixels");
				return;
			}
			quad[i][0] = coordinate(corner.u.farr->arr[0]);
			quad[i][1] = coordinate(corner.u.farr->arr[1]);
		}
		if (!inside.isEmpty() && params.blend > 0) {
			if (inside != from) {
				// The part of the quad that is left
				double part[4][2];
				for (int i = 0; i < 4; i++) {
					const double u = ((i == 1 || i == 2 ? inside.right : inside.left) - from.left) / (double)from.width();
					const double v = ((i >= 2 ? inside.bottom : inside.top) - from.top) / (double)from.height();
					for (int j = 0; j < 2; j++)
						part[i][j] = (int)((1 - v) * ((1 - u) * quad[0][j] + u * quad[1][j]) + v * ((1 - u) * quad[3][j] + u * quad[2][j]) + 0.5);
				}
				memcpy(quad, part, sizeof(quad));
			}
			copyToQuad(copier, dst, quad, inside, fastQuads);
		}
	} else if (rectFromDatum(target, to)) {
		if (!inside.isEmpty() && !to.isEmpty() && params.blend > 0) {
			const int dw = to.width(), dh = to.height(), sw = from.width(), sh = from.height();
			const int left = to.left + (inside.left - from.left) * dw / sw, right = to.right - (from.right - inside.right) * dw / sw;
			const int top = to.top + (inside.top - from.top) * dh / sh, bottom = to.bottom - (from.bottom - inside.bottom) * dh / sh;
			copyToRect(copier, dst, orderedRect(left, top, right, bottom), inside);
		}
	} else {
		wrongArgs("copyPixels");
		return;
	}
	dst.changed();
	g_lingo->push(Datum(1));
}

static Datum croppedImage(const LingoImage &image, const Common::Rect &rect) {
	Datum d = LingoImage::create(rect.width(), rect.height(), image._depth, image._clut);
	d.u.picture->_useAlpha = image.useAlpha();
	LingoImage result(d);
	for (int y = 0; y < rect.height(); y++) {
		for (int x = 0; x < rect.width(); x++)
			result.setRaw(x, y, image.getRaw(rect.left + x, rect.top + y));
	}
	return d;
}

// image.crop(area): a new image, limited to what is inside of the old one
void LB::b_cropImage(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	LingoImage image(args[0]);
	if (!checkImage(image, args[0], "crop"))
		return;
	uint next = 1;
	Common::Point from, to;
	Common::Rect rect;
	if (takeCorners(args, next, from, to)) {
		rect = orderedRect(from.x, from.y, to.x, to.y);
	} else if (!rectFromDatum(args[1], rect)) {
		wrongArgs("crop");
		return;
	}
	rect.clip(Common::Rect(image.width(), image.height()));
	g_lingo->push(croppedImage(image, rect));
}

// A new image without the white borders
void LB::b_trimWhiteSpace(int nargs) {
	Datum d = g_lingo->pop();
	LingoImage image(d);
	if (!checkImage(image, d, "trimWhiteSpace"))
		return;
	const uint32 white = image._depth <= 8 ? 0 : image._depth == 16 ? 0x7fff : 0xffffff;
	Common::Rect bounds;
	for (int y = 0; y < image.height(); y++) {
		for (int x = 0; x < image.width(); x++) {
			if ((image.getRaw(x, y) & 0xffffff) == white)
				continue;
			const Common::Rect pixel(x, y, x + 1, y + 1);
			if (bounds.isEmpty())
				bounds = pixel;
			else
				bounds.extend(pixel);
		}
	}
	g_lingo->push(croppedImage(image, bounds));
}

void LB::b_createMask(int nargs) {
	Datum d = g_lingo->pop();
	LingoImage image(d);
	if (!checkImage(image, d, "createMask"))
		return;
	if (image._depth == 16) {
		g_lingo->push(Datum(0));
		return;
	}
	Datum mask = image.duplicate();
	mask.u.picture->_isMask = true;
	g_lingo->push(mask);
}

void LB::b_createMatte(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	LingoImage image(args[0]);
	if (!checkImage(image, args[0], "createMatte"))
		return;
	g_lingo->push(makeMatte(image, args.size() > 1 ? args[1].asInt() : 1));
}

// The alpha channel as an 8-bit grayscale image, with 255 for opaque
void LB::b_extractAlpha(int nargs) {
	Datum d = g_lingo->pop();
	LingoImage image(d);
	if (!checkImage(image, d, "extractAlpha"))
		return;
	if (image._depth != 32) {
		g_lingo->push(Datum(0));
		return;
	}
	Datum alpha = LingoImage::create(image.width(), image.height(), 8, CastMemberID(kClutGrayscale, -1));
	LingoImage result(alpha);
	for (int y = 0; y < image.height(); y++) {
		for (int x = 0; x < image.width(); x++)
			result.setRaw(x, y, image.getRaw(x, y) >> 24);
	}
	g_lingo->push(alpha);
}

// image.setAlpha(8-bit image of the same size, or level)
void LB::b_setAlpha(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	LingoImage image(args[0]);
	if (!checkImage(image, args[0], "setAlpha"))
		return;
	LingoImage alpha(args[1]);
	const bool isLevel = args[1].type == INT;
	if (isLevel && image._depth != 32) {
		// Nothing to change, but no failure either
		g_lingo->push(Datum(1));
		return;
	}
	if (!isLevel && (image._depth != 32 || !alpha.isValid() || alpha._depth != 8 ||
			alpha.width() != image.width() || alpha.height() != image.height())) {
		g_lingo->push(Datum(0));
		return;
	}
	for (int y = 0; y < image.height(); y++) {
		for (int x = 0; x < image.width(); x++) {
			const uint32 level = isLevel ? (uint32)args[1].u.i & 0xff : alpha.getRaw(x, y);
			image.setRaw(x, y, (image.getRaw(x, y) & 0xffffff) | (level << 24));
		}
	}
	image.changed();
	g_lingo->push(Datum(1));
}

} // End of namespace Director
