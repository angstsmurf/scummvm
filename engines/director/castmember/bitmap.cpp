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

#include "common/config-manager.h"
#include "common/stream.h"
#include "common/macresman.h"
#include "graphics/surface.h"
#include "graphics/macgui/macwidget.h"
#include "image/bmp.h"
#include "image/jpeg.h"
#include "image/pict.h"
#include "image/png.h"
#include "video/qt_data.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/images.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-image.h"
#include "director/types.h"
#include "director/window.h"
#include "director/castmember/bitmap.h"
#include "director/lingo/lingo-the.h"

namespace Director {

BitmapCastMember::BitmapCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint32 castTag, uint16 version, uint8 flags1)
		: CastMember(cast, castId, stream) {
	_type = kCastBitmap;
	_picture = new Picture();
	_ditheredImg = nullptr;
	_matte = nullptr;
	_noMatte = false;
	_bytes = 0;
	_pitch = 0;
	_flags2 = 0;
	_regX = _regY = 0;
	_clut = CastMemberID(0, 0);
	_ditheredTargetClut = CastMemberID(0, 0);
	_bitsPerPixel = 0;
	_external = false;
	_editVersion = 0;
	_updateFlags = 0;
	_version = version;

	if (debugChannelSet(5, kDebugLoading)) {
		stream.hexdump(stream.size());
	}

	if (version < kFileVer400) {
		_flags1 = flags1;	// region: 0 - auto, 1 - matte, 2 - disabled

		_updateFlags |= (_flags1 & kFlagCenterRegPointD4) ? kFlagCenterRegPoint : 0;
		_updateFlags |= (_flags1 & kFlagMatteD4) ? kFlagMatte : 0;

		_bytes = stream.readUint16();
		// A little context about how bitmap bounding boxes are stored.
		// In the Director editor, images can be edited on a big scrolling canvas with
		// the image in the middle. _initialRect describes the location on that virtual
		// canvas, with the top-left being the start position of the image.
		// _regX and _regY is the registration offset, in canvas space.
		// This means if a bitmap cast member is placed at (64, 64) on the score, the
		// registration offset of the image is placed at (64, 64).
		// By default the registration offset is the dead centre of the image.
		// _boundingRect I think is used internally by the editor and not elsewhere.
		_initialRect = Movie::readRect(stream);
		_boundingRect = Movie::readRect(stream);
		_regY = stream.readSint16();
		_regX = stream.readSint16();

		if (_bytes & 0x8000) {
			_bitsPerPixel = stream.readUint16();
			int clutId = stream.readSint16();

			if (clutId <= 0) // builtin palette
				_clut = CastMemberID(clutId - 1, -1);
			else
				_clut = CastMemberID(clutId, DEFAULT_CAST_LIB);
		} else {
			_bitsPerPixel = 1;
			_clut = CastMemberID(kClutSystemMac, -1);
		}

		// Rows are padded to a 16-bit boundary
		_pitch = ((_initialRect.width() * _bitsPerPixel + 15) / 16) * 2;

	} else if (version >= kFileVer400 && version < kFileVer600) {
		_flags1 = flags1;

		_updateFlags |= (_flags1 & kFlagCenterRegPointD4) ? kFlagCenterRegPoint : 0;
		_updateFlags |= (_flags1 & kFlagMatteD4) ? kFlagMatte : 0;

		_pitch = stream.readUint16();
		_pitch &= 0x0fff;

		_initialRect = Movie::readRect(stream);
		_boundingRect = Movie::readRect(stream);
		_regY = stream.readUint16();
		_regX = stream.readUint16();

		_bitsPerPixel = 0;

		if (stream.pos() < stream.size()) {
			// castSize is > 22 bytes
			stream.readByte();
			_bitsPerPixel = stream.readByte();
			int clutCastLib = -1;
			if (version >= kFileVer500) {
				clutCastLib = stream.readSint16();
			}
			int clutId = stream.readSint16();

			if (clutId <= 0) // builtin palette
				_clut = CastMemberID(clutId - 1, -1);
			else if (clutId > 0) {
				if (clutCastLib == -1) {
					clutCastLib = _cast->_castLibID;
				}
				_clut = CastMemberID(clutId, clutCastLib);
			}
			if (stream.pos() < stream.size()) {
				// castSize > 26 bytes on D4, > 28 bytes on D5
				stream.readUint16();
				/* uint16 unk1 = */ stream.readUint16();
				stream.readUint16();

				stream.readUint32();
				stream.readUint32();

				_flags2 = stream.readUint16();
			}
		}

		if (_bitsPerPixel == 0)
			_bitsPerPixel = 1;

		int tail = stream.size() - stream.pos();
		if (tail > 0) {
			warning("BUILDBOT: BitmapCastMember: %d bytes left", tail);
			if (debugChannelSet(2, kDebugLoading)) {
				byte buf[256];
				tail = MIN(256, tail);
				stream.read(buf, tail);
				debug("BitmapCastMember: tail");
				Common::hexdump(buf, tail);
			}
		}
	} else if (version >= kFileVer600 && version < kFileVer1200) {
		_flags1 = flags1;
		_pitch = stream.readUint16();

		_initialRect = Movie::readRect(stream);

		if (version >= kFileVer700) {
			_alphaThreshold = stream.readByte();
			stream.readByte(); // padding
		} else {
			stream.readUint16(); // padding
		}

		_editVersion = stream.readUint16();

		_scrollPoint.y = stream.readSint16();
		_scrollPoint.x = stream.readSint16();

		_regY = stream.readUint16();
		_regX = stream.readUint16();

		// A 1-bit bitmap that Director 6 converted from a Director 4 movie
		// ends here, after 22 bytes
		_updateFlags = stream.pos() < stream.size() ? stream.readByte() : 0;

		// 22 bytes
		// This is color image flag
		if (_pitch & 0x8000) {
			_pitch &= 0x3fff;

			_bitsPerPixel = stream.readByte();

			int clutCastLib = -1;
			if (version >= kFileVer500) {
				clutCastLib = stream.readSint16();
			}
			int clutId = stream.readSint16();

			if (clutId <= 0) // builtin palette
				_clut = CastMemberID(clutId - 1, -1);
			else if (clutId > 0) {
				if (clutCastLib == -1) {
					clutCastLib = _cast->_castLibID;
				}
				_clut = CastMemberID(clutId, clutCastLib);
			}
		} else {
			_bitsPerPixel = 1;
		}

		int tail = stream.size() - stream.pos();
		if (tail > 0) {
			warning("BUILDBOT: BitmapCastMember: %d bytes left", tail);
			if (debugChannelSet(2, kDebugLoading)) {
				byte buf[256];
				tail = MIN(256, tail);
				stream.read(buf, tail);
				debug("BitmapCastMember: tail");
				Common::hexdump(buf, tail);
			}
		}
	} else {
		warning("STUB: BitmapCastMember::BitmapCastMember(): Bitmaps not yet supported for version v%d (%d)", humanVersion(version), version);
	}

	debugC(3, kDebugLoading, "  BitmapCastMember: %s", formatInfo().c_str());

	_tag = castTag;
}

// An empty bitmap, as made by new(#bitmap)
BitmapCastMember::BitmapCastMember(Cast *cast, uint16 castId)
	: CastMember(cast, castId) {
	_type = kCastBitmap;
	_picture = new Picture();
	_ditheredImg = nullptr;
	_matte = nullptr;
	_noMatte = false;
	_bytes = 0;
	_pitch = 0;
	_flags1 = 0;
	_flags2 = 0;
	_tag = 0;
	_regX = _regY = 0;
	_clut = CastMemberID(0, 0);
	_ditheredTargetClut = CastMemberID(0, 0);
	_bitsPerPixel = 0;
	_external = false;
	_editVersion = 0;
	_updateFlags = 0;
	_loaded = true;
	_version = g_director->getVersion();
	// A member made by new(#bitmap) in Director 8.5 is saved with these
	// flags and reports alphaThreshold 1
	if (cast->_version >= kFileVer600) {
		_updateFlags = kFlagCenterRegPoint | kFlagNoAutoCrop;
		if (cast->_version >= kFileVer700)
			_alphaThreshold = 1;
	}
}

// A picture member (type 5): a PICT, drawn from its top left corner
BitmapCastMember *BitmapCastMember::createPictureMember(Cast *cast, uint16 castId, Common::SeekableReadStream *pict) {
	BitmapCastMember *member = new BitmapCastMember(cast, castId);
	member->_isPict = true;
	member->_external = true;	// remap the palette
	member->_loaded = false;
	if (pict && pict->size() > 10) {
		pict->seek(2);
		int top = pict->readSint16BE();
		int left = pict->readSint16BE();
		int bottom = pict->readSint16BE();
		int right = pict->readSint16BE();
		if (bottom > top && right > left)
			member->_initialRect = Common::Rect(right - left, bottom - top);
		pict->seek(0);
	}
	return member;
}

BitmapCastMember::BitmapCastMember(Cast *cast, uint16 castId, Image::ImageDecoder *img, uint8 flags1)
	: CastMember(cast, castId) {
	_type = kCastBitmap;
	_matte = nullptr;
	_noMatte = false;
	_bytes = 0;
	if (img != nullptr) {
		_picture = new Picture(*img);
	}
	_ditheredImg = nullptr;
	_clut = CastMemberID(0, 0);
	_ditheredTargetClut = CastMemberID(0, 0);
	_initialRect = Common::Rect(0, 0, img->getSurface()->w, img->getSurface()->h);
	_pitch = img->getSurface()->pitch;
	_bitsPerPixel = img->getSurface()->format.bytesPerPixel * 8;
	_regY = img->getSurface()->h / 2;
	_regX = img->getSurface()->w / 2;
	_flags1 = flags1;
	_flags2 = 0;
	_tag = 0;
	_external = false;
	_editVersion = 0;
	_updateFlags = 0;
	// The picture is already decoded (importFileInto)
	_loaded = (_picture != nullptr);

	_version = g_director->getVersion();
}

BitmapCastMember::BitmapCastMember(Cast *cast, uint16 castId, BitmapCastMember &source)
	: CastMember(cast, castId) {
	_type = kCastBitmap;
	// force a load so we can copy the cast resource information
	source.load();
	_loaded = true;

	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	if (cast == source._cast)
		_children = source._children;

	_picture = source._picture ? new Picture(*source._picture) : nullptr;
	_ditheredImg = nullptr;
	_matte = nullptr;

	_pitch = source._pitch;
	_regX = source._regX;
	_regY = source._regY;
	_flags2 = source._regY;
	_bytes = source._bytes;
	_clut = source._clut;
	_ditheredTargetClut = source._ditheredTargetClut;
	_editVersion = source._editVersion;
	_updateFlags = source._updateFlags;
	_scrollPoint = source._scrollPoint;

	_bitsPerPixel = source._bitsPerPixel;

	_tag = source._tag;
	_matte = nullptr;
	_noMatte = false;
	_external = source._external;
	_relinked = source._relinked;

	_version = source._version;

	warning("BitmapCastMember(): Duplicating source %d to target %d! This is unlikely to work properly, as the resource loader is based on the cast ID", source._castId, castId);
}

BitmapCastMember::~BitmapCastMember() {
	freeAlphaScaled();
	delete _picture;

	if (_ditheredImg) {
		_ditheredImg->free();
		delete _ditheredImg;
		_ditheredImg = nullptr;
	}

	freeMatte();
}

void BitmapCastMember::freeMatte() {
	if (_matte) {
		_matte->free();
		delete _matte;
		_matte = nullptr;
	}
	_noMatte = false;
}

void BitmapCastMember::freeAlpha() {
	if (_picture)
		_picture->freeAlpha();
	freeAlphaScaled();
}

void BitmapCastMember::freeAlphaScaled() {
	if (_alphaScaled) {
		_alphaScaled->free();
		delete _alphaScaled;
		_alphaScaled = nullptr;
	}
}

const Graphics::Surface *BitmapCastMember::getAlphaMask(const Common::Rect &bbox) {
	if (!hasAlpha() || bbox.isEmpty())
		return nullptr;
	const Graphics::Surface *alpha = _picture->_alpha;
	if (alpha->w == bbox.width() && alpha->h == bbox.height())
		return alpha;
	if (!_alphaScaled || _alphaScaled->w != bbox.width() || _alphaScaled->h != bbox.height()) {
		if (_alphaScaled) {
			_alphaScaled->free();
			delete _alphaScaled;
		}
		// Nearest-neighbour, like copyStretchImg does for the image
		_alphaScaled = scaleDirector(*alpha, bbox.width(), bbox.height());
	}
	return _alphaScaled;
}

// How a sprite with this ink shrinks the picture (T_STRC01, T_STRC02)
StretchMode BitmapCastMember::getStretchMode(InkType ink) const {
	const bool keyInk = ink == kInkTypeMatte || ink == kInkTypeBackgndTrans;
	if (g_director->getVersion() >= 700) {
		if (keyInk)
			return _bitsPerPixel > 8 ? kStretchNearest : kStretchHighest;
		return _bitsPerPixel == 1 ? kStretchHighestAverage : kStretchAverage;
	}

	// The Mac players before D7 are not checked
	if (g_director->getPlatform() != Common::kPlatformWindows)
		return kStretchNearest;

	// Without any change of the colors, there is no way through RGB (D6 0x4cdac3)
	const bool sameColors = g_director->_wm->_pixelformat.bytesPerPixel == 1 && _bitsPerPixel == 8 && !_ditheredImg;
	const bool convertInk = ink == kInkTypeNotCopy || (ink >= kInkTypeBlend && ink != kInkTypeBackgndTrans);
	return sameColors && !convertInk ? kStretchHighest : kStretchAverageColumns;
}

Graphics::MacWidget *BitmapCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (!_picture) {
		warning("BitmapCastMember::createWidget: No picture");
		return nullptr;
	}

	// skip creating widget when the bbox is not available, maybe we should create it using initialRect
	if (!bbox.width() || !bbox.height())
		return nullptr;

	// Check if we need to dither the image
	const Graphics::PixelFormat &dstFmt = g_director->_wm->_pixelformat;
	const Graphics::PixelFormat &srcFmt = _picture->_surface.format;
	int dstBpp = dstFmt.bytesPerPixel;
	int srcBpp = srcFmt.bytesPerPixel;

	const byte *pal = _picture->_palette;
	bool previouslyDithered = _ditheredImg != nullptr;

	// _ditheredImg should contain a cached copy of the bitmap after any expensive
	// colourspace transformations (e.g. palette remapping or dithering).

	if (isModified() || !previouslyDithered) {
		if (_ditheredImg) {
			_ditheredImg->free();
			delete _ditheredImg;
			_ditheredImg = nullptr;
		}
		_ditheredTargetClut = CastMemberID(0, 0);

		if (dstBpp == 1) {
			// ScummVM using 8-bit video

			if (srcBpp > 1 && !_external && g_director->getVersion() < 400 && g_director->hasMacArithmeticInks()) {
				// Mac D3 draws bitmap members without dithering, QuickDraw's inverse
				// table picks the colours. It only dithers pictures (PICT), which it
				// turns into bitmaps itself. Compared with the School World demo.
				const Graphics::Surface &src = _picture->_surface;
				_ditheredImg = new Graphics::Surface();
				_ditheredImg->create(src.w, src.h, dstFmt);
				for (int y = 0; y < src.h; y++) {
					byte *dst = (byte *)_ditheredImg->getBasePtr(0, y);
					for (int x = 0; x < src.w; x++) {
						byte r, g, b;
						srcFmt.colorToRGB(src.getPixel(x, y), r, g, b);
						*dst++ = g_director->findMacColorIndex(r, g, b);
					}
				}

				// The indices are for the palette on screen
				Score *score = g_director->getCurrentMovie()->getScore();
				_ditheredTargetClut = score->getCurrentPalette();
				if (_ditheredTargetClut.isNull())
					_ditheredTargetClut = g_director->getCurrentMovie()->_defaultPalette;

				pal = g_director->_wm->getPalette();
			} else if (srcBpp > 1) {

				_ditheredImg = _picture->_surface.convertTo(g_director->_wm->_pixelformat, nullptr, 0, g_director->_wm->getPalette(), g_director->_wm->getPaletteSize());

				pal = g_director->_wm->getPalette();
			} else if (srcBpp == 1) {
				_ditheredImg = getDitherImg();
			}
		} else {
			// ScummVM using RGB video
			if (srcBpp > 1 && srcFmt != dstFmt) {
				// non-indexed surface, convert to destination format.
				// it's important that we check the formats instead of the Bpp;
				// 16-bit can have 565 and 555 formatted images
				_ditheredImg = _picture->_surface.convertTo(g_director->_wm->_pixelformat, nullptr, 0, g_director->_wm->getPalette(), g_director->_wm->getPaletteSize());

			} else if (srcBpp == 1) {
				_ditheredImg = getDitherImg();
			}
		}

		Movie *movie = g_director->getCurrentMovie();
		Score *score = movie->getScore();

		if (_ditheredImg) {
			debugC(4, kDebugImages, "BitmapCastMember::createWidget(): Dithering cast %d from source palette %s to target palette %s", _castId, _clut.asString().c_str(), score->getCurrentPalette().asString().c_str());
		} else if (previouslyDithered) {
			debugC(4, kDebugImages, "BitmapCastMember::createWidget(): Removed dithered image for cast %d, score palette %s matches cast member", _castId, score->getCurrentPalette().asString().c_str());

		}
	}

	// An empty bitmap draws nothing, whatever size and ink its sprite has:
	// Jolly Postman's Party sets the size of a sprite which shows one.
	Graphics::Surface *srcSurface = _ditheredImg ? _ditheredImg : &_picture->_surface;
	if (srcSurface->w <= 0 || srcSurface->h <= 0)
		return nullptr;

	Graphics::MacWidget *widget = new Graphics::MacWidget(g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, false);

	const StretchMode stretch = getStretchMode(channel ? channel->_sprite->_ink : kInkTypeCopy);
	const Graphics::Surface *key = srcBpp == 1 ? &_picture->_surface : nullptr;

	// A mask that is bigger than the picture has white around it
	const Common::Rect maskBounds = channel ? channel->_sprite->getMaskBounds() : Common::Rect();
	if (!maskBounds.isEmpty()) {
		const Common::Rect dest = mapStretchedRect(getBbox(), maskBounds, bbox.width(), bbox.height());
		widget->getSurface()->clear(g_director->_wm->_colorWhite);
		if (!dest.isEmpty()) {
			Graphics::Surface picture;
			copyStretchImg(srcSurface, &picture, _initialRect, dest, pal, stretch, key);
			widget->getSurface()->copyRectToSurface(picture, dest.left, dest.top,
				Common::Rect(MIN<int>(picture.w, dest.width()), MIN<int>(picture.h, dest.height())));
			picture.free();
		}
		return widget;
	}

	// scale for drawing a different size sprite
	copyStretchImg(
		srcSurface,
		widget->getSurface()->surfacePtr(),
		_initialRect,
		bbox,
		pal,
		stretch,
		key
	);

	return widget;
}

Graphics::Surface *BitmapCastMember::getDitherImg() {
	if (!_picture->_surface.getPixels())
        return nullptr;
	Graphics::Surface *dither = nullptr;

	// Convert indexed image to indexed palette
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	int targetBpp = g_director->_wm->_pixelformat.bytesPerPixel;

	// Get the current score palette. Note that this is the ID of the palette in the list, not the cast member!
	CastMemberID currentPaletteId = score->getCurrentPalette();
	if (currentPaletteId.isNull())
		currentPaletteId = movie->_defaultPalette;
	PaletteV4 *currentPalette = g_director->getPalette(currentPaletteId);
	if (!currentPalette) {
		currentPaletteId = CastMemberID(kClutSystemMac, -1);
		currentPalette = g_director->getPalette(currentPaletteId);
	}
	CastMemberID castPaletteId = _clut;
	// It is possible for Director to have saved an invalid ID in _clut;
	// if this is the case, do no dithering. This includes an ID with no
	// palette behind it: Introduction to ClarisWorks 5.0 has bitmaps whose
	// palette is a bitmap member or has no cast library, and real D5 draws
	// those images in the current palette.
	if (castPaletteId.isNull() || !g_director->getLoadedPalettes().contains(castPaletteId))
		castPaletteId = currentPaletteId;

	// Check if the palette is in the middle of a color fade event
	bool isColorCycling = score->isPaletteColorCycling();

	const byte *dstPalette = targetBpp == 1 ? currentPalette->palette : nullptr;
	int dstPaletteCount = targetBpp == 1 ? currentPalette->length : 0;

	// First, check if the palettes are different
	switch (_bitsPerPixel) {
	// 1bpp - this is preconverted to 0x00 and 0xff, change nothing.
	case 1:
		break;
	// 2bpp - convert to nearest using the standard 2-bit palette.
	case 2:
		{
			const PaletteV4 &srcPal = g_director->getLoaded4Palette();
			dither = _picture->_surface.convertTo(g_director->_wm->_pixelformat, srcPal.palette, srcPal.length, dstPalette, dstPaletteCount, Graphics::kDitherNaive);
		}
		break;
	// 4bpp - if using a builtin palette, use one of the corresponding 4-bit ones.
	case 4:
		{
			// The Mac D3 player can switch the monitor to the depth of the movie.
			// On a 16-colour screen, 4-bit images show their raw indices in the
			// current palette, unless the movie asks for remapping: A Silly Noisy
			// House has images made for one palette with another number stored.
			if (g_director->getPlatform() == Common::kPlatformMacintosh && g_director->getVersion() < 400 &&
					movie->getCast()->_movieDepth == 4 && !movie->_remapPalettesWhenNeeded && !_external)
				castPaletteId = currentPaletteId;

			const auto &pals = g_director->getLoaded16Palettes();
			const PaletteV4 *srcPal = nullptr;
			if (pals.contains(castPaletteId)) {
				srcPal = &pals.getVal(castPaletteId);
			} else {
				// D3 movies may use a custom 16-colour palette cast member
				// for 4-bit images. Anything larger falls back to the Mac palette.
				PaletteV4 *custom = g_director->getPalette(castPaletteId);
				if (custom && custom->length <= 16)
					srcPal = custom;
				else
					srcPal = &pals.getVal(CastMemberID(kClutSystemMac, -1));
			}
			dither = _picture->_surface.convertTo(g_director->_wm->_pixelformat, srcPal->palette, srcPal->length, dstPalette, dstPaletteCount, Graphics::kDitherNaive);
		}
		break;
	// 8bpp - if using a different palette, and we're not doing a color cycling operation, convert using nearest colour matching
	case 8:
		// "break" means falling back to the default of rendering the image with
		// the current 8-bit palette. The below is only about -redithering colours-;
		// i.e. redrawing the picture to use the current palette.
		// Only redither 8-bit images in 8-bit mode if we have the remap palette flag set, or it is external.
		// A D5+ movie made for more colours shows each image in its own palette;
		// D4 shows the raw indices even then (Majestic, made at 16 bits).
		if (targetBpp == 1 && !movie->_remapPalettesWhenNeeded && !_external && (movie->getCast()->_movieDepth <= 8 || g_director->getVersion() < 500))
			break;
		// In true colour mode, a paletted image takes the score palette when the
		// puppet palette has been set. A D4 game made for 256 colours shows its
		// images through the screen palette, never remapped, so do the same.
		if (targetBpp != 1 && !_external && (score->hasPuppetPalette() ||
				(g_director->getVersion() < 500 && !(g_director->getGameFlags() & GF_TRUECOLOR)))) {
			const byte *palPtr = currentPalette->palette;
			int palCount = currentPalette->length;
			dither = _picture->_surface.convertTo(g_director->_wm->_pixelformat, palPtr, palCount, dstPalette, dstPaletteCount, Graphics::kDitherNaive);
			break;
		}
		if (_external || (targetBpp != 1) || (castPaletteId != currentPaletteId && !isColorCycling)) {
			const auto pals = g_director->getLoadedPalettes();
			CastMemberID palIndex = pals.contains(castPaletteId) ? castPaletteId : CastMemberID(kClutSystemMac, -1);
			const PaletteV4 &srcPal = pals.getVal(palIndex);

			// If it is an external image, use the included palette.
			// For BMP images especially, they'll often have the right colors
			// but in the wrong palette order.
			const byte *palPtr = _external ? _picture->_palette : srcPal.palette;
			int palCount = _external ? _picture->getPaletteCount() : srcPal.length;
			dither = _picture->_surface.convertTo(g_director->_wm->_pixelformat, palPtr, palCount, dstPalette, dstPaletteCount, Graphics::kDitherNaive);
		} else if (castPaletteId == currentPaletteId) {
			// The screen has the palette of the image, so there is nothing to
			// remap. Remember that, as a palette change needs a remap.
			_ditheredTargetClut = currentPaletteId;
		}
		break;
	default:
		break;
	}

	if (dither) {
		// Save the palette ID so we can check if a redraw is required
		_ditheredTargetClut = currentPaletteId;

		if (!_external && targetBpp == 1) {
			// Finally, the first and last colours in the palette are special. No matter what the palette remap
			// does, we need to scrub those to be the same.
			const Graphics::Surface *src = &_picture->_surface;
			for (int y = 0; y < src->h; y++) {
				for (int x = 0; x < src->w; x++) {
					const int test = *(const byte *)src->getBasePtr(x, y);
					if (test == 0 || test == (1 << _bitsPerPixel) - 1) {
						*(byte *)dither->getBasePtr(x, y) = test == 0 ? 0x00 : 0xff;
					}
				}
			}
		}
	}
	return dither;

}

bool BitmapCastMember::isModified() {
	if (CastMember::isModified()) {
		// Let's us use "setChanged" when changing the picture through Lingo
		return true;
	}
	// Check for palette changes.
	// If a bitmap has a custom palette assigned to it, createWidget()
	// will dither the image so that it fits within the current palette.
	// When the score palette changes, we need to flag that the widget needs
	// to be recreated.
	if (!_clut.isNull()) {
		Movie *movie = g_director->getCurrentMovie();
		Score *score = movie->getScore();
		CastMemberID currentPaletteId = score->getCurrentPalette();
		if (currentPaletteId.isNull())
			currentPaletteId = movie->_defaultPalette;
		PaletteV4 *currentPalette = g_director->getPalette(currentPaletteId);
		if (!currentPalette) {
			currentPaletteId = CastMemberID(kClutSystemMac, -1);
			currentPalette = g_director->getPalette(currentPaletteId);
		}
		CastMemberID castPaletteId = _clut;
		if (castPaletteId.isNull())
			castPaletteId = movie->_defaultPalette;

		return !_ditheredTargetClut.isNull() && _ditheredTargetClut != currentPaletteId;
	}
	return false;
}

void BitmapCastMember::createMatte(const Common::Rect &bbox) {
	// Like background trans, but all white pixels NOT ENCLOSED by coloured pixels
	// are transparent
	// The first Mac players make the matte from the picture at its own size, and
	// scale it afterwards (BigSound demo, player 0x4772). So do the Windows
	// players, and D7 everywhere (T_STRC01).
	const bool scaleMatte = usesQuickDrawScaling() || g_director->getVersion() >= 700 ||
		g_director->getPlatform() == Common::kPlatformWindows;
	const Common::Rect matteRect = scaleMatte ? _initialRect : bbox;
	Graphics::Surface tmp;
	tmp.create(matteRect.width(), matteRect.height(), g_director->_pixelformat);

	copyStretchImg(&_picture->_surface, &tmp, _initialRect, matteRect, nullptr, getStretchMode(kInkTypeMatte),
		_picture->_surface.format.bytesPerPixel == 1 ? &_picture->_surface : nullptr);

	_noMatte = true;

	// Searching white color in the corners
	uint32 whiteColor = 0;
	bool colorFound = false;
	const byte *palette = g_director->getPalette();

	if (tmp.format.isCLUT8()) {
		for (int y = 0; y < tmp.h; y++) {
			for (int x = 0; x < tmp.w; x++) {
				byte color = *(byte *)tmp.getBasePtr(x, y);

				if (palette[color * 3 + 0] == 0xff &&
						palette[color * 3 + 1] == 0xff &&
						palette[color * 3 + 2] == 0xff) {
					whiteColor = color;
					colorFound = true;
					break;
				}

				// Skip entirety of image, scan only the corners
				// (not when 1 or 2 pixels wide: x would go back to 0 for ever)
				if (y > 0 && y < tmp.h - 1 && x == 0 && tmp.w > 2)
					x = tmp.w - 2;
			}
		}
	} else {
		whiteColor = tmp.format.RGBToColor(0xff, 0xff, 0xff);
		colorFound = true;
	}

	// D7+: the pixels whose alpha is below the alphaThreshold count as white
	// too (Iml32 8.5 0x690226c0)
	const Graphics::Surface *alpha = hasAlpha() && _alphaThreshold ? getAlphaMask(matteRect) : nullptr;
	if (alpha) {
		Graphics::Surface key;
		key.create(tmp.w, tmp.h, Graphics::PixelFormat::createFormatCLUT8());
		for (int y = 0; y < tmp.h; y++) {
			for (int x = 0; x < tmp.w; x++) {
				bool white = (colorFound && tmp.getPixel(x, y) == whiteColor) ||
					*(const byte *)alpha->getBasePtr(x, y) < _alphaThreshold;
				key.setPixel(x, y, white ? 1 : 0);
			}
		}
		tmp.free();
		tmp = key;
		whiteColor = 1;
		colorFound = true;
	}

	if (!colorFound) {
		debugC(1, kDebugImages, "BitmapCastMember::createMatte(): No white color for matte image cast %d, name %s", _castId, _name.c_str());
	} else {
		debugC(1, kDebugImages, "BitmapCastMember::createMatte(): Will create matte for cast %d, name %s, whiteColor: 0x%08x", _castId, _name.c_str(), whiteColor);
		if (_matte) {
			_matte->free();
			delete _matte;
			_matte = nullptr;
		}

		Graphics::FloodFill matteFill(&tmp, whiteColor, 0, true);

		for (int yy = 0; yy < tmp.h; yy++) {
			matteFill.addSeed(0, yy);
			matteFill.addSeed(tmp.w - 1, yy);
		}

		for (int xx = 0; xx < tmp.w; xx++) {
			matteFill.addSeed(xx, 0);
			matteFill.addSeed(xx, tmp.h - 1);
		}

		matteFill.fillMask();
		Graphics::Surface *matteSurf = matteFill.getMask();
		// convert the mask to the same surface format used for 1bpp bitmaps.
		// this uses the director palette scheme, so white is 0x00 and black is 0xff.
		_matte = new Graphics::Surface();
		_matte->create(matteSurf->w, matteSurf->h, Graphics::PixelFormat::createFormatCLUT8());
		for (int y = 0; y < matteSurf->h; y++) {
			for (int x = 0; x < matteSurf->w; x++) {
				_matte->setPixel(x, y, matteSurf->getPixel(x, y) ? 0x00 : 0xff);
			}
		}
		if (scaleMatte && (_matte->w != bbox.width() || _matte->h != bbox.height())) {
			Graphics::Surface *scaled;
			if (usesQuickDrawScaling())
				scaled = scaleQuickDraw(*_matte, bbox.width(), bbox.height());
			else if (g_director->getVersion() >= 700)
				scaled = scaleDirector(*_matte, bbox.width(), bbox.height());
			else
				scaled = scaleMatteColumns(*_matte, bbox.width(), bbox.height());
			_matte->free();
			delete _matte;
			_matte = scaled;
		}
		_noMatte = false;
	}

	tmp.free();
}

Graphics::Surface *BitmapCastMember::getMatte(const Common::Rect &bbox) {
	// Lazy loading of mattes
	if (!_matte && !_noMatte) {
		createMatte(bbox);

		if (ConfMan.getBool("dump_scripts") && _matte) {
			Common::String prepend = _cast->getMacName();
			Common::String filename = Common::String::format("./dumps/%s-%s-%d-matte.png", encodePathForDump(prepend).c_str(), tag2str(_tag), _castId);
			Common::DumpFile bitmapFile;

			bitmapFile.open(Common::Path(filename), true);
			Image::writePNG(bitmapFile, *_matte, Video::quickTimeDefaultPalette256);

			bitmapFile.close();
		}
	}

	// check for the scale matte
	if (_matte && (_matte->w != bbox.width() || _matte->h != bbox.height())) {
		createMatte(bbox);
	}

	return _matte;
}

Common::String BitmapCastMember::formatInfo() {
	if (_version < kFileVer600) {
		return Common::String::format(
			"initialRect: %dx%d@%d,%d, boundingRect: %dx%d@%d,%d, foreColor: %d, backColor: %d, regX: %d, regY: %d, pitch: %d, bitsPerPixel: %d, palette: %s",
			_initialRect.width(), _initialRect.height(),
			_initialRect.left, _initialRect.top,
			_boundingRect.width(), _boundingRect.height(),
			_boundingRect.left, _boundingRect.top,
			getForeColor(), getBackColor(),
			_regX, _regY, _pitch, _bitsPerPixel, _clut.asString().c_str()
		);
	} else {
		return Common::String::format(
			"initialRect: %dx%d@%d,%d, scrollPoint: %d,%d, alphaThreshold: %d, foreColor: %d, backColor: %d, regX: %d, regY: %d, pitch: %d, bitsPerPixel: %d, palette: %s, editVersion: %d, updateFlags: 0x%02x",
			_initialRect.width(), _initialRect.height(),
			_initialRect.left, _initialRect.top,
			_scrollPoint.x, _scrollPoint.y,
			_alphaThreshold,
			getForeColor(), getBackColor(),
			_regX, _regY, _pitch, _bitsPerPixel, _clut.asString().c_str(),
			_editVersion, _updateFlags
		);
	}
}

// The ALFA child of a D8.5+ bitmap: one byte of alpha per pixel, rows padded
// to an even width, PackBits-compressed unless stored at its full size
static Graphics::Surface *decodeAlfa(Common::SeekableReadStream &stream, int w, int h) {
	if (w <= 0 || h <= 0)
		return nullptr;

	int pitch = w + (w & 1);
	uint32 size = pitch * h;
	Common::Array<byte> data(size, 0xff);

	if ((uint32)stream.size() == size) {
		stream.read(data.data(), size);
	} else {
		uint32 pos = 0;
		while (pos < size && !stream.eos()) {
			byte c = stream.readByte();
			if (stream.eos())
				break;
			if (c < 0x80) {
				for (int i = 0; i <= c; i++) {
					byte b = stream.readByte();
					if (pos < size)
						data[pos++] = b;
				}
			} else if (c > 0x80) {
				byte b = stream.readByte();
				for (int i = 0; i < 257 - c && pos < size; i++)
					data[pos++] = b;
			}
		}
		if (pos != size)
			warning("BitmapCastMember::load(): ALFA unpacked to %d bytes, expected %d for %dx%d", pos, size, w, h);
	}

	Graphics::Surface *alpha = new Graphics::Surface();
	alpha->create(w, h, Graphics::PixelFormat::createFormatCLUT8());
	for (int y = 0; y < h; y++)
		memcpy(alpha->getBasePtr(0, y), &data[y * pitch], w);

	return alpha;
}

// D3 and D4 draw a picture member with DrawPicture, which maps the PICT's frame
// to the sprite's box. The image can be smaller than the frame, and what lies
// outside of it or of the clip region is not painted (D3 0x425fe, D4 0x5e2c6;
// Anatomy & Anaesthesia of the Mandibular Nerve).
void BitmapCastMember::placeInPictFrame(const Common::Rect &frame, const Common::Rect &image, const Common::Rect &clip) {
	_pictPainted = Common::Rect();
	Graphics::Surface &src = _picture->_surface;
	if (frame.isEmpty() || image.isEmpty() || image.width() != src.w || image.height() != src.h)
		return;

	Common::Rect painted = image.findIntersectingRect(frame);
	if (!clip.isEmpty())
		painted = painted.findIntersectingRect(clip);
	if (painted == frame && image == frame)
		return;

	Graphics::Surface framed;
	framed.create(frame.width(), frame.height(), src.format);
	if (!painted.isEmpty()) {
		Common::Rect from = painted;
		from.translate(-image.left, -image.top);
		framed.copyRectToSurface(src, painted.left - frame.left, painted.top - frame.top, from);
	}
	painted.translate(-frame.left, -frame.top);
	_pictPainted = painted;
	src.free();
	src = framed;
}

void BitmapCastMember::load() {
	if (_loaded && !_needsReload)
		return;

	if (_ditheredImg) {
		_ditheredImg->free();
		delete _ditheredImg;
		_ditheredImg = nullptr;
	}

	_needsReload = false;

	if (_isPict) {
		Common::ScopedPtr<Common::SeekableReadStream> pict;
		if (_cast->_version < kFileVer400) {
			if (_cast->getArchive()->hasResource(MKTAG('P', 'I', 'C', 'T'), _castId + _cast->_castIDoffset))
				pict.reset(_cast->getResource(MKTAG('P', 'I', 'C', 'T'), _castId + _cast->_castIDoffset));
		} else {
			for (auto &it : _children) {
				if (it.tag == MKTAG('P', 'I', 'C', 'T')) {
					pict.reset(_cast->getResource(it.tag, it.index));
					break;
				}
			}
		}

		Image::PICTDecoder decoder;
		if (pict && pict->size() > 10 && decoder.loadStream(*pict)) {
			bool wasChanged = _isChanged;
			setPicture(decoder, true);
			_isChanged = wasChanged;
			if (_cast->_version < kFileVer500)
				placeInPictFrame(decoder.getFrame(), decoder.getSurfaceRect(), decoder.getClipRect());
			_initialRect = Common::Rect(_picture->_surface.w, _picture->_surface.h);
			_regX = _regY = 0;
		}
		_loaded = true;
		return;
	}

	uint32 tag = _tag;
	uint32 imgId = _castId;
	uint32 realId = 0;

	Image::ImageDecoder *img = nullptr;
	BITDDecoder *bitd = nullptr;
	Common::SeekableReadStream *pic = nullptr;

	int alfaId = -1;
	if (_cast->_version >= kFileVer400) {
		for (auto &it : _children) {
			if (it.tag == MKTAG('B', 'I', 'T', 'D')) {
				imgId = it.index;
				tag = it.tag;

				pic = _cast->getResource(tag, imgId);
				break;
			}
		}
		// D8.5+ keeps a JPEG-compressed bitmap in an ediM child, with
		// its alpha channel, if any, in an ALFA child
		if (!pic) {
			for (auto &it : _children) {
				if (it.tag == MKTAG('e', 'd', 'i', 'M')) {
					imgId = it.index;
					tag = it.tag;
					pic = _cast->getResource(tag, imgId);
				} else if (it.tag == MKTAG('A', 'L', 'F', 'A')) {
					alfaId = it.index;
				}
			}
		}

		Common::String imageFilename = _cast->getLinkedPath(_castId);

		if ((pic == nullptr || pic->size() == 0 || _relinked)
				&& !imageFilename.empty()) {
			// image file is linked, load from the filesystem
			Common::Path location = findPath(imageFilename);
			Common::SeekableReadStream *file = Common::MacResManager::openFileOrDataFork(location);
			if (file) {
				debugC(2, kDebugLoading, "****** Loading file '%s', cast id: %d", imageFilename.c_str(), imgId);
				// Detect the filetype. Director will ignore file extensions, as do we.
				Image::ImageDecoder *decoder = nullptr;
				uint32 fileType = file->readUint32BE();
				file->seek(0);

				if ((fileType >> 16) == MKTAG16('B', 'M')) {
					// Windows Bitmap file
					decoder = new Image::BitmapDecoder();
				} else if ((fileType == 0xffd8ffe0) || (fileType == 0xffd8ffe1) || (fileType == 0xffd8ffe2)) {
					// JPEG file
					decoder = new Image::JPEGDecoder();
				} else {
					// Well... Director allowed someone to add it, so it must be a PICT. No further questions!
					decoder = new Image::PICTDecoder();
				}

				bool res = decoder->loadStream(*file);
				delete file;

				if (res) {
					setPicture(*decoder, decoder->hasPalette());
					_external = true;

					const Graphics::Surface *surf = decoder->getSurface();
					if (decoder->hasPalette()) {
						// For BMPs this sometimes gets set to 16 in the cast record,
						// we should go with what the target image has.
						_bitsPerPixel = 8;
					}

					debugC(5, kDebugImages, "BitmapCastMember::load(): Bitmap: id: %d, w: %d, h: %d, flags1: %x, flags2: %x bytes: %x, bpp: %d clut: %s", imgId, surf->w, surf->h, _flags1, _flags2, _bytes, _bitsPerPixel, _clut.asString().c_str());

					if (ConfMan.getBool("dump_scripts")) {

						Common::String prepend = _cast->getMacName();
						Common::String filename = Common::String::format("./dumps/%s-%s-%d.png", encodePathForDump(prepend).c_str(), tag2str(tag), imgId);
						Common::DumpFile bitmapFile;

						bitmapFile.open(Common::Path(filename), true);
						Image::writePNG(bitmapFile, *decoder->getSurface(), decoder->getPalette().data());

						bitmapFile.close();
					}

					delete pic;
					delete decoder;
					_loaded = true;
					return;
				} else {
					delete decoder;
					warning("BUILDBOT: BitmapCastMember::load(): wrong format for external picture '%s'", location.toString(Common::Path::kNativeSeparator).c_str());
				}
			} else {
				warning("BitmapCastMember::load(): cannot open external picture '%s'", location.toString(Common::Path::kNativeSeparator).c_str());
			}
		} else if ((!pic || (pic->size() == 0)) && (_initialRect.width() == 0) && (_initialRect.height() == 0)) {
			// If an image is 0x0, it doesn't matter if we don't have any data.
			_picture->_surface.create(0, 0, g_director->_wm->_pixelformat);
			delete pic;
			_loaded = true;
			return;
		}
	} else {
		realId = imgId + _cast->_castIDoffset;
		pic = _cast->getResource(tag, realId);
	}

	if (pic == nullptr) {
		warning("BitmapCastMember::load(): Bitmap image %d not found", imgId);
		return;
	}

	int w = _initialRect.width();
	int h = _initialRect.height();

	switch (tag) {
	case MKTAG('D', 'I', 'B', ' '):
		debugC(2, kDebugLoading, "****** Loading 'DIB ' id: %d (%d), %d bytes", imgId, realId, (int)pic->size());
		img = new DIBDecoder();
		break;

	case MKTAG('e', 'd', 'i', 'M'): {
		debugC(2, kDebugLoading, "****** Loading 'ediM' id: %d, %d bytes", imgId, (int)pic->size());
		Image::JPEGDecoder *jpeg = new Image::JPEGDecoder();
		jpeg->setOutputPixelFormat(Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0));
		img = jpeg;
		break;
	}

	case MKTAG('B', 'I', 'T', 'D'):
		debugC(2, kDebugLoading, "****** Loading 'BITD' id: %d (%d), %d bytes", imgId, realId, (int)pic->size());

		if (w > 0 && h > 0) {
			img = bitd = new BITDDecoder(w, h, _bitsPerPixel, _pitch, g_director->getPalette(), _cast->_version);
		} else if (pic->size() == 0) {
			// zero-length bitmap
		} else {
			warning("BitmapCastMember::load(): Bitmap image %d has invalid size", imgId);
		}

		break;

	default:
		warning("BitmapCastMember::load(): Unknown Bitmap CastMember Tag: [%d] %s", tag, tag2str(tag));
		break;
	}

	if (debugChannelSet(7, kDebugLoading)) {
		debug("BitmapCastMember::load(): Bitmap data:");
		pic->hexdump(MIN((int)pic->size(), 512));
	}

	if (!img || !img->loadStream(*pic)) {
		warning("BitmapCastMember::load(): Unable to load id: %d", imgId);
		delete pic;
		delete img;
		return;
	}

	// dumpFile("LoadedBitmap", _castId, MKTAG('B', 'I', 'T', 'D'), (byte *)img->getSurface()->getPixels(), img->getSurface()->h * img->getSurface()->w);

	// setPicture() marks us dirty so the renderer refreshes, but loading
	// itself is not a runtime change: restore the change-tracking state
	bool wasChanged = _isChanged;
	setPicture(*img, true);
	_isChanged = wasChanged;

	// An image object can read the alpha channel, or turn it on, later
	const bool keepAlpha = (_updateFlags & kFlagFollowAlpha) || g_director->getVersion() >= 800;

	// D7 32-bit bitmaps can ask for their alpha channel to be followed
	// (F13's Murder and Mayhem screensaver: the FOR SALE sign)
	if (bitd && bitd->getAlpha() && _cast->_version >= kFileVer700 && keepAlpha) {
		_picture->_alpha = new Graphics::Surface();
		_picture->_alpha->copyFrom(*bitd->getAlpha());
	}

	// D8.5+ keeps the alpha channel of a JPEG (ediM) bitmap in an ALFA child.
	// A 32-bit BITD carries its own alpha plane, which the ALFA repeats.
	if (alfaId >= 0)
		debugC(5, kDebugImages, "BitmapCastMember::load(): ALFA %d for %s %d (%dx%d), updateFlags: %x", alfaId, tag2str(tag), imgId, img->getSurface()->w, img->getSurface()->h, _updateFlags);
	if (alfaId >= 0 && !_picture->_alpha && keepAlpha) {
		Common::SeekableReadStream *alfa = _cast->getResource(MKTAG('A', 'L', 'F', 'A'), alfaId);
		if (alfa) {
			_picture->_alpha = decodeAlfa(*alfa, img->getSurface()->w, img->getSurface()->h);
			delete alfa;
		}
	}

	if (ConfMan.getBool("dump_scripts")) {

		Common::String prepend = _cast->getMacName();
		Common::String filename = Common::String::format("./dumps/%s-%s-%d.png", encodePathForDump(prepend).c_str(), tag2str(tag), imgId);
		Common::DumpFile bitmapFile;

		bitmapFile.open(Common::Path(filename), true);
		// A DIB may carry fewer than 256 colours, while its pixels index
		// the whole palette: libpng refuses to write those
		Graphics::Palette pal(256);
		const Graphics::Palette &imgPal = img->getPalette();
		pal.set(imgPal, 0, MIN<uint>(imgPal.size(), 256));
		if (img->getSurface()->format.isCLUT8())
			Image::writePNG(bitmapFile, *img->getSurface(), pal);
		else
			Image::writePNG(bitmapFile, *img->getSurface(), imgPal);

		bitmapFile.close();
	}

	delete img;
	delete pic;

	debugC(5, kDebugImages, "BitmapCastMember::load(): Bitmap: id: %d, w: %d, h: %d, flags1: %x, flags2: %x updateFlags: %x bytes: %x, bpp: %d clut: %s", imgId, w, h, _flags1, _flags2, _updateFlags, _bytes, _bitsPerPixel, _clut.asString().c_str());

	_loaded = true;
}

void BitmapCastMember::unload() {
	if (!_loaded)
		return;

	delete _picture;
	_picture = new Picture();
	freeAlpha();

	if (_ditheredImg) {
		_ditheredImg->free();
		delete _ditheredImg;
		_ditheredImg = nullptr;
	}

	_loaded = false;
}

PictureReference *BitmapCastMember::getPicture() const {
	auto picture = new PictureReference;

	// Not sure if we can make the assumption that the owning
	// BitmapCastMember will live as long as any reference,
	// so we'll make a copy of the Picture.
	picture->_picture = new Picture(*_picture);
	picture->_hasRect = true;
	picture->_isTransparent = _isTransparent;
	picture->_rect = _initialRect;
	picture->_bitsPerPixel = _bitsPerPixel;

	return picture;
}

void BitmapCastMember::setPicture(PictureReference &picture) {
	Picture *source = picture.getPicture();
	if (!source)
		return;
	Picture *copy = new Picture(*source);
	delete _picture;
	_picture = copy;
	if (!picture._isImage)
		freeAlpha();

	imageChanged();
	// TODO: Should size be adjusted?
}

// Drops everything made from the image and makes sure we get redrawn
void BitmapCastMember::imageChanged() {
	freeAlphaScaled();
	if (_ditheredImg) {
		_ditheredImg->free();
		delete _ditheredImg;
		_ditheredImg = nullptr;
	}
	freeMatte();
	setModified(true);
}

void BitmapCastMember::setUseAlpha(bool useAlpha) {
	if (useAlpha)
		_updateFlags |= kFlagFollowAlpha;
	else
		_updateFlags &= ~kFlagFollowAlpha;
	imageChanged();
}

void BitmapCastMember::trimWhiteBorder() {
	if (!_picture)
		return;
	Graphics::Surface &surf = _picture->_surface;
	if (surf.w <= 0 || surf.h <= 0 || surf.w != _initialRect.width() || surf.h != _initialRect.height())
		return;

	// Windows D4 draws the picture into a new 8-bit buffer through the
	// screen palette's 5-bit inverse table and cuts off the edges that
	// came out as index 0, so a colour sharing white's cell counts as
	// white: every channel >= 0xf4. WHURL's scorSub has stray #fff7ff
	// pixels (index 1) in its margin, and the Windows player trims past
	// them. Mac D4 keeps the indices and only cuts index 0: there the
	// same pixels stay, whatever colour index 1 has (both measured on the
	// 4.0.4 players with palette entry 1 patched).
	const byte *pal = g_director->getPalette();
	const byte whiteMin = g_director->getPlatform() == Common::kPlatformWindows ? 0xf4 : 0xff;
	auto nearWhite = [whiteMin](byte r, byte g, byte b) { return r >= whiteMin && g >= whiteMin && b >= whiteMin; };
	int left = surf.w, top = surf.h, right = -1, bottom = -1;
	for (int y = 0; y < surf.h; y++) {
		for (int x = 0; x < surf.w; x++) {
			uint32 c = surf.getPixel(x, y);
			bool isWhite;
			if (surf.format.isCLUT8()) {
				isWhite = c == 0 || (whiteMin != 0xff && _bitsPerPixel == 8 && nearWhite(pal[c * 3], pal[c * 3 + 1], pal[c * 3 + 2]));
			} else {
				byte r, g, b;
				surf.format.colorToRGB(c, r, g, b);
				isWhite = nearWhite(r, g, b);
			}
			if (!isWhite) {
				left = MIN(left, x);
				right = MAX(right, x);
				top = MIN(top, y);
				bottom = MAX(bottom, y);
			}
		}
	}
	// An all-white image stays as it is
	if (right < 0 || (left == 0 && top == 0 && right == surf.w - 1 && bottom == surf.h - 1))
		return;

	Graphics::Surface trimmed;
	trimmed.copyFrom(surf.getSubArea(Common::Rect(left, top, right + 1, bottom + 1)));
	surf.free();
	surf = trimmed;
	_initialRect = Common::Rect(_initialRect.left + left, _initialRect.top + top,
		_initialRect.left + right + 1, _initialRect.top + bottom + 1);
}

void BitmapCastMember::setPicture(Image::ImageDecoder &image, bool adjustSize) {
	delete _picture;
	_picture = new Picture(image);
	freeAlpha();
	if (adjustSize) {
		auto surf = image.getSurface();
		// Without the palette, and with rows of whole words, as in D4
		_size = ((surf->w * _bitsPerPixel + 15) / 16) * 2 * surf->h;
	}
	// Make sure we get redrawn
	setModified(true);
}

bool BitmapCastMember::hasEmbeddedImage() {
	for (auto &it : _children) {
		if (it.tag == MKTAG('B', 'I', 'T', 'D')) {
			Common::SeekableReadStream *pic = _cast->getResource(it.tag, it.index);
			bool embedded = pic && pic->size() > 0;
			delete pic;
			return embedded;
		}
	}
	return false;
}

Common::Point BitmapCastMember::getRegistrationOffset() {
	return Common::Point(_regX - _initialRect.left, _regY - _initialRect.top);
}

Common::Point BitmapCastMember::getRegistrationOffset(int16 width, int16 height) {
	Common::Point offset = getRegistrationOffset();
	// Measured in Director 7 and 8.5; older versions are not checked
	if (g_director->getVersion() >= 700 && !_initialRect.isEmpty())
		return Common::Point((int)floor((double)offset.x * width / _initialRect.width() + 0.5),
			(int)floor((double)offset.y * height / _initialRect.height() + 0.5));
	int16 srcWidth = MAX<int16>(1, _initialRect.width());
	int16 srcHeight = MAX<int16>(1, _initialRect.height());
	// The Mac players (VideoWorks II, D2, D3, D4 and D6 checked) scale the
	// point with QuickDraw's MapPt, which rounds to nearest, halves away from
	// zero. The Windows ones have their own version of it, which truncates.
	if (g_director->getPlatform() == Common::kPlatformMacintosh)
		return Common::Point(mapQuickDraw(offset.x, srcWidth, width), mapQuickDraw(offset.y, srcHeight, height));
	return Common::Point(offset.x * width / srcWidth, offset.y * height / srcHeight);
}

// D4 reads and sets the regPoint in the stored canvas coordinates of the
// rect. D5 makes both relative to the image's top left (T_SPRT04 cast 5,
// rect 55,111,103,157 reg 79,134: point(79, 134) in Win D4, point(24, 23)
// in Win D5, with the same stored values).
Common::Point BitmapCastMember::getRegPoint() {
	if (g_director->getVersion() < 500)
		return Common::Point(_regX, _regY);
	return Common::Point(_regX - _initialRect.left, _regY - _initialRect.top);
}

void BitmapCastMember::setRegPoint(const Common::Point &point) {
	if (g_director->getVersion() < 500) {
		_regX = point.x;
		_regY = point.y;
	} else {
		_regX = point.x + _initialRect.left;
		_regY = point.y + _initialRect.top;
	}
	// 8.5 saves a bitmap whose regPoint was set without this flag
	if (_cast->_version >= kFileVer600)
		_updateFlags &= ~kFlagCenterRegPoint;
}


CollisionTest BitmapCastMember::isWithin(const Common::Rect &bbox, const Common::Point &pos, InkType ink) {
	if (!bbox.contains(pos))
		return kCollisionNo;

	if (ink == kInkTypeMatte) {
		Graphics::Surface *matte = getMatte(bbox);
		return (matte ? *(byte *)(matte->getBasePtr(pos.x - bbox.left, pos.y - bbox.top)) : true) ? kCollisionYes : kCollisionNo;
	}
	return kCollisionYes;
}

bool BitmapCastMember::hasField(int field) {
	switch (field) {
	case kTheDepth:
	case kThePalette:
	case kThePaletteRef:
	case kThePicture:
	case kTheImage:
	case kTheUseAlpha:
	case kTheAlphaThreshold:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum BitmapCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheDepth:
		d = _bitsPerPixel;
		break;
	case kTheUseAlpha:
		d = getUseAlpha() ? 1 : 0;
		break;
	case kTheAlphaThreshold:
		d = _alphaThreshold;
		break;
	case kTheRect:
		// D5 reports the rect at 0,0 like the regPoint, see getRegPoint()
		if (g_director->getVersion() >= 500) {
			d = Datum(Common::Rect(_initialRect.width(), _initialRect.height()));
			break;
		}
		return CastMember::getField(field);
	case kThePalette:
		// D5 and below return an integer for this field
		if (_clut.castLib > 0) {
			d = Datum(_clut.toMultiplex());
		} else {
			d = Datum(_clut.member);
		}
		break;
	case kThePaletteRef:
		if (_clut.castLib > 0) {
			d = _clut;
		} else if (_clut.castLib == -1) {
			switch (_clut.member) {
			case kClutSystemMac:
				d = Datum("systemMac");
				d.type = SYMBOL;
				break;
			case kClutSystemWin:
				d = Datum("systemWinDir4");
				d.type = SYMBOL;
				break;
			case kClutSystemWinD5:
				d = Datum("systemWin");
				d.type = SYMBOL;
				break;
			case kClutGrayscale:
				d = Datum("grayscale");
				d.type = SYMBOL;
				break;
			case kClutMetallic:
				d = Datum("metallic");
				d.type = SYMBOL;
				break;
			case kClutNTSC:
				d = Datum("NTSC");
				d.type = SYMBOL;
				break;
			case kClutPastels:
				d = Datum("pastels");
				d.type = SYMBOL;
				break;
			case kClutRainbow:
				d = Datum("rainbow");
				d.type = SYMBOL;
				break;
			case kClutVivid:
				d = Datum("vivid");
				d.type = SYMBOL;
				break;
			default:
				break;
			}
		}
		break;
	case kThePicture:
		d.type = PICTUREREF;
		d.u.picture = getPicture();
		break;
	case kTheImage:
		d.type = PICTUREREF;
		d.u.picture = new PictureReference;
		d.u.picture->_isImage = true;
		d.u.picture->_member = CastMemberID(_castId, _cast->_castLibID);
		break;
	default:
		d = CastMember::getField(field);
	}

	return d;
}

void BitmapCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheDepth:
		warning("BitmapCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->field2str(field), _castId);
		return;
	case kThePalette:
		{
			CastMemberID newClut;
			if (d.isCastRef()) {
				newClut = *d.u.cast;
			} else {
				int id = d.asInt();
				if (id > 0) {
					// For palette IDs, D5 and above use multiples of 0x20000 to denote
					// the castLib in the integer representation
					newClut = CastMemberID().fromMultiplex(id);
				} else if (id < 0) {
					// Negative integer refers to one of the builtin palettes
					newClut = CastMemberID(id, -1);
				} else {
					// 0 indicates a fallback to the default palette settings
					newClut = CastMemberID(0, 0);
				}
			}
			if (newClut != _clut) {
				_clut = newClut;
				setModified(true);
			}
			return;
		}
	case kTheUseAlpha:
		if (getUseAlpha() != (d.asInt() != 0)) {
			setUseAlpha(d.asInt() != 0);
			setModified(true);
			redrawSprites();
		}
		return;
	case kTheAlphaThreshold:
		if (_alphaThreshold != CLIP(d.asInt(), 0, 255)) {
			_alphaThreshold = CLIP(d.asInt(), 0, 255);
			freeMatte();
			setModified(true);
			redrawSprites();
		}
		return;
	case kThePaletteRef:
		{
			CastMemberID newClut = _clut;
			if (d.isCastRef()) {
				newClut = *d.u.cast;
			} else if (d.type == SYMBOL) {
				Common::String name = *d.u.s;
				if (name.equalsIgnoreCase("systemMac")) {
					newClut = CastMemberID(kClutSystemMac, -1);
				} else if (name.equalsIgnoreCase("systemWinDir4")) {
					newClut = CastMemberID(kClutSystemWin, -1);
				} else if (name.equalsIgnoreCase("systemWin")) {
					newClut = CastMemberID(kClutSystemWinD5, -1);
				} else if (name.equalsIgnoreCase("grayscale")) {
					newClut = CastMemberID(kClutGrayscale, -1);
				} else if (name.equalsIgnoreCase("metallic")) {
					newClut = CastMemberID(kClutMetallic, -1);
				} else if (name.equalsIgnoreCase("NTSC")) {
					newClut = CastMemberID(kClutNTSC, -1);
				} else if (name.equalsIgnoreCase("pastels")) {
					newClut = CastMemberID(kClutPastels, -1);
				} else if (name.equalsIgnoreCase("rainbow")) {
					newClut = CastMemberID(kClutRainbow, -1);
				} else if (name.equalsIgnoreCase("vivid")) {
					newClut = CastMemberID(kClutVivid, -1);
				}
			}
			if (newClut != _clut) {
				_clut = newClut;
				setModified(true);
			}
		}
		return;
	case kThePicture:
		if (d.type == PICTUREREF && d.u.picture != nullptr) {
			setPicture(*d.u.picture);
			// This is a random PICT from somewhere,
			// set the external flag so we remap the palette.
			_external = true;
			_isTransparent = d.u.picture->_isTransparent;
			if (_isPict) {
				_pictPainted = Common::Rect();
				_initialRect = Common::Rect(_picture->_surface.w, _picture->_surface.h);
				_regX = _regY = 0;
			} else if (g_director->getVersion() < 500 && d.u.picture->_hasRect) {
				// D4 copies the source member's rect and centres the
				// registration point in it, rounded down, ignoring the
				// source's own registration point (T_PICT01). Vince Collins'
				// Vieux sets the regPoint of its swapped FAQ button in the
				// source's canvas coordinates. White rows and columns around
				// the image are cut off first, as on import: WHURL's score
				// digit "scorSub" is stored with a white margin, and the
				// original centres only the 29x29 inked part on the sprite.
				_initialRect = d.u.picture->_rect;
				trimWhiteBorder();
				_regX = _initialRect.left + _initialRect.width() / 2;
				_regY = _initialRect.top + _initialRect.height() / 2;
				redrawSprites(true);
				return;
			} else {
				// D5 puts the new image at 0,0 and recentres the
				// registration point on it, rounded to nearest. Before
				// that it is rounded down, as with the photos that The
				// Rosetta Stone (D3) reads from PICT files.
				const int round = g_director->getVersion() < 500 ? 0 : 1;
				_initialRect = Common::Rect(_picture->_surface.w, _picture->_surface.h);
				_regX = (_picture->_surface.w + round) / 2;
				_regY = (_picture->_surface.h + round) / 2;
			}
			redrawSprites();
		} else {
			warning("BitmapCastMember::setField(): Wrong Datum type %d for kThePicture (or nullptr)", d.type);
		}
		return;
	case kTheImage:
		// The registration point goes to the middle, rounded down, even with
		// the centerRegPoint off
		if (d.type == PICTUREREF && d.u.picture != nullptr && d.u.picture->getPicture()) {
			LingoImage source(d);
			const bool useAlpha = source.useAlpha();
			setPicture(*d.u.picture);
			_external = true;
			_initialRect = Common::Rect(_picture->_surface.w, _picture->_surface.h);
			_regX = _initialRect.width() / 2;
			_regY = _initialRect.height() / 2;
			_bitsPerPixel = source._depth;
			if (source._depth <= 8 && !source._clut.isNull())
				_clut = source._clut;
			setUseAlpha(useAlpha);
			redrawSprites();
		} else {
			warning("BitmapCastMember::setField(): Wrong Datum type %d for kTheImage (or nullptr)", d.type);
		}
		return;
	case kTheFileName:
		// The new file is imported at once (Egypt reads the width of
		// its preview member straight after setting the fileName) and
		// replaces any image stored in the cast
		{
			CastMemberInfo *info = _cast->getCastMemberInfo(_castId);
			Common::String oldFileName = info ? info->fileName : Common::String();
			Common::String oldDirectory = info ? info->directory : Common::String();

			// Director 4 only relinks a member imported as a linked
			// file. Setting the fileName of a bitmap stored in the
			// movie (or brought in with importFileInto) changes
			// nothing and fails with -43 (T_FILE01).
			if (g_director->getVersion() < 500 && (oldFileName.empty() || hasEmbeddedImage())) {
				g_lingo->_theResult = -43;
				return;
			}

			CastMember::setField(field, d);
			if (!_needsReload)
				return;

			bool wasExternal = _external;
			_external = false;
			_loaded = false;
			_relinked = true;
			load();
			// The result is 0 when the file was read and -43 (fnfErr)
			// when not, as measured in real Win D4. Frankenstein falls
			// back to a placeholder picture on a negative result.
			g_lingo->_theResult = _external ? 0 : -43;
			if (!_external) {
				// Nothing was read: the previous picture and
				// fileName stay
				_external = wasExternal;
				_loaded = (_picture != nullptr);
				if (info) {
					info->fileName = oldFileName;
					info->directory = oldDirectory;
				}
			}
			if (_external && _picture) {
				_initialRect = Common::Rect(_picture->_surface.w, _picture->_surface.h);
				// Director 4 keeps the stored registration point.
				// Frankenstein relinks placeholders registered at 0,0
				// and places its sprites by their top left corner.
				if (g_director->getVersion() >= 500) {
					_regX = (_picture->_surface.w + 1) / 2;
					_regY = (_picture->_surface.h + 1) / 2;
				}
				redrawSprites();
			}
		}
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

// The castId is unchanged, so redraw the sprites showing this cast.
// An unstretched sprite is drawn at the size of the new picture,
// but keeps the size stored for it.
void BitmapCastMember::redrawSprites(bool keepOldArea) {
	bool first = true;
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (!score)
		return;
	for (uint i = 0; i < score->_channels.size(); i++) {
		Channel *ch = score->_channels[i];
		if (ch && ch->_sprite && ch->_sprite->_cast == this && !ch->_sprite->_stretch) {
			ch->setDirty();
			// D4 redraws each sprite showing the member in turn, lowest
			// channel first, over the union of its old and new rect. But
			// the first redraw already works out every channel's rect
			// again, so the later sprites find their new rect as the old
			// one and whatever their old image had outside it stays on
			// the stage (T_PUPT01; Mac projector 0x6c858 and 0x47dd0,
			// Windows 4.0.4 130f:0efc). D5 collects the rects of all the
			// channels before it redraws anything.
			if (keepOldArea && !first)
				ch->_lastRenderedBbox = ch->getBbox();
			first = false;
		}
	}
}

// The layout of Director 6 to 8.5, as Dirapi 8.5 writes it (0x6805306d)
bool BitmapCastMember::hasD6Layout() const {
	return _cast->_version >= kFileVer600 && _cast->_version < kFileVer1200;
}

// The depth a member is saved with: one made by new(#bitmap) and never
// given an image is 32 bits deep in 8.5
int BitmapCastMember::savedDepth() const {
	return _bitsPerPixel ? _bitsPerPixel : 32;
}

// The bytes of a stored row: whole words
int BitmapCastMember::savedPitch() const {
	if (_picture && _picture->_surface.w > 0 && _picture->_surface.h > 0)
		return ((_picture->_surface.w * savedDepth() + 15) / 16) * 2;
	return _loaded ? 0 : _pitch;
}

// The palette as the member data has it: the number of a cast member, or a
// builtin palette's id plus one
int BitmapCastMember::savedClutId() const {
	if (_clut.member > 0)
		return _clut.member;
	if (_clut.member < 0)
		return _clut.member + 1;
	// None was ever set: Director stores the movie's default palette
	Movie *movie = g_director->getCurrentMovie();
	if (movie && movie->getCast()) {
		const CastMemberID &def = movie->getCast()->_defaultPalette;
		if (def.member > 0)
			return def.member;
		if (def.member < 0)
			return def.member + 1;
	}
	return g_director->getPlatform() == Common::kPlatformWindows ? kClutSystemWinD5 + 1 : kClutSystemMac + 1;
}

// Director leaves out the depth and the palette of a 1-bit bitmap with
// palette 0
bool BitmapCastMember::hasShortD6Data() const {
	return savedDepth() == 1 && savedClutId() == 0;
}

uint32 BitmapCastMember::getCastDataSize() {
	if (hasD6Layout())
		return hasShortD6Data() ? 23 : 28;

	// _pitch : 2 bytes
	// _initialRect : 8 bytes
	// _boundingRect : 8 bytes
	// _regY : 2 bytes
	// _regX : 2 bytes
	// Total: 22 bytes
	// For Director 4 : 2 byte extra for casttype and flags (See Cast::loadCastData())
	uint32 dataSize = 22 + 2;

	if (_bitsPerPixel != 0) {
		dataSize += 4;
		// if (_cast->_version >= kFileVer500) {
		// 	dataSize += 2;		// Added two bytes for _clut.member
		// 	dataSize -= 2;		// Removed two bytes for _castType and _flags (See Cast::loadCastData())
		// }

		if (_flags2 != 0) {
			dataSize += 16;
		}
	}
	return dataSize;
}

bool BitmapCastMember::canWriteCastData() {
	// writeCastData() knows the D4/D5 layout and the one of D6 to D8.5
	return !_isPict && _cast->_version >= kFileVer400 && _cast->_version < kFileVer1200;
}

void BitmapCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	if (hasD6Layout()) {
		const bool shortData = hasShortD6Data();
		writeStream->writeUint16BE(savedPitch() | (shortData ? 0 : 0x8000));
		Movie::writeRect(writeStream, _initialRect);
		writeStream->writeByte(_cast->_version >= kFileVer700 ? _alphaThreshold : 0);
		writeStream->writeByte(0);
		writeStream->writeUint16BE(_editVersion);
		writeStream->writeSint16BE(_scrollPoint.y);
		writeStream->writeSint16BE(_scrollPoint.x);
		writeStream->writeUint16BE(_regY);
		writeStream->writeUint16BE(_regX);
		writeStream->writeByte(_updateFlags);
		if (!shortData) {
			writeStream->writeByte(savedDepth());
			writeStream->writeSint16BE(_clut.member > 0 && _clut.castLib != _cast->_castLibID ? _clut.castLib : -1);
			writeStream->writeSint16BE(savedClutId());
		}
		return;
	}

	writeStream->writeUint16BE(_pitch);

	Movie::writeRect(writeStream, _initialRect);
	Movie::writeRect(writeStream, _boundingRect);

	writeStream->writeUint16BE(_regY);
	writeStream->writeUint16BE(_regX);

	if (_bitsPerPixel != 0) {
		writeStream->writeByte(0);		// Skip one byte (not stored)
		writeStream->writeByte(_bitsPerPixel);

		if (_cast->_version >= kFileVer500) {
			if (_clut.castLib == _cast->_castLibID) {
				writeStream->writeSint16BE(-1);
			} else {
				writeStream->writeSint16BE(_clut.castLib);
			}
		}

		if (_clut.member > 0) {
			writeStream->writeSint16BE(_clut.member);
		} else {	// builtin palette
			writeStream->writeSint16BE(_clut.member + 1);
		}

		if (_flags2 != 0) {
			// Skipping 14 bytes because they are not stored in ScummVM Director
			// May need to save in the future, see BitCastMember::BitCastMember constructor
			writeStream->writeUint64BE(0);
			writeStream->writeUint32BE(0);
			writeStream->writeUint16BE(0);
			writeStream->writeUint16BE(_flags2);
		}
	}
	// Ignoring the tail during loading as well as saving
}

// True when the member's pixels can be written as a 'BITD'. The D4/D5
// writer takes everything; the one of D6 to D8.5 needs an image kept in the
// cast, with the surface its depth asks for.
bool BitmapCastMember::canWriteBITD() {
	if (!hasD6Layout())
		return true;
	if (_isPict)
		return false;
	if (!_loaded)
		load();
	if (!_picture || _picture->_surface.w <= 0 || _picture->_surface.h <= 0)
		return false;
	if (!_cast->getLinkedPath(_castId).empty())
		return false;
	const int depth = savedDepth();
	const int bytes = _picture->_surface.format.bytesPerPixel;
	if (depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16 && depth != 32)
		return false;
	return depth <= 8 ? bytes == 1 : bytes >= 2;
}

// Packs bytes as Iml32 8.5 does (0x69036130): three or more equal bytes
// make a run, written as 1 - length and the byte, the others go as they
// are after their length - 1; neither is longer than 127
static void packBITDBytes(const byte *src, int size, Common::Array<byte> &out) {
	int pos = 0;
	while (pos < size) {
		int end = pos;
		while (end < size && !(size - end >= 3 && src[end] == src[end + 1] && src[end] == src[end + 2]))
			end++;
		while (pos < end) {
			const int len = MIN(end - pos, 127);
			out.push_back(len - 1);
			for (int i = 0; i < len; i++)
				out.push_back(src[pos + i]);
			pos += len;
		}
		if (pos >= size)
			break;
		while (end < size && src[end] == src[pos])
			end++;
		while (pos < end) {
			const int len = MIN(end - pos, 127);
			out.push_back((byte)(1 - len));
			out.push_back(src[pos]);
			pos += len;
		}
	}
}

// The pixels as Director 6 to 8.5 store them (Iml32 8.5, 0x69035ce0 and
// 0x69035f90). Rows are whole words. Raw rows have the pixels one after the
// other, high byte first; packed rows of 16 and 32 bits have a plane for
// each byte of the pixels instead (high, low; alpha, red, green, blue),
// each of them packed on its own. The packed form is used only when it
// saves 33 bytes or more (0x6901b570).
void BitmapCastMember::encodeBITD(Common::Array<byte> &out) {
	out.clear();
	if (!canWriteBITD())
		return;

	const Graphics::Surface &surf = _picture->_surface;
	const int depth = savedDepth();
	const int w = surf.w, h = surf.h;
	const int pitch = savedPitch();
	const int planes = depth > 8 ? depth / 8 : 1;

	Common::Array<byte> raw(pitch * h, 0);
	Common::Array<byte> packed;
	Common::Array<byte> planar(pitch, 0);

	for (int y = 0; y < h; y++) {
		byte *row = &raw[y * pitch];
		for (int x = 0; x < w; x++) {
			if (depth <= 8) {
				const byte value = *(const byte *)surf.getBasePtr(x, y);
				if (depth == 8)
					row[x] = value;
				else if (depth == 1)
					row[x >> 3] |= value ? 0x80 >> (x & 7) : 0;
				else if (depth == 2)
					row[x >> 2] |= (value & 3) << (6 - 2 * (x & 3));
				else
					row[x >> 1] |= (value & 15) << (x & 1 ? 0 : 4);
				continue;
			}
			byte r, g, b;
			surf.format.colorToRGB(surf.getPixel(x, y), r, g, b);
			if (depth == 16) {
				const uint16 value = ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
				row[x * 2] = value >> 8;
				row[x * 2 + 1] = value & 0xff;
			} else {
				row[x * 4] = _picture->_alpha ? *(const byte *)_picture->_alpha->getBasePtr(x, y) : 0xff;
				row[x * 4 + 1] = r;
				row[x * 4 + 2] = g;
				row[x * 4 + 3] = b;
			}
		}

		if (depth <= 8) {
			packBITDBytes(row, pitch, packed);
		} else {
			for (int p = 0; p < planes; p++) {
				for (int x = 0; x < w; x++)
					planar[x] = row[x * planes + p];
				packBITDBytes(&planar[0], w, packed);
			}
		}
	}

	if ((int)raw.size() - (int)packed.size() < 0x21)
		out = raw;
	else
		out = packed;
}

uint32 BitmapCastMember::writeBITDResource(Common::SeekableWriteStream *writeStream, uint32 offset) {
	// Load it before writing
	if (!_loaded) {
		load();
	}

	writeStream->seek(offset);

	if (hasD6Layout()) {
		Common::Array<byte> data;
		encodeBITD(data);
		writeStream->writeUint32LE(MKTAG('B', 'I', 'T', 'D'));
		writeStream->writeUint32LE(data.size());
		if (!data.empty())
			writeStream->write(&data[0], data.size());
		debugC(5, kDebugSaving, "BitmapCastMember::writeBITDResource: Saving 'BITD' Resource: bitsPerPixel: %d, castId: %d, %d bytes", savedDepth(), _castId, data.size());
		return 0;
	}

	writeStream->writeUint32LE(MKTAG('B', 'I', 'T', 'D'));
	writeStream->writeUint32LE(getBITDResourceSize());

	if (_external) {
		warning("BitmapCastMember::writeBITDResource: the bitmap is external, ignoring for now");
		return 8;		// 8 for the tag and size
	}

	// No compression for now
	Graphics::Surface pixels;
	Graphics::PixelFormat format;
	format.bytesPerPixel = 1;
	pixels.create(_pitch, _picture->_surface.h, format);

	debugC(5, kDebugSaving, "BitmapCastMember::writeBITDResource: Saving 'BITD' Resource: bitsPerPixel: %d, castId: %d", _bitsPerPixel, _castId);
	for (int y = 0; y < _picture->_surface.h; y++) {
		byte *ptr = (byte *)pixels.getBasePtr(0, y);

		for (int x = 0; x < _picture->_surface.w;) {
			uint32 color = 0;

			switch (_bitsPerPixel) {
			case 1:
				for (int c = 0; c < 8 && x < _picture->_surface.w; c++, x++) {
					color += (*((byte *)_picture->_surface.getBasePtr(x, y))) & (1 << (7 - c));
				}
				*ptr = color; ptr++;
				break;

			case 2:
				for (int c = 0; c < 4 && x < _picture->_surface.w; c++, x++) {
					color += (*((byte *)_picture->_surface.getBasePtr(x, y)) & 0x3) << (2 * (3 - c));
				}
				*ptr = color; ptr++;
				break;

			case 4:
				for (int c = 0; c < 2 && x < _picture->_surface.w; c++, x++) {
					color += (*((byte *)_picture->_surface.getBasePtr(x, y)) & 0xF) << (4 * (1 - c));
				}
				*ptr = color; ptr++;
				break;

			case 8:
				*ptr = *((byte *)_picture->_surface.getBasePtr(x, y));
				ptr++; x++;
				break;

			case 16:
				color = *((uint16 *)_picture->_surface.getBasePtr(x, y));
				*ptr = color >> 8; ptr++;
				*ptr = color & 0xFF; ptr++;
				x++;
				break;

			case 32:
				color = *((uint32 *)_picture->_surface.getBasePtr(x, y));
				ptr++;		// Ignore the Alpha value
				*ptr = (color >> 16) & 0xFF; ptr++;
				*ptr = (color >> 8) & 0xFF; ptr++;
				*ptr = color & 0xFF; ptr++;
				x++;
				break;

			default:
				x++;
				break;
			}
		}
	}

	writeStream->write(pixels.getPixels(), _picture->_surface.h * _pitch);

	if (debugChannelSet(7, kDebugSaving)) {
		dumpFile("BitmapData", _castId, MKTAG('B', 'I', 'T', 'D'), (byte *)pixels.getPixels(), _picture->_surface.h * _pitch);
	}
	pixels.free();
	return 0;
}

uint32 BitmapCastMember::getBITDResourceSize() {
	if (hasD6Layout()) {
		Common::Array<byte> data;
		encodeBITD(data);
		return data.size();
	}

	if (_external) {
		return 0;
	}

	// No compression for now
	return _pitch * _picture->_surface.h;
}

} // End of namespace Director
