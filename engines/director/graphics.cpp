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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/system.h"
#include "common/memstream.h"
#include "graphics/macgamma.h"
#include "graphics/paletteman.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/mactext.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/images.h"
#include "director/picture.h"
#include "director/window.h"
#include "director/castmember/bitmap.h"

namespace Director {

#include "director/graphics-data.h"

/**
 * Used to upgrade to 32-bit color if required.
 **/
uint32 DirectorEngine::transformColor(uint32 color) {
	if (_pixelformat.bytesPerPixel == 1)
		return color;

	// A palette index can never exceed 0xff (max 256 colors); a larger value
	// must be a packed RGB int from a Lingo color assignment (e.g. rgb()).
	if (color > 0xff)
		return _wm->findBestColor((color >> 16) & 0xff, (color >> 8) & 0xff, color & 0xff);

	const byte *table = getIndexColorTable();
	return _wm->findBestColor(table[color * 3], table[color * 3 + 1], table[color * 3 + 2]);
}

/**
 * The table that turns a colour index into RGB on a true-colour screen.
 *
 * The Windows players of Director 5 and 6 only load a movie palette into
 * the colour table of a screen that has one (D5: FUN_0043ab50 in the
 * Safecracker player, D6 6.0.2: FUN_004a3158; both skip every device of
 * the direct type).
 * A true-colour screen keeps the table it got at startup, the system
 * palette for Windows (resource SYUT 0xb6), and the stage colour and
 * the fore and back colours of sprites are looked up in it
 * (FUN_00436669). So a movie that uses the Mac system palette shows
 * stage colour 24 as orange there and as magenta on a 256-colour screen.
 */
const byte *DirectorEngine::getIndexColorTable() const {
	if (_pixelformat.bytesPerPixel != 1 && getPlatform() == Common::kPlatformWindows &&
			getVersion() >= 500 && getVersion() < 700)
		return winD5Palette;
	return _currentPalette;
}

/**
 * Turns a color from transformColor() back into a palette index, for
 * returning to Lingo.
 */
uint32 DirectorEngine::reverseTransformColor(uint32 color) {
	if (_pixelformat.bytesPerPixel == 1)
		return color;

	byte r, g, b;
	_pixelformat.colorToRGB(color, r, g, b);

	const byte *table = getIndexColorTable();
	uint32 best = 0;
	uint32 bestDistance = 0xffffffff;
	for (uint32 i = 0; i < 256; i++) {
		int dr = table[i * 3] - r;
		int dg = table[i * 3 + 1] - g;
		int db = table[i * 3 + 2] - b;
		uint32 distance = dr * dr + dg * dg + db * db;
		if (distance < bestDistance) {
			best = i;
			bestDistance = distance;
			if (distance == 0)
				break;
		}
	}

	return best;
}

void DirectorEngine::loadPatterns() {
	for (int i = 0; i < ARRAYSIZE(director3Patterns); i++)
		_director3Patterns.push_back(director3Patterns[i]);

	for (int i = 0; i < ARRAYSIZE(director3QuickDrawPatterns); i++)
		_director3QuickDrawPatterns.push_back(director3QuickDrawPatterns[i]);

	loadBuiltinTiles();
}

// The tiles' colours depend on the version, so this is called again when it changes
void DirectorEngine::loadBuiltinTiles() {
	// BITDDecoder needs this format
	const Graphics::PixelFormat oldFormat = _pixelformat;
	_pixelformat = Graphics::PixelFormat::createFormatCLUT8();

	for (int i = 0; i < ARRAYSIZE(builtinTiles); i++) {
		Common::MemoryReadStream stream(builtinTiles[i].ptr, builtinTiles[i].size);

		auto decoder = new BITDDecoder(builtinTiles[i].w, builtinTiles[i].h, 8, builtinTiles[i].w, macPalette, kFileVer300);
		decoder->loadStream(stream);
		delete _builtinTiles[i].img;
		_builtinTiles[i].img = new Picture(*decoder);
		delete decoder;

		// Every player draws the tiles with their raw indices, whatever the
		// palette of the movie (T_TILE01)
		if (getPlatform() == Common::kPlatformWindows && getVersion() >= 400) {
			byte indices[256] = {};
			if (getVersion() >= 700) {
				for (const auto &entry : winD7TileIndices)
					indices[entry[0]] = entry[1];
			} else {
				for (const auto &entry : winTileIndices)
					indices[entry[0]] = entry[1];
			}

			Graphics::Surface &surface = _builtinTiles[i].img->_surface;
			for (int y = 0; y < surface.h; y++) {
				byte *pixel = (byte *)surface.getBasePtr(0, y);
				for (int x = 0; x < surface.w; x++, pixel++) {
					*pixel = indices[*pixel];
				}
			}
		}

		_builtinTiles[i].rect = Common::Rect(0, 0, builtinTiles[i].w, builtinTiles[i].h);
	}

	if (oldFormat.bytesPerPixel)
		_pixelformat = oldFormat;
}

Graphics::MacPatterns &DirectorEngine::getPatterns() {
	// TOOD: implement switch and other version patterns. (use getVersion());
	return _director3QuickDrawPatterns;
}

Picture *DirectorEngine::getTile(int num) {
	TilePatternEntry *tile = &getCurrentMovie()->getCast()->_tiles[num];

	if (tile->bitmapId.isNull())
		return _builtinTiles[num].img;

	CastMember *member = getCurrentMovie()->getCastMember(tile->bitmapId);

	if (!member) {
		warning("BUILDBOT: DirectorEngine::getTile(%d) VWTL refers to non-existing cast %s", num,
				tile->bitmapId.asString().c_str());

		return _builtinTiles[num].img;
	}

	if (member->_type != kCastBitmap) {
		warning("BUILDBOT: DirectorEngine::getTile(%d) VWTL refers to incorrect cast %s type %s", num,
				tile->bitmapId.asString().c_str(), castType2str(member->_type));

		return _builtinTiles[num].img;
	}

	return ((BitmapCastMember *)member)->_picture;
}

const Common::Rect &DirectorEngine::getTileRect(int num) {
	TilePatternEntry *tile = &getCurrentMovie()->getCast()->_tiles[num];

	if (tile->bitmapId.isNull())
		return _builtinTiles[num].rect;

	return tile->rect;
}

// Director 3 for Windows, BPMC.EXE segment 42:0c98
static void expandWinD3Palette(byte *palette, const byte (*points)[4], int numPoints) {
	int index = 0;
	int color[3] = { 0x7fc0, 0x7fc0, 0x7fc0 };

	for (int i = 0; i < numPoints; i++) {
		int steps = points[i][0] - index;
		for (int c = 0; c < 3; c++) {
			int target = (points[i][c + 1] << 7) + 0x40;
			if (steps > 0) {
				int delta = (target - color[c]) / steps;
				for (int j = 0; j < steps; j++)
					palette[(index + j) * 3 + c] = (color[c] + delta * j) >> 7;
			}
			color[c] = target;
			palette[points[i][0] * 3 + c] = points[i][c + 1];
		}
		index = points[i][0];
	}
}

void DirectorEngine::loadDefaultPalettes() {
	_loadedPalettes[CastMemberID(kClutSystemMac, -1)] = PaletteV4(CastMemberID(kClutSystemMac, -1), macPalette, 256);
	_loadedPalettes[CastMemberID(kClutRainbow, -1)] = PaletteV4(CastMemberID(kClutRainbow, -1), rainbowPalette, 256);
	_loadedPalettes[CastMemberID(kClutGrayscale, -1)] = PaletteV4(CastMemberID(kClutGrayscale, -1), grayscalePalette, 256);
	_loadedPalettes[CastMemberID(kClutPastels, -1)] = PaletteV4(CastMemberID(kClutPastels, -1), pastelsPalette, 256);
	_loadedPalettes[CastMemberID(kClutVivid, -1)] = PaletteV4(CastMemberID(kClutVivid, -1), vividPalette, 256);
	_loadedPalettes[CastMemberID(kClutNTSC, -1)] = PaletteV4(CastMemberID(kClutNTSC, -1), ntscPalette, 256);
	_loadedPalettes[CastMemberID(kClutMetallic, -1)] = PaletteV4(CastMemberID(kClutMetallic, -1), metallicPalette, 256);
	_loadedPalettes[CastMemberID(kClutSystemWin, -1)] = PaletteV4(CastMemberID(kClutSystemWin, -1), winPalette, 256);
	_loadedPalettes[CastMemberID(kClutSystemWinD5, -1)] = PaletteV4(CastMemberID(kClutSystemWinD5, -1), winD5Palette, 256);

	if (getPlatform() == Common::kPlatformWindows && getVersion() < 400) {
		const struct {
			int id;
			const byte (*points)[4];
			int numPoints;
		} winD3Palettes[] = {
			{ kClutSystemMac, winD3MacPoints, ARRAYSIZE(winD3MacPoints) },
			{ kClutRainbow, winD3RainbowPoints, ARRAYSIZE(winD3RainbowPoints) },
			{ kClutGrayscale, winD3GrayscalePoints, ARRAYSIZE(winD3GrayscalePoints) },
			{ kClutPastels, winD3PastelsPoints, ARRAYSIZE(winD3PastelsPoints) },
			{ kClutVivid, winD3VividPoints, ARRAYSIZE(winD3VividPoints) },
			{ kClutNTSC, winD3NTSCPoints, ARRAYSIZE(winD3NTSCPoints) },
			{ kClutMetallic, winD3MetallicPoints, ARRAYSIZE(winD3MetallicPoints) },
		};

		for (int i = 0; i < ARRAYSIZE(winD3Palettes); i++) {
			CastMemberID id(winD3Palettes[i].id, -1);
			expandWinD3Palette(_winD3Palettes[i], winD3Palettes[i].points, winD3Palettes[i].numPoints);
			_loadedPalettes[id] = PaletteV4(id, _winD3Palettes[i], 256);
		}
	}

	_loaded16Palettes[CastMemberID(kClutSystemMac, -1)] = PaletteV4(CastMemberID(kClutSystemMac, -1), mac16Palette, 16);
	_loaded16Palettes[CastMemberID(kClutRainbow, -1)] = PaletteV4(CastMemberID(kClutRainbow, -1), rainbow16Palette, 16);
	_loaded16Palettes[CastMemberID(kClutGrayscale, -1)] = PaletteV4(CastMemberID(kClutGrayscale, -1), grayscale16Palette, 16);
	_loaded16Palettes[CastMemberID(kClutPastels, -1)] = PaletteV4(CastMemberID(kClutPastels, -1), pastels16Palette, 16);
	_loaded16Palettes[CastMemberID(kClutVivid, -1)] = PaletteV4(CastMemberID(kClutVivid, -1), vivid16Palette, 16);
	_loaded16Palettes[CastMemberID(kClutNTSC, -1)] = PaletteV4(CastMemberID(kClutNTSC, -1), ntsc16Palette, 16);
	_loaded16Palettes[CastMemberID(kClutMetallic, -1)] = PaletteV4(CastMemberID(kClutMetallic, -1), metallic16Palette, 16);
	_loaded16Palettes[CastMemberID(kClutSystemWin, -1)] = PaletteV4(CastMemberID(kClutSystemWin, -1), win16Palette, 16);
	_loaded16Palettes[CastMemberID(kClutSystemWinD5, -1)] = PaletteV4(CastMemberID(kClutSystemWinD5, -1), winD516Palette, 16);

	_loaded4Palette = PaletteV4(CastMemberID(kClutGrayscale, -1), grayscale4Palette, 4);
}

PaletteV4 *DirectorEngine::getPalette(CastMemberID id) {
	if (id.isNull())
		return nullptr;

	// Reference to internal palettes
	if (id.member < 0)
		id.castLib = -1; // Ensure we use the default palette set

	if (!_loadedPalettes.contains(id)) {
		warning("DirectorEngine::getPalette(): Palette %s not found, hash %x", id.asString().c_str(), id.hash());
		return nullptr;
	}

	return &_loadedPalettes[id];
}

bool DirectorEngine::hasPalette(CastMemberID id) {
	// Reference to internal palettes
	if (id.member < 0)
		id.castLib = -1; // Ensure we use the default palette set

	return _loadedPalettes.contains(id);
}

void DirectorEngine::addPalette(CastMemberID &id, const byte *palette, int length, const Common::Array<byte> &low) {
	if (id.castLib < 0) {
		warning("DirectorEngine::addPalette(): Negative cast library ids reserved for default palettes");
		return;
	} else if (_loadedPalettes.contains(id)) {
		delete[] _loadedPalettes[id].palette;
	}

	debugC(3, kDebugLoading, "DirectorEngine::addPalette(): Registered palette %s of size %d, hash: %x", id.asString().c_str(), length, id.hash());
	byte *palCopy = new byte[length * 3]; // freed by clearPalettes()
	memcpy(palCopy, palette, length * 3);

	_loadedPalettes[id] = PaletteV4(id, palCopy, length);
	_loadedPalettes[id].low = low;
}

// Setting the colorDepth really switches the monitor on the Mac. Note if it
// has 16 colors for the palette that is about to be shown.
void DirectorEngine::updateScreenDepth(const PaletteV4 *pal) {
	_is16ColorScreen = pal && pal->length == 16 && _colorDepth == 4 && getPlatform() == Common::kPlatformMacintosh && getVersion() < 400;
}

bool DirectorEngine::setPalette(const CastMemberID &id) {
	if (id.isNull()) {
		// Palette id of 0 is unused
		return false;
	}

	PaletteV4 *pal = getPalette(id);
	if (!pal)
		return false;
	debugC(5, kDebugImages, "DirectorEngine::setPalettes(): setting palette %d, %d", id.member, id.castLib);

	updateScreenDepth(pal);
	setPalette(pal->palette, pal->length);
	if (pal->low.size() == (uint)pal->length * 3)
		memcpy(_currentPaletteLow, pal->low.data(), MIN<uint>(pal->low.size(), 768));
	return true;
}

namespace {

struct InverseBox {
	byte index;
	bool active;
	bool faceActive[6];	// rMin, rMax, gMin, gMax, bMin, bMax
	byte face[6];
};

byte inverseCell(byte c) {
	return MIN(c + 4, 255) >> 3;
}

bool claimInverseCells(Common::Array<byte> &table, Common::Array<bool> &claimed, byte index, int r0, int r1, int g0, int g1, int b0, int b1) {
	bool got = false;
	for (int r = r0; r <= r1; r++)
		for (int g = g0; g <= g1; g++)
			for (int b = b0; b <= b1; b++) {
				int k = (r << 10) | (g << 5) | b;
				if (!claimed[k]) {
					claimed[k] = true;
					table[k] = index;
					got = true;
				}
			}
	return got;
}


// The points of an oval as Windows Director plots them: one every 4 degrees,
// clockwise from the top, around the box with the bottom and right edges
// pulled in by shrink pixels. inset shrinks both radii.
void windowsOvalPoints(const Common::Rect &rect, int shrink, int inset, Common::Array<Common::Point> &points) {
	double rx = (rect.right - shrink - rect.left) * 0.5;
	double ry = (rect.bottom - shrink - rect.top) * 0.5;
	double cx = rect.left + rx;
	double cy = rect.top + ry;
	rx -= inset;
	ry -= inset;
	for (int a = 0; a <= 360; a += 4) {
		int q = a % 90;
		// Director's x87 table has sin 30 and cos 60 at exactly 0.5; a point
		// can land on a .5 there
		double s = q == 30 ? 0.5 : q ? sin(q * M_PI / 180.0) : 0.0;
		double c = q == 60 ? 0.5 : q ? cos(q * M_PI / 180.0) : 1.0;
		double sn, cs;
		switch (a / 90 % 4) {
		case 0: sn = s; cs = c; break;
		case 1: sn = c; cs = -s; break;
		case 2: sn = -s; cs = -c; break;
		default: sn = -c; cs = s; break;
		}
		points.push_back(Common::Point((int)(sn * rx + cx + 0.5), (int)(cy - cs * ry + 0.5)));
	}
}

// Rounds num / den (den > 0) to the nearest integer; up decides the halves
int roundWindowsLine(int num, int den, bool up) {
	int q = num >= 0 ? num / den : -((-num + den - 1) / den);
	int rem2 = 2 * (num - q * den);
	if (rem2 > den || (rem2 == den && up))
		q++;
	return q;
}

// Fills polygons like GDI does. In alternate mode a span starts at the first
// pixel at or right of an edge and ends before the first one at or right of
// the next. In winding mode (only used for convex shapes here) GDI steps
// each edge as it draws a line from its upper end, and on each row the edge
// stands at the last pixel the line puts there. Either way a span takes in
// its left edge but not its right one, and an edge's lower end is left out
// (T_SPRT18, Win D4 projector).
void fillWindowsPolygons(Graphics::Primitives &primitives, const Common::Array<Common::Point> *polys, int numPolys, uint32 color, void *data, bool winding = false) {
	bool lineEdges = winding;
	int yMin = polys[0][0].y, yMax = yMin;
	for (int i = 0; i < numPolys; i++)
		for (auto &pt : polys[i]) {
			yMin = MIN<int>(yMin, pt.y);
			yMax = MAX<int>(yMax, pt.y);
		}
	if (yMax <= yMin)
		return;
	Common::Array<Common::Array<int> > rows(yMax - yMin);
	for (int i = 0; i < numPolys; i++) {
		const Common::Array<Common::Point> &p = polys[i];
		for (uint j = 0; j < p.size(); j++) {
			Common::Point a = p[j];
			Common::Point b = p[(j + 1) % p.size()];
			if (a.y == b.y)
				continue;
			if (b.y < a.y)
				SWAP(a, b);
			int dx = b.x - a.x, dy = b.y - a.y;
			int adx = ABS(dx);
			if (!lineEdges) {
				for (int k = 0; k < dy; k++)
					rows[a.y + k - yMin].push_back(a.x + (dx * k + (dx > 0 ? dy - 1 : 0)) / dy);
			} else if (adx >= dy) {
				// Several pixels a row: keep the last one of each row
				int last = a.x, row = 0;
				for (int k = 0; k <= adx; k++) {
					int y = roundWindowsLine(dy * k, adx, true);
					if (y != row) {
						rows[a.y + row - yMin].push_back(last);
						row = y;
						if (row >= dy)
							break;
					}
					last = a.x + (dx > 0 ? k : -k);
				}
			} else {
				for (int k = 0; k < dy; k++)
					rows[a.y + k - yMin].push_back(a.x + roundWindowsLine(dx * k, dy, dx > 0));
			}
		}
	}
	for (int y = yMin; y < yMax; y++) {
		Common::Array<int> &xs = rows[y - yMin];
		Common::sort(xs.begin(), xs.end());
		for (uint j = 0; j + 1 < xs.size(); j += 2)
			if (xs[j] < xs[j + 1])
				primitives.drawHLine(xs[j], xs[j + 1] - 1, y, color, data);
	}
}

// A line as the Windows GDI draws it with a one pixel pen, from a to b without
// b: it steps from the upper end, and a halfway minor coordinate goes the way
// the line heads. With halvesBack it goes up or left instead, as in the lines
// that Director 7 and later draw straight to the screen (T_SHPW01, T_SHPW02).
void drawWindowsLine(Graphics::Primitives &primitives, Common::Point a, Common::Point b, uint32 color, void *data, bool halvesBack = false) {
	Common::Point end = b;
	if (b.y < a.y)
		SWAP(a, b);
	int dx = b.x - a.x, dy = b.y - a.y;
	int adx = ABS(dx), ady = ABS(dy);
	int n = MAX(adx, ady);
	for (int i = 0; i <= n; i++) {
		Common::Point p;
		if (adx >= ady) {
			p.x = a.x + (dx > 0 ? i : -i);
			p.y = a.y + (adx ? roundWindowsLine(dy * i, adx, dy > 0 && !halvesBack) : 0);
		} else {
			p.y = a.y + i;
			p.x = a.x + roundWindowsLine(dx * i, ady, dx > 0 && !halvesBack);
		}
		if (p != end)
			primitives.drawPoint(p.x, p.y, color, data);
	}
}

// Sine and cosine of 0 to 90 degrees as Windows Director's table holds them
void windowsSinCos(int deg, double &s, double &c) {
	s = deg == 30 ? 0.5 : deg == 90 ? 1.0 : deg ? sin(deg * M_PI / 180.0) : 0.0;
	c = deg == 60 ? 0.5 : deg == 90 ? 0.0 : deg ? cos(deg * M_PI / 180.0) : 1.0;
}

/**
 * The outline of a round rectangle as Windows Director plots it (sc_eng.exe
 * FUN_00488aa0, FUN_004893c0): a quarter oval of ovalWidth by ovalHeight in
 * each corner, 4 degrees a step, clockwise from the middle of the right side,
 * and a last point back there. inset pulls the corner ovals in by that much
 * around the same centres, which gives the inner edge of a thick frame; when
 * the corners are no bigger than twice the inset, that edge is the box inset
 * instead.
 */
void windowsRoundRectPoints(int left, int top, int right, int bottom, int ovalWidth, int ovalHeight, Common::Point inset, Common::Array<Common::Point> &points) {
	if (inset.x * 2 >= ovalWidth || inset.y * 2 >= ovalHeight) {
		points.push_back(Common::Point(right - inset.x, bottom - inset.y));
		points.push_back(Common::Point(left + inset.x, bottom - inset.y));
		points.push_back(Common::Point(left + inset.x, top + inset.y));
		points.push_back(Common::Point(right - inset.x, top + inset.y));
		points.push_back(Common::Point(right - inset.x, bottom - inset.y));
		return;
	}
	double rw = ovalWidth * 0.5, rh = ovalHeight * 0.5;
	double cxR = right - rw, cxL = left + rw;
	double cyB = bottom - rh, cyT = top + rh;
	double rx = rw - inset.x, ry = rh - inset.y;
	auto pt = [](double x, double y) {
		return Common::Point((int)(x + 0.5), (int)(y + 0.5));
	};
	for (int q = 0; q < 4; q++) {
		for (int a = 0; a <= 90; a = a == 88 ? 90 : a + 4) {
			double s, c;
			windowsSinCos(a, s, c);
			switch (q) {
			case 0: points.push_back(pt(cxR + rx * c, cyB + ry * s)); break;
			case 1: points.push_back(pt(cxL - rx * s, cyB + ry * c)); break;
			case 2: points.push_back(pt(cxL - rx * c, cyT - ry * s)); break;
			default: points.push_back(pt(cxR + rx * s, cyT - ry * c)); break;
			}
			if (a == 90)
				break;
		}
	}
	points.push_back(Common::Point((int)(cxR + rx + 0.5), (int)(cyB + 0.5)));
}

void drawWindowsPolyline(Graphics::Primitives &primitives, const Common::Array<Common::Point> &points, uint32 color, void *data) {
	for (uint i = 0; i + 1 < points.size(); i++)
		drawWindowsLine(primitives, points[i], points[i + 1], color, data);
}

/**
 * A line as Windows Director draws it with a square pen hanging below and
 * right of the points (sc_eng.exe FUN_0043b000). A one pixel pen is a GDI
 * line that includes its end; a thicker one fills the outline the pen sweeps
 * from a to b.
 */
void drawWindowsPenLine(Graphics::Primitives &primitives, Common::Point a, Common::Point b, int penSize, uint32 color, void *data) {
	if (penSize <= 0)
		return;
	if (penSize == 1) {
		drawWindowsLine(primitives, a, b, color, data);
		primitives.drawPoint(b.x, b.y, color, data);
		return;
	}
	if (a.y > b.y)
		SWAP(a, b);
	int p = penSize;
	Common::Array<Common::Point> poly;
	if (b.x >= a.x) {
		poly.push_back(Common::Point(a.x, a.y));
		poly.push_back(Common::Point(a.x + p, a.y));
		poly.push_back(Common::Point(b.x + p, b.y));
		poly.push_back(Common::Point(b.x + p, b.y + p));
		poly.push_back(Common::Point(b.x, b.y + p));
		poly.push_back(Common::Point(a.x, a.y + p));
	} else {
		poly.push_back(Common::Point(a.x, a.y));
		poly.push_back(Common::Point(a.x + p, a.y));
		poly.push_back(Common::Point(a.x + p, a.y + p));
		poly.push_back(Common::Point(b.x + p, b.y + p));
		poly.push_back(Common::Point(b.x, b.y + p));
		poly.push_back(Common::Point(b.x, b.y));
	}
	fillWindowsPolygons(primitives, &poly, 1, color, data, true);
}

/**
 * A rectangle frame as Windows Director draws it (sc_eng.exe FUN_00423620):
 * a one pixel pen draws GDI lines round the box, a thicker one fills four
 * rectangles, top and bottom across the box and the two sides between them.
 * Nothing keeps the sides inside a box narrower than two pens.
 */
void fillWindowsRect(Graphics::Primitives &primitives, int l, int t, int r, int b, uint32 color, void *data) {
	for (int y = t; y < b; y++)
		if (l < r)
			primitives.drawHLine(l, r - 1, y, color, data);
}

void drawWindowsFrameRect(Graphics::Primitives &primitives, const Common::Rect &r, int penSize, uint32 color, void *data) {
	if (penSize <= 0 || r.isEmpty())
		return;
	auto fill = [&](int l, int t, int rr, int b) {
		fillWindowsRect(primitives, l, t, rr, b, color, data);
	};
	if (penSize == 1) {
		fill(r.left, r.top, r.right, r.top + 1);
		fill(r.left, r.bottom - 1, r.right, r.bottom);
		fill(r.left, r.top + 1, r.left + 1, r.bottom - 1);
		fill(r.right - 1, r.top + 1, r.right, r.bottom - 1);
		return;
	}
	int p = penSize;
	fill(r.left, r.top, r.right, r.top + p);
	fill(r.left, r.top + p, r.left + p, r.bottom - p);
	fill(r.left, r.bottom - p, r.right, r.bottom);
	fill(r.right - p, r.top + p, r.right, r.bottom - p);
}

/**
 * The span of one row of a Mac oval, stepped from row to row the way
 * QuickDraw does it. Both edges start at the middle of the oval box and move
 * out or in by half a pixel at a time, until the area swept so far, scaled by
 * the squared aspect ratio, reaches the target for that row. That target is
 * the squared half height minus the squared distance of the row's centre
 * from the middle, in doubled units. All arithmetic is done in 16.16 and
 * 32.32 fixed point, wrapping as the 68k registers would.
 */
struct MacOvalScan {
	int top = 0;
	int bottom = 0;
	int rowCounter = 0;
	int32 target = 0;
	uint64 area = 0;
	uint64 areaStep = 0;
	uint64 areaStepInc = 0;
	int32 left = 0;		// 16.16
	int32 right = 0;	// 16.16, exclusive

	void init(const Common::Rect &r, int ovalWidth, int ovalHeight) {
		top = r.top;
		bottom = r.bottom;
		ovalWidth = CLIP<int>(ovalWidth, 0, r.width());
		ovalHeight = CLIP<int>(ovalHeight, 0, r.height());
		left = (int32)((uint32)r.left << 16) + ovalWidth * 0x8000;
		right = (int32)((uint32)r.right << 16) - ovalWidth * 0x8000 + 0x8000;
		rowCounter = 1 - ovalHeight;
		target = 2 * ovalHeight - 1;
		area = 0;
		// Height over width in 16.16, rounded towards zero; division by
		// zero gives the largest positive value
		uint32 ratio;
		if (ovalWidth == 0)
			ratio = 0x7fffffff;
		else
			ratio = (uint32)(((int64)ovalHeight << 16) / ovalWidth);
		areaStep = (uint64)ratio * ratio;
		areaStepInc = areaStep * 2;
	}

	int32 areaInt() const { return (int32)(uint32)(area >> 32); }

	// Moves the span to row y, if y lies within the oval
	void bump(int y) {
		if (y < top || y >= bottom)
			return;
		int counter = rowCounter;
		rowCounter += 2;
		// Guard against a degenerate oval that would never settle
		int guard = 0x20000;
		while (areaInt() < target && guard-- > 0) {
			right += 0x8000;
			left -= 0x8000;
			area += areaStep;
			areaStep += areaStepInc;
		}
		while (areaInt() > target && guard-- > 0) {
			right -= 0x8000;
			left += 0x8000;
			areaStep -= areaStepInc;
			area -= areaStep;
		}
		target -= 4 * (counter + 1);
	}

	int leftInt() const { return left >> 16; }
	int rightInt() const { return right >> 16; }
};

void drawMacSpan(Graphics::Primitives &primitives, const Common::Rect &clip, int x1, int x2, int y, uint32 color, void *data) {
	x1 = MAX<int>(x1, clip.left);
	x2 = MIN<int>(x2, clip.right);
	for (int x = x1; x < x2; x++)
		primitives.drawPoint(x, y, color, data);
}

/**
 * Paints or frames a rectangle, round rectangle or oval as QuickDraw does.
 * ovalWidth/ovalHeight are the corner oval's diameters: 0 for a rectangle,
 * the box size for an oval. A frame (penSize > 0) is the shape minus the same
 * shape on the box inset by the pen, with corner ovals 2 * penSize smaller;
 * when that inset box is empty the whole shape is painted. Rows of a round
 * rectangle's straight sides reuse the span of the last corner row.
 */
void drawMacArcShape(Graphics::Primitives &primitives, const Common::Rect &r, int ovalWidth, int ovalHeight, int penSize, uint32 color, void *data) {
	if (r.isEmpty())
		return;

	MacOvalScan outer, inner;
	outer.init(r, ovalWidth, ovalHeight);
	int sideTop = r.top + (ovalHeight >> 1);
	int sideBottom = sideTop + r.height() - ovalHeight;

	bool hollow = false;
	if (penSize > 0 && r.left + penSize < r.right - penSize && r.top + penSize < r.bottom - penSize) {
		hollow = true;
		inner.init(Common::Rect(r.left + penSize, r.top + penSize, r.right - penSize, r.bottom - penSize),
			ovalWidth - 2 * penSize, ovalHeight - 2 * penSize);
	}

	for (int y = r.top; y < r.bottom; y++) {
		if (y < sideTop || y >= sideBottom) {
			outer.bump(y);
			if (hollow)
				inner.bump(y);
		}
		if (hollow && y >= inner.top && y < inner.bottom) {
			drawMacSpan(primitives, r, outer.leftInt(), inner.leftInt(), y, color, data);
			drawMacSpan(primitives, r, inner.rightInt(), outer.rightInt(), y, color, data);
		} else {
			drawMacSpan(primitives, r, outer.leftInt(), outer.rightInt(), y, color, data);
		}
	}
}

/**
 * A QuickDraw line from a to b drawn with a square pen of penSize. The pen
 * hangs below and to the right of the points, so the line covers the box of
 * both points grown by the pen. Straight lines fill that box. A slanted line
 * is one span per row whose edges move by the slope (dh/dv in 16.16, rounded
 * towards zero) each row, set up so that the pen's corners touch both points.
 */
void drawMacLine(Graphics::Primitives &primitives, Common::Point a, Common::Point b, int penSize, uint32 color, void *data) {
	if (penSize <= 0)
		return;
	Common::Rect box(MIN(a.x, b.x), MIN(a.y, b.y), MAX(a.x, b.x) + penSize, MAX(a.y, b.y) + penSize);
	if (a.x == b.x || a.y == b.y) {
		for (int y = box.top; y < box.bottom; y++)
			drawMacSpan(primitives, box, box.left, box.right, y, color, data);
		return;
	}
	if (a.y > b.y)
		SWAP(a, b);

	int32 slope = (int32)(((int64)(b.x - a.x) << 16) / (b.y - a.y));
	int32 drift = penSize * slope;
	int32 left = (int32)((uint32)a.x << 16) + 0x8000;
	int32 right = left + (int32)((uint32)penSize << 16);
	left += slope >> 1;
	right += slope >> 1;
	if (slope >= 0) {
		left -= drift;
		if (slope < 0x10000)
			left += slope;
		else
			right -= 0x10000;
	} else {
		right -= drift;
		if (slope < -0x10000)
			left += 0x10000;
		else
			right += slope;
	}

	for (int y = box.top; y < box.bottom; y++) {
		drawMacSpan(primitives, box, left >> 16, right >> 16, y, color, data);
		left += slope;
		right += slope;
	}
}

} // End of anonymous namespace

/**
 * QuickDraw's PaintOval, or FrameOval with a pen of one pixel.
 */
void drawMacOval(Graphics::Primitives &primitives, const Common::Rect &rect, bool filled, uint32 color, void *data) {
	drawMacArcShape(primitives, rect, rect.width(), rect.height(), filled ? 0 : 1, color, data);
}

/**
 * QuickDraw's PaintRoundRect, or FrameRoundRect with a pen of one pixel.
 */
void drawMacRoundRect(Graphics::Primitives &primitives, const Common::Rect &rect, int ovalWidth, int ovalHeight, bool filled, uint32 color, void *data) {
	drawMacArcShape(primitives, rect, ovalWidth, ovalHeight, filled ? 0 : 1, color, data);
}

/**
 * A round rectangle as Windows Director draws it (sc_eng.exe FUN_0048d630).
 * Both corner sizes are kept below the box size. A one pixel frame is a
 * polyline through the points of the box made a pixel smaller, a thicker one
 * the ring between the points of the box and those pulled in by the pen. When
 * the pen covers the box, GDI's RoundRect fills it instead. A fill is a
 * polygon of the points of the box made a pixel smaller.
 */
void drawWindowsRoundRect(Graphics::Primitives &primitives, const Common::Rect &r, int ovalWidth, int ovalHeight, int penSize, uint32 color, void *data) {
	if (r.width() < 1 || r.height() < 1)
		return;
	int ow = (ovalWidth <= 0 || ovalWidth > r.width() - 1) ? r.width() - 1 : ovalWidth;
	int oh = (ovalHeight <= 0 || ovalHeight > r.height() - 1) ? r.height() - 1 : ovalHeight;
	Common::Array<Common::Point> polys[2];
	if (penSize == 1) {
		windowsRoundRectPoints(r.left, r.top, r.right - 1, r.bottom - 1, ow, oh, Common::Point(0, 0), polys[0]);
		drawWindowsPolyline(primitives, polys[0], color, data);
		return;
	}
	if (penSize <= 0) {
		windowsRoundRectPoints(r.left, r.top, r.right, r.bottom, ow, oh, Common::Point(0, 0), polys[0]);
		fillWindowsPolygons(primitives, polys, 1, color, data);
		return;
	}
	if (r.width() - 1 < 2 * penSize || r.height() - 1 < 2 * penSize) {
		// GDI's RoundRect on the box a pixel smaller, without a pen
		windowsRoundRectPoints(r.left, r.top, r.right - 2, r.bottom - 2, MIN(ow, r.width() - 2), MIN(oh, r.height() - 2), Common::Point(0, 0), polys[0]);
		fillWindowsPolygons(primitives, polys, 1, color, data);
		return;
	}
	windowsRoundRectPoints(r.left, r.top, r.right, r.bottom, ow, oh, Common::Point(0, 0), polys[0]);
	windowsRoundRectPoints(r.left, r.top, r.right, r.bottom, ow, oh, Common::Point(penSize, penSize), polys[1]);
	fillWindowsPolygons(primitives, polys, 2, color, data);
}

/**
 * Draws an oval as Windows Director does (sc_eng.exe FUN_00439f20). A filled
 * oval is a polygon of the 4-degree points and gets no frame. A frame one
 * pixel thick is a polyline through the points of a box one pixel smaller, a
 * thicker one the ring between the points and a second set inset by the line
 * size. Neither matches QuickDraw's ovals: a 60x60 oval covers 59x59 pixels.
 */
void drawWindowsOval(Graphics::Primitives &primitives, const Common::Rect &rect, int lineSize, bool filled, uint32 color, void *data) {
	if (rect.width() < 2 || rect.height() < 2)
		return;
	Common::Array<Common::Point> polys[2];
	// D7 fills the whole box
	const int less = g_director->getVersion() >= 700 ? 0 : 1;
	if (filled) {
		windowsOvalPoints(rect, less, 0, polys[0]);
		fillWindowsPolygons(primitives, polys, 1, color, data);
		return;
	}
	if (lineSize <= 0)
		return;
	if (lineSize == 1) {
		windowsOvalPoints(rect, less + 1, 0, polys[0]);
		for (uint i = 0; i + 1 < polys[0].size(); i++)
			drawWindowsLine(primitives, polys[0][i], polys[0][i + 1], color, data);
		return;
	}
	if (rect.width() - 1 < lineSize * 2 || rect.height() - 1 < lineSize * 2) {
		// GDI's Ellipse on the box a pixel smaller, which without a pen
		// fills one pixel less again
		windowsOvalPoints(Common::Rect(rect.left, rect.top, rect.right - 1, rect.bottom - 1), 1, 0, polys[0]);
		fillWindowsPolygons(primitives, polys, 1, color, data);
		return;
	}
	windowsOvalPoints(rect, less, 0, polys[0]);
	windowsOvalPoints(rect, less, lineSize, polys[1]);
	fillWindowsPolygons(primitives, polys, 2, color, data);
}

/**
 * The colour nearest to an RGB value, as Windows Director picks it for
 * blend ink in 8-bit: a 32x32x32 table, where every palette entry claims
 * its own cell and then grows a box one cell a round, taking the cells
 * nobody owns yet. Black seeds first, then white, then the rest in palette
 * order, so a tie goes to the earlier (brighter) entry. sc_eng.exe (D5)
 * FUN_0042a540; the colours match the Win D4 projector (T_SPRT17).
 *
 * The imaging library of Director 7 builds the table the same way, but it
 * truncates a colour to its cell instead of rounding, seeds in plain
 * palette order and grows a box for a colour whose cell was taken too
 * (Mac D7 projector of Bad Milk, IML FUN_10026598; the result is the
 * table in the memory of the running projector).
 */
static void buildInverseTable(Common::Array<byte> &table, const byte *pal, int n, bool iml = false) {
	table.resize(32768);
	Common::Array<bool> claimed(32768, false);
	Common::Array<InverseBox> boxes;

	auto seed = [&](int i) {
		byte cr = iml ? pal[i * 3] >> 3 : inverseCell(pal[i * 3]);
		byte cg = iml ? pal[i * 3 + 1] >> 3 : inverseCell(pal[i * 3 + 1]);
		byte cb = iml ? pal[i * 3 + 2] >> 3 : inverseCell(pal[i * 3 + 2]);
		if (!claimInverseCells(table, claimed, i, cr, cr, cg, cg, cb, cb) && !iml)
			return false;
		InverseBox box;
		box.index = i;
		box.active = true;
		for (int f = 0; f < 6; f++)
			box.faceActive[f] = true;
		box.face[0] = box.face[1] = cr;
		box.face[2] = box.face[3] = cg;
		box.face[4] = box.face[5] = cb;
		boxes.push_back(box);
		return true;
	};

	if (iml) {
		for (int i = 0; i < n; i++)
			seed(i);
	} else {
		bool lastSeeded = seed(n - 1);
		InverseBox last;
		if (lastSeeded) {
			last = boxes.back();
			boxes.pop_back();
		}
		seed(0);
		for (int i = 1; i < n - 1; i++)
			seed(i);
		if (lastSeeded)
			boxes.push_back(last);
	}

	bool grew = true;
	while (grew) {
		grew = false;
		for (auto &box : boxes) {
			if (!box.active)
				continue;
			for (int f = 0; f < 6; f++) {
				if (!box.faceActive[f])
					continue;
				if (f % 2 == 0) {
					if (box.face[f] == 0)
						box.faceActive[f] = false;
					else
						box.face[f]--;
				} else {
					if (box.face[f] == 31)
						box.faceActive[f] = false;
					else
						box.face[f]++;
				}
			}
			const byte *c = box.face;
			bool any = false;
			for (int f = 0; f < 6; f++) {
				if (!box.faceActive[f])
					continue;
				int lo[3] = { c[0], c[2], c[4] };
				int hi[3] = { c[1], c[3], c[5] };
				lo[f / 2] = hi[f / 2] = c[f];
				if (claimInverseCells(table, claimed, box.index, lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]))
					any = true;
				else
					box.faceActive[f] = false;
			}
			if (any)
				grew = true;
			else
				box.active = false;
		}
	}
	if (iml) {
		// Black and white keep their corners when they are the first
		// and the last colour, whichever way round
		if (!pal[0] && !pal[1] && !pal[2]) {
			table[0] = 0;
			table[0x7fff] = n - 1;
		} else if (pal[0] == 0xff && pal[1] == 0xff && pal[2] == 0xff) {
			table[0] = n - 1;
			table[0x7fff] = 0;
		}
		return;
	}
	table[0] = n - 1;
	table[0x7fff] = 0;
}

/**
 * The inverse table of Director 7's imaging library for any palette. On
 * Windows the library keeps its palettes the other way round (Iml32.dll of
 * Director 8.5, 0x6903aa80).
 */
void buildImagingInverseTable(Common::Array<byte> &table, const byte *pal, int n) {
	if (g_director->getPlatform() != Common::kPlatformWindows) {
		buildInverseTable(table, pal, n, true);
		return;
	}
	Common::Array<byte> reversed(n * 3);
	for (int i = 0; i < n; i++)
		memcpy(&reversed[i * 3], pal + (n - 1 - i) * 3, 3);
	buildInverseTable(table, reversed.data(), n, true);
	for (auto &index : table)
		index = n - 1 - index;
}

/**
 * QuickDraw's inverse colour table with the usual 4 bits per channel: every
 * palette entry claims its own cell and the free cells fill outwards from
 * there. The first and the last entry, normally white and black, go in
 * before the others, so that an equal colour elsewhere in the palette never
 * takes their cells. This gives the same 4096 entries as the table the Mac
 * builds for a palette of The Seven Colors.
 */
static void buildMacInverseTable(Common::Array<byte> &table, const byte *pal, int n) {
	table.resize(4096);
	Common::Array<bool> claimed(4096, false);
	Common::Array<uint16> queue;
	queue.reserve(4096);

	auto claim = [&](int cell, byte index) {
		if (claimed[cell])
			return;
		claimed[cell] = true;
		table[cell] = index;
		queue.push_back(cell);
	};

	auto seed = [&](int i) {
		claim(((pal[i * 3] >> 4) << 8) | ((pal[i * 3 + 1] >> 4) << 4) | (pal[i * 3 + 2] >> 4), i);
	};
	seed(0);
	seed(n - 1);
	for (int i = 1; i < n - 1; i++)
		seed(i);

	for (uint i = 0; i < queue.size(); i++) {
		int cell = queue[i];
		byte index = table[cell];
		// Blue first, then green, then red, as QuickDraw does
		for (int shift = 0; shift <= 8; shift += 4) {
			int level = (cell >> shift) & 0xf;
			if (level < 0xf)
				claim(cell + (1 << shift), index);
			if (level > 0)
				claim(cell - (1 << shift), index);
		}
	}
}

// The pin modes clamp to the port's opColor, not to a fixed white or black.
// Director sets it before it draws: white for add pin, black for subtract
// pin (Mac D4 player, the two OpColor calls on inks 33 and 35). QuickDraw
// turns a zero component of the opColor into 1.
static const uint16 kMacAddPinOpColor = 0xffff;
static const uint16 kMacSubPinOpColor = 0x0001;

// One channel of a QuickDraw arithmetic mode. QuickDraw works on the
// 16-bit components of the colour table, so a sum or difference that wraps
// carries into the bits we keep.
static inline uint16 macArithmeticInk(InkType ink, uint16 src, uint16 dst) {
	switch (ink) {
	case kInkTypeAddPin: {
		// Pinned on a carry or when the sum is above the opColor
		uint32 sum = dst + src;
		return sum > kMacAddPinOpColor ? kMacAddPinOpColor : sum;
	}
	case kInkTypeAdd:
		return dst + src;
	case kInkTypeSubPin: {
		// Pinned on a borrow or when the difference is below the opColor
		int32 diff = dst - src;
		return diff < kMacSubPinOpColor ? kMacSubPinOpColor : diff;
	}
	case kInkTypeLight:
		return MAX(src, dst);
	case kInkTypeSub:
		return dst - src;
	case kInkTypeDark:
		return MIN(src, dst);
	default:
		return dst;
	}
}

/**
 * In 8-bit, Mac Director leaves the arithmetic inks and blends to
 * QuickDraw, which looks the result up in its inverse colour table. That
 * is often not the nearest colour. Checked against the D3 projector, the
 * D4 projector and Director 5.0; the Director 6.0.2 projector of Meister
 * Zufall still calls CopyBits with these modes (FUN_10083b94). Director 7
 * blends by itself, see applyMacBlend(); its arithmetic inks have not
 * been compared yet.
 */
bool DirectorEngine::hasMacArithmeticInks() const {
	return _pixelformat.bytesPerPixel == 1 && getPlatform() == Common::kPlatformMacintosh && _currentPaletteLength >= 2;
}

/**
 * Whether inks work on 8-bit indices the way the Windows D4 and D5 players do it.
 */
bool DirectorEngine::hasWindowsD4Inks() const {
	return _pixelformat.bytesPerPixel == 1 && getPlatform() == Common::kPlatformWindows &&
		getVersion() >= 400 && getVersion() < 600;
}

// Takes palette indices, as the window manager's copy of the palette may be
// gamma corrected, and QuickDraw calculates with the original colours.
byte DirectorEngine::applyMacArithmeticInk(InkType ink, byte src, byte dst) {
	if (_macInverseTable.empty())
		buildMacInverseTable(_macInverseTable, _currentPalette, _currentPaletteLength);

	int cell = 0;
	for (int i = 0; i < 3; i++)
		cell = (cell << 4) | (macArithmeticInk(ink, macColor16(src * 3 + i), macColor16(dst * 3 + i)) >> 12);
	return _macInverseTable[cell];
}

/**
 * The palette index QuickDraw draws a colour in, without dithering.
 */
byte DirectorEngine::findMacColorIndex(byte r, byte g, byte b) {
	if (_macInverseTable.empty())
		buildMacInverseTable(_macInverseTable, _currentPalette, _currentPaletteLength);

	return _macInverseTable[((r >> 4) << 8) | (g & 0xf0) | (b >> 4)];
}

/**
 * The inks of a coloured 8-bit bitmap sprite on the Mac. Director leaves the
 * colouring to CopyBits, and every pixel takes part in it, not only black
 * and white. The inks that leave part of the stage alone mix the palette
 * indices bit by bit. Copy, not copy and matte mix the RGB components and
 * look the result up in the inverse table.
 * Measured with the Director 3 player of the ClarisWorks Tour, whose lesson
 * names are bitmaps in a colour other than black, and a D4.0.4 projector.
 */
byte DirectorEngine::applyMacColoredInk(InkType ink, byte src, byte dst, byte foreColor, byte backColor) {
	switch (ink) {
	case kInkTypeTransparent:
		return (src & foreColor) | (~src & dst);
	case kInkTypeNotTrans:
		return (~src & foreColor) | (src & dst);
	case kInkTypeGhost:
		return (src & backColor) | (~src & dst);
	case kInkTypeNotGhost:
		return (~src & backColor) | (src & dst);
	default:
		break;
	}

	if (ink == kInkTypeNotCopy)
		SWAP(foreColor, backColor);

	// Black and white become exactly the two colours
	if (src == 0xff)
		return foreColor;
	if (src == 0)
		return backColor;

	if (_macInverseTable.empty())
		buildMacInverseTable(_macInverseTable, _currentPalette, _currentPaletteLength);

	int32 mix[3];
	int cell = 0;
	for (int i = 0; i < 3; i++) {
		uint32 s = macColor16(src * 3 + i);
		mix[i] = (s & macColor16(backColor * 3 + i)) | (~s & macColor16(foreColor * 3 + i) & 0xffff);
		cell = (cell << 4) | (mix[i] >> 12);
	}

	// Unlike the arithmetic modes, Color2Index also looks at the other
	// palette entries with the same top bits and takes the best of them
	byte best = _macInverseTable[cell];
	int32 bestDiff = 0x10000;
	auto consider = [&](int index) {
		int32 diff = 0;
		for (int i = 0; i < 3; i++) {
			int32 c = macColor16(index * 3 + i);
			if ((c >> 12) != (int32)(macColor16(_macInverseTable[cell] * 3 + i) >> 12))
				return;
			diff = MAX<int32>(diff, ABS(c - mix[i]));
		}
		if (diff < bestDiff) {
			bestDiff = diff;
			best = index;
		}
	};
	consider(best);
	for (int i = 0; i < (int)_currentPaletteLength; i++)
		consider(i);
	return best;
}

/**
 * The blend of Mac Director before version 7 in 8-bit is QuickDraw's blend
 * mode. Director sets the opColor to the sprite's share as a grey,
 * (255 - blend) * 0x101 (Mac D4 player, 0x5dde2; it means to turn 0x8080
 * into 0x8000, but compares the sign-extended word and never does. The
 * D6 player has the same code with the same slip, FUN_10072a8c).
 * QuickDraw turns a zero weight into 1, averages the 16-bit components of
 * the colour table and looks the top bits up in the inverse table.
 * Director 3 has no blend amount: its blend ink weighs the sprite 0x8080,
 * which is a blend of 127 here (The Seven Colors projector, measured).
 * Director 2 weighs it 0x8000 and keeps to the matte (MacroMind Player
 * 2.0 of Spaceship Warlock, measured).
 */
byte DirectorEngine::applyMacBlend(byte src, byte dst, byte blend) {
	// Director 7 no longer asks QuickDraw
	if (getVersion() >= 700)
		return applyImlBlend(src, dst, blend);

	if (_macInverseTable.empty())
		buildMacInverseTable(_macInverseTable, _currentPalette, _currentPaletteLength);

	uint32 weight = (255 - blend) * 0x101;
	if (weight == 0)
		weight = 1;
	// The blend ink of the Director 2 player is an exact half
	if (getVersion() < 300)
		weight = 0x8000;

	int cell = 0;
	for (int i = 0; i < 3; i++) {
		uint32 mix = macColor16(src * 3 + i) * weight + macColor16(dst * 3 + i) * (0x10000 - weight);
		cell = (cell << 4) | (mix >> 28);
	}
	return _macInverseTable[cell];
}

/**
 * The 8-bit blend of Director 7, the same code on the Mac and on Windows:
 * its imaging library mixes the 8-bit components, the sprite weighing
 * 255 - blend of 256, and looks the top 5 bits up in a table of its own.
 * No blend is a plain copy. Mac D7 projector of Bad Milk, IML FUN_10051404
 * (all the colours of a test movie match); IML32.DLL 7.0.2 FUN_69028a57
 * builds the same table and has the same pixel loops, not measured.
 */
byte DirectorEngine::applyImlBlend(byte src, byte dst, byte blend) {
	if (!blend)
		return src;
	if (_imlInverseTable.empty())
		buildInverseTable(_imlInverseTable, _currentPalette, _currentPaletteLength, true);
	int weight = 255 - blend;
	int cell = 0;
	for (int i = 0; i < 3; i++) {
		int mix = (_currentPalette[src * 3 + i] * weight + _currentPalette[dst * 3 + i] * (256 - weight)) >> 8;
		cell = (cell << 5) | (mix >> 3);
	}
	return _imlInverseTable[cell];
}

bool DirectorEngine::hasWinBlend() const {
	return _pixelformat.bytesPerPixel == 1 && getPlatform() == Common::kPlatformWindows && _currentPaletteLength >= 2;
}

/**
 * The 8-bit blend of Windows Director up to version 6. The sprite's share
 * becomes a weight of 128: (255 - blend) * 128 / 255. A weight of 64 is
 * the plain average, 128 the sprite alone, 0 leaves the background, and
 * anything else mixes (dst * (128 - w) * 2 + src * w * 2) >> 8. The same
 * routine in the D5 player (sc_eng.exe FUN_0047bfa5) and the D6 player
 * (FUN_004a0421); every pixel of a test movie in Director 4 fits.
 */
byte DirectorEngine::applyWinBlend(byte src, byte dst, byte blend) {
	if (hasWindowsD3Inks())
		return applyWinD3Ink(kInkTypeBlend, src, dst);
	if (getVersion() >= 700)
		return applyImlBlend(src, dst, blend);

	int weight = (255 - blend) * 128 / 255;
	if (weight == 0)
		return dst;
	if (weight == 128)
		return src;

	byte mix[3];
	for (int i = 0; i < 3; i++) {
		int s = _currentPalette[src * 3 + i], d = _currentPalette[dst * 3 + i];
		if (weight == 64)
			mix[i] = (s + d) >> 1;
		else
			mix[i] = (d * (128 - weight) * 2 + s * weight * 2) >> 8;
	}
	return findBlendColor(mix[0], mix[1], mix[2]);
}

bool DirectorEngine::hasWindowsD3Inks() const {
	return hasWinBlend() && getVersion() < 400;
}

/**
 * The blend and the arithmetic inks of the Windows D3 player in 8-bit. It
 * works on the 8-bit components (BPMC.EXE s53:0488) and looks the top 5 bits
 * up in an inverse table (s53:0160), which is built from truncated colours in
 * the order of the Windows palette (s9:046c), as Director 7 does it later.
 * Blend has no amount and is always the plain average.
 * The colours it mixes come from a copy of the palette scaled by 255/256
 * (seen in the memory of the running player), the table from the palette itself.
 */
byte DirectorEngine::applyWinD3Ink(InkType ink, byte src, byte dst) {
	if (_winD3InverseTable.empty())
		buildImagingInverseTable(_winD3InverseTable, _currentPalette, _currentPaletteLength);

	int cell = 0;
	for (int i = 0; i < 3; i++) {
		int s = _currentPalette[src * 3 + i] * 255 >> 8, d = _currentPalette[dst * 3 + i] * 255 >> 8;
		switch (ink) {
		case kInkTypeAddPin:
			d = MIN(d + s, 0xff);
			break;
		case kInkTypeAdd:
			d = (d + s) & 0xff;
			break;
		case kInkTypeSubPin:
			d = MAX(d - s, 0);
			break;
		case kInkTypeSub:
			d = (d - s) & 0xff;
			break;
		case kInkTypeLight:
			d = MAX(d, s);
			break;
		case kInkTypeDark:
			d = MIN(d, s);
			break;
		case kInkTypeBlend:
			d = (d + s) >> 1;
			break;
		default:
			break;
		}
		cell = (cell << 5) | (d >> 3);
	}
	return _winD3InverseTable[cell];
}

uint32 DirectorEngine::findBlendColor(byte r, byte g, byte b) {
	if (_pixelformat.bytesPerPixel != 1 || getPlatform() != Common::kPlatformWindows || _currentPaletteLength < 2)
		return _wm->findBestColor(r, g, b);

	if (_inverseTable.empty())
		buildInverseTable(_inverseTable, _currentPalette, _currentPaletteLength);
	return _inverseTable[(inverseCell(r) << 10) | (inverseCell(g) << 5) | inverseCell(b)];
}

/**
 * The same lookup for a palette that is not on screen yet. Without the
 * Windows table it falls back to the nearest colour of that palette.
 * The rich text renderer truncates each channel to its cell instead of
 * rounding (sc_eng.exe LAB_0049db90).
 */
uint32 DirectorEngine::findBlendColor(byte r, byte g, byte b, const byte *pal, int count, bool truncate) {
	if (count < 2)
		return findBlendColor(r, g, b);
	if (_pixelformat.bytesPerPixel != 1 || getPlatform() != Common::kPlatformWindows) {
		uint32 best = 0, bestDist = 0xffffffff;
		for (int i = 0; i < count; i++) {
			int dr = pal[i * 3] - r, dg = pal[i * 3 + 1] - g, db = pal[i * 3 + 2] - b;
			uint32 dist = dr * dr + dg * dg + db * db;
			if (dist < bestDist) {
				bestDist = dist;
				best = i;
			}
		}
		return best;
	}
	if (_otherInverseTable.empty() || _otherInversePalette.size() != (uint)count * 3 || memcmp(_otherInversePalette.data(), pal, count * 3)) {
		_otherInversePalette.resize(count * 3);
		memcpy(_otherInversePalette.data(), pal, count * 3);
		_otherInverseTable.clear();
		buildInverseTable(_otherInverseTable, pal, count);
	}
	if (truncate)
		return _otherInverseTable[((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3)];
	return _otherInverseTable[(inverseCell(r) << 10) | (inverseCell(g) << 5) | inverseCell(b)];
}

/**
 * The palette index for the RGB color of text. The Mac D3 player puts the
 * old seed back into the screen's color table after every SetEntries (its
 * OVWD 105 resource, 0x830), so QuickDraw keeps the inverse table it has.
 * The player only makes a new one for the palette of the first frame after
 * a movie is loaded (0x3640e and 0x36770 in the D3 projector of L-Zone).
 * Text is therefore matched to that palette and shown in the colors that
 * the current one has at the same places. Checked with the score display
 * of The Rosetta Stone, which starts in the system palette. Director 4 for
 * the Mac shows the same: T_TSHD01 started in the system or the Rainbow
 * palette and then switched to another (measured, not traced in the player).
 */
uint32 DirectorEngine::findTextColor(byte r, byte g, byte b) {
	Window *window = getCurrentWindow();
	Movie *movie = window ? window->getCurrentMovie() : nullptr;
	if (!hasMacArithmeticInks() || getVersion() < 300 || getVersion() >= 500 || !movie || !movie->getScore())
		return _wm->findBestColor(r, g, b);

	const PaletteV4 *first = movie->getScore()->peekFirstPalette();
	if (!first || !first->palette || first->length < 2 || first->length != (int)_currentPaletteLength)
		return _wm->findBestColor(r, g, b);

	const byte *pal = first->palette;
	const uint size = first->length * 3;
	if (_textInversePalette.size() != size || memcmp(_textInversePalette.data(), pal, size)) {
		_textInversePalette.resize(size);
		memcpy(_textInversePalette.data(), pal, size);
		buildMacInverseTable(_textInverseTable, pal, first->length);
	}

	// Color2Index looks at every entry that was in the same cell when the
	// table was made, and compares their present colors
	const byte seed = _textInverseTable[((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4)];
	auto distance = [&](int i) {
		const byte *c = _currentPalette + i * 3;
		return MAX(MAX(ABS(c[0] - r), ABS(c[1] - g)), ABS(c[2] - b));
	};
	byte best = seed;
	int bestDistance = distance(seed);
	for (int i = 0; i < first->length; i++) {
		if ((pal[i * 3] >> 4) != (pal[seed * 3] >> 4) || (pal[i * 3 + 1] >> 4) != (pal[seed * 3 + 1] >> 4) ||
				(pal[i * 3 + 2] >> 4) != (pal[seed * 3 + 2] >> 4))
			continue;
		int d = distance(i);
		if (d < bestDistance) {
			bestDistance = d;
			best = i;
		}
	}
	return best;
}

void DirectorEngine::setPalette(const byte *palette, uint16 count) {

	memset(_currentPalette, 0, 768);
	memmove(_currentPalette, palette, count * 3);
	memcpy(_currentPaletteLow, _currentPalette, 768);
	_currentPaletteLength = count;

	if (debugChannelSet(8, kDebugImages)) {
		Common::String palData;
		for (size_t i = 0; i < (size_t)_currentPaletteLength; i++) {
			palData += Common::String::format("%02X%02X%02X", _currentPalette[3 * i], _currentPalette[3 * i + 1], _currentPalette[3 * i + 2]);
		}
		debugC(8, kDebugImages, "DirectorEngine::setPalette(): Setting current palette: %s", palData.c_str());
	}

	syncPalette();
}

void DirectorEngine::shiftPalette(int startIndex, int endIndex, bool reverse) {
	if (startIndex == endIndex)
		return;

	if (startIndex > endIndex)
		return;

	int span = endIndex - startIndex + 1;
	byte *pals[2] = { _currentPalette, _currentPaletteLow };
	for (byte *pal : pals) {
		byte temp[3] = { 0, 0, 0 };
		if (reverse) {
			memcpy(temp, pal + 3 * startIndex, 3);
			memmove(pal + 3 * startIndex, pal + 3 * startIndex + 3, (span - 1) * 3);
			memcpy(pal + 3 * endIndex, temp, 3);
		} else {
			memcpy(temp, pal + 3 * endIndex, 3);
			memmove(pal + 3 * startIndex + 3, pal + 3 * startIndex, (span - 1) * 3);
			memcpy(pal + 3 * startIndex, temp, 3);
		}
	}

	if (debugChannelSet(8, kDebugImages)) {
		Common::String palData;
		for (size_t i = 0; i < (size_t)_currentPaletteLength; i++) {
			palData += Common::String::format("%02X%02X%02X", _currentPalette[3 * i], _currentPalette[3 * i + 1], _currentPalette[3 * i + 2]);
		}
		debugC(8, kDebugImages, "DirectorEngine::shiftPalette(): Rotating current palette (start: %d, end: %d, reverse: %d): %s", startIndex, endIndex, reverse, palData.c_str());
	}

	syncPalette();
}

void DirectorEngine::syncPalette() {
	_inverseTable.clear();
	_macInverseTable.clear();
	_imlInverseTable.clear();
	_winD3InverseTable.clear();

	byte paletteBuf[768];
	if (_pixelformat.bytesPerPixel == 1) {
		// Pass the palette to OSystem only for 8bpp mode
		applyGamma(paletteBuf, _currentPalette, _currentPaletteLength);
		int count = _currentPaletteLength;
		if (_is16ColorScreen && count >= 16) {
			// Such a screen only has the low four bits of an index. Repeating
			// the colours has the same effect, for black (255 here) and for the
			// inks that combine bits: Calling reverses its title on black.
			for (count = 16; count < 256; count++)
				memcpy(paletteBuf + count * 3, paletteBuf + (count & 15) * 3, 3);
		}
		_system->getPaletteManager()->setPalette(paletteBuf, 0, count);
	}

	resetLookupPalette();
}

// In true color mode, gamma correction is applied to the screen output
// instead, see DirectorEngine::run()
void DirectorEngine::applyGamma(byte *dst, const byte *palette, int count) {
	if (_gammaCorrection && _pixelformat.bytesPerPixel == 1) {
		for (int i = 0; i < count * 3; i++)
			dst[i] = Graphics::macGammaCorrectionLookUp[palette[i]];
	} else {
		memcpy(dst, palette, count * 3);
	}
}

// The palette that the window manager matches RGB colours against. It is the
// current one, except while a frame is drawn ahead of a fade to its palette.
void DirectorEngine::setLookupPalette(const byte *palette, int count) {
	byte paletteBuf[768];
	count = MIN(count, 256);
	applyGamma(paletteBuf, palette, count);
	_wm->passPalette(paletteBuf, count);
}

void DirectorEngine::resetLookupPalette() {
	setLookupPalette(_currentPalette, _currentPaletteLength);
}

void DirectorEngine::clearPalettes() {
	// FIXME: Ideally we would run this every time we switch movie; but that would need to take
	// into account e.g. shared casts that haven't changed, multiple windows...
	for (auto it = _loadedPalettes.begin(); it != _loadedPalettes.end(); ++it) {
		if (it->_value.id.castLib > 0) {
			debugC(5, kDebugImages, "DirectorEngine::clearPalettes(): erasing palette %d, %d", it->_value.id.member, it->_value.id.castLib);
			delete[] it->_value.palette;
			_loadedPalettes.erase(it);
		}
	}
	_lastPalette = CastMemberID();
}

void DirectorEngine::setCursor(DirectorCursor type) {
	switch (type) {
	case kCursorMouseDown:
		_wm->replaceCustomCursor(mouseDown, 16, 16, 0, 0, 3);
		break;
	case kCursorMouseUp:
		_wm->replaceCustomCursor(mouseUp, 16, 16, 0, 0, 3);
		break;
	}
}

void DirectorEngine::draw() {
	_wm->renderZoomBox(true);
	_wm->draw();
	g_system->updateScreen();
}

template <typename T>
class InkPrimitives final : public Graphics::Primitives {
public:
	constexpr InkPrimitives() {}
	void drawPoint(int x, int y, uint32 src, void *data) override;
private:
	inline void decomposeColor(Graphics::MacWindowManager *wm, uint32 color, byte &r, byte &g, byte &b) {
		if (sizeof(T) == sizeof(byte)) {
			wm->getPaletteEntry(color, r, g, b);
		} else {
			wm->_pixelformat.colorToRGB(color, r, g, b);
		}
	}
};

// The colour bits of a pixel, without alpha. The XOR inks must not
// touch alpha, wherever the format keeps it.
static inline uint32 rgbMask(const Graphics::PixelFormat &fmt) {
	return ~(fmt.aBits() ? (uint32)((0xff >> fmt.aLoss) << fmt.aShift) : 0);
}

template <typename T>
void InkPrimitives<T>::drawPoint(int x, int y, uint32 src, void *data) {
	DirectorPlotData *p = (DirectorPlotData *)data;
	Graphics::MacWindowManager *wm = p->d->_wm;

	if (!p->destRect.contains(x, y))
		return;


	T *dst;
	uint32 tmpDst;

	dst = (T *)p->dst->getBasePtr(x, y);

	if (p->ms) {
		if (p->ms->pd->thickness.x > 1 || p->ms->pd->thickness.y > 1) {
			Common::Point prevThickness = p->ms->pd->thickness;
			int x1 = x;
			int x2 = x1 + prevThickness.x;
			int y1 = y;
			int y2 = y1 + prevThickness.y;

			p->ms->pd->thickness = Common::Point(1, 1);	// We do not want recursive loops

			for (y = y1; y < y2; y++)
				for (x = x1; x < x2; x++)
					if (x >= 0 && x < p->ms->pd->surface->w && y >= 0 && y < p->ms->pd->surface->h) {
						drawPoint(x, y, src, data);
					}

			p->ms->pd->thickness = prevThickness;
			return;
		}

		if (p->ms->tile) {
			// Tiles line up with the stage's corner, like patterns, not with
			// the shape. The part of the tile's rectangle that lies outside
			// the bitmap is cut off, what is left moves to the tile's corner,
			// and the rest stays white (Byron Preiss catalog, menu: top -2)
			const Graphics::Surface &tile = p->ms->tile->_surface;
			const Common::Rect &tileRect = *p->ms->tileRect;
			src = wm->_colorWhite;
			if (tileRect.width() > 0 && tileRect.height() > 0) {
				int x1 = MAX<int>(tileRect.left, 0) + ((x % tileRect.width()) + tileRect.width()) % tileRect.width();
				int y1 = MAX<int>(tileRect.top, 0) + ((y % tileRect.height()) + tileRect.height()) % tileRect.height();
				if (x1 < MIN<int>(tileRect.right, tile.w) && y1 < MIN<int>(tileRect.bottom, tile.h)) {
					src = tile.getPixel(x1, y1);
					if (sizeof(T) == 4 && tile.format.bytesPerPixel == 1)
						src = g_director->transformColor(src);
				}
			}
		} else {
			// Get the pixel that macDrawPixel will give us, but store it to apply the
			// ink later
			tmpDst = *dst;
			wm->getDrawPrimitives().drawPoint(x, y, src, p->ms->pd);
			src = *dst;

			*dst = tmpDst;
		}

		if (p->ms->blendBuf) {
			// Collect the pixel; inkBlitShape blends each one once
			if (p->ms->blendRect.contains(x, y))
				(*p->ms->blendBuf)[(y - p->ms->blendRect.top) * p->ms->blendRect.width() + (x - p->ms->blendRect.left)] = src | (1ULL << 32);
			return;
		}
	}

	// Shapes blend too (Alice: the yellow circles in STONE.DIR)
	// On the Mac a blend of 0 still goes through QuickDraw's blend mode
	if (sizeof(T) == 1 && (p->alpha || p->blendMode) && p->d->hasMacArithmeticInks()) {
		if (p->ink == kInkTypeBackgndTrans && !p->srfMask && !p->oneBitImage && src == p->backColor)
			return;
		*dst = p->d->applyMacBlend(src, *dst, p->alpha);
		return;
	}

	if (sizeof(T) == 1 && p->alpha && p->d->hasWinBlend()) {
		if (p->ink == kInkTypeBackgndTrans && !p->srfMask && !p->oneBitImage && src == p->backColor)
			return;
		*dst = p->d->applyWinBlend(src, *dst, p->alpha);
		return;
	}

	if (p->alpha) {

		// Sprite blend does not respect colourization; defaults to matte ink
		byte rSrc, gSrc, bSrc;
		byte rDst, gDst, bDst;

		decomposeColor(wm, src, rSrc, gSrc, bSrc);
		decomposeColor(wm, *dst, rDst, gDst, bDst);

		rDst = lerpByte(rSrc, rDst, p->alpha, 255);
		gDst = lerpByte(gSrc, gDst, p->alpha, 255);
		bDst = lerpByte(bSrc, bDst, p->alpha, 255);
		*dst = g_director->findBlendColor(rDst, gDst, bDst);
		return;
	}

	// Not copy goes the same way in black and white
	if (sizeof(T) == 1 && (p->applyColor || p->ink == kInkTypeNotCopy) && p->sprite == kBitmapSprite &&
			!p->oneBitImage && !p->ms && p->ink != kInkTypeBackgndTrans &&
			p->d->getVersion() < 700 && p->d->hasMacArithmeticInks()) {
		*dst = p->d->applyMacColoredInk(p->ink, src, *dst, p->foreColor, p->backColor);
		return;
	}

	// On a true colour stage, D8.0 and D8.5 draw nothing at all for a 1-bit
	// bitmap with one of these inks (measured, any colours). Barbie as the
	// Princess and the Pauper hides its hot spots this way.
	if (sizeof(T) != 1 && p->oneBitImage && p->sprite == kBitmapSprite && p->d->getVersion() >= 800 &&
			(p->ink == kInkTypeNotTrans || p->ink == kInkTypeNotReverse || p->ink == kInkTypeNotGhost))
		return;

	// Shrinking a 1-bit bitmap makes greys
	const bool isMixed = p->oneBitImage && !p->ms && src != p->colorBlack && src != p->colorWhite;

	// They pick bits of the two colours and of the stage (T_STRC02 in Win D5,
	// D6 and D7). D7 colourizes all bitmaps that way, and does it for Copy and
	// Matte too; before, a grey pixel of a coloured sprite is left as it is.
	if (sizeof(T) != 1 || isMixed) {
		const uint32 bits = sizeof(T) == 1 ? 0xff : rgbMask(wm->_pixelformat);
		const uint32 ones = (sizeof(T) == 1 ? src : ~src) & bits;
		const uint32 zeros = ~ones & bits;
		const bool isD7 = p->d->getVersion() >= 700;
		const bool isMatte = p->ink == kInkTypeMatte;

		if (p->applyColor && p->sprite == kBitmapSprite && (p->ink == kInkTypeCopy || isMatte) && !p->ms &&
				src != p->colorBlack && src != p->colorWhite) {
			if (isD7) {
				*dst = (*dst & ~bits) | (p->foreColor & ones) | (p->backColor & zeros);
				return;
			}
			if (p->d->getPlatform() == Common::kPlatformWindows) {
				if (isMatte && p->oneBitImage) {
					*dst = p->backColor;
					return;
				}
				if (!isMatte && sizeof(T) != 1) {
					*dst = src;
					return;
				}
			}
		}

		if (isMixed) {
			// Before D7 the greys of a coloured sprite are left out
			const bool drawn = !p->applyColor || isD7;
			switch (p->ink) {
			case kInkTypeTransparent:
			case kInkTypeBackgndTrans:
				if (drawn)
					*dst = (*dst & ~ones) | (p->foreColor & ones);
				return;
			case kInkTypeNotTrans:
				if (drawn)
					*dst = (*dst & ~zeros) | (p->foreColor & zeros);
				return;
			case kInkTypeGhost:
				if (drawn)
					*dst = (*dst & ~ones) | (p->backColor & ones);
				return;
			case kInkTypeNotGhost:
				if (drawn)
					*dst = (*dst & ~zeros) | (p->backColor & zeros);
				return;
			default:
				break;
			}
		}
	}

 	switch (p->ink) {
	case kInkTypeBackgndTrans:
		if (p->srfMask) {
			// If there's a mask, we already dealing with transparency, so just copy the pixel.
			 *dst = src;
		} else {
			if (p->oneBitImage) {
				// One-bit images have a slightly different rendering algorithm for BackgndTrans.
				// Foreground colour is used, and background colour is ignored.
				*dst = (src == p->colorBlack) ? p->foreColor : *dst;
			} else {
				*dst = (src == p->backColor) ? *dst : src;
			}
		}
		break;
	case kInkTypeMatte:
		// fall through
	case kInkTypeMask:
		// Only unmasked pixels make it here, so copy them straight
	case kInkTypeBlend:
		// If there's a blend factor set, it's dealt with in the alpha handling block.
		// Otherwise, treat it like a Matte image.
	case kInkTypeCopy: {
		if (p->applyColor && sizeof(T) == 1 && p->ink == kInkTypeMatte && p->stretched && p->d->hasWindowsD4Inks()) {
			// Stretching an 8-bit bitmap, Windows D4 and D5 ignore the
			// foreground colour and XOR the index with the background one
			*dst = src ^ p->backColor;
		} else if (p->applyColor && sizeof(T) != 1 && p->ink == kInkTypeMatte && p->stretched && !p->oneBitImage &&
				p->d->getPlatform() == Common::kPlatformWindows && p->d->getVersion() < 700) {
			// The same with the bits of the colours in D6 (T_STRC02)
			*dst = src ^ (~p->backColor & rgbMask(wm->_pixelformat));
		} else if (p->applyColor) {
			*dst = (src == p->colorBlack) ? p->foreColor : ((src == p->colorWhite) ? p->backColor : *dst);
		} else {
			*dst = src;
		}
		break;
	}
	case kInkTypeNotCopy:
		if (p->ms && ((sizeof(T) == 1 && p->d->hasWindowsD4Inks()) ||
				(p->d->getVersion() >= 800 && p->d->getPlatform() == Common::kPlatformWindows))) {
			// Shapes come colourized: swap the two colours. Also measured
			// in a Director 8 projector, in 32-bit (the holes in Winnie the
			// Pooh Peek-a-Boo)
			*dst = (src == p->ms->foreColor) ? p->ms->backColor : p->ms->foreColor;
		} else if (p->applyColor) {
			if (sizeof(T) == 1) {
				*dst = (src == p->colorBlack) ? p->backColor : ((src == p->colorWhite) ? p->foreColor : src);
			} else if (sizeof(T) == 4) {
				// In 32-bit, apply color mode seems to just return the original src
				// with no changes. This is different to kInkTypeCopy.
				*dst = src;
			}
		} else {
			// Find the inverse of the colour and match it back to the palette if required
			byte rSrc, gSrc, bSrc;
			decomposeColor(wm, src, rSrc, gSrc, bSrc);

			*dst = wm->findBestColor(~rSrc, ~gSrc, ~bSrc);
		}
		break;
	case kInkTypeTransparent:
		if (p->ms) {
			// Shapes come colourized: the pattern's set bits draw in the
			// foreground colour, the clear bits leave the stage alone.
			// ORing the indices mixed the colour with whatever was below:
			// Meet MediaBand's AFRICA "dance delay" shapes became noise
			*dst = (src == p->ms->backColor && p->ms->foreColor != p->ms->backColor) ? *dst : src;
		} else if ((p->oneBitImage || p->applyColor)) {
			*dst = (src == p->colorBlack) ? p->foreColor : *dst;
		} else {
			if (sizeof(T) == 1) {
				// OR dst palette index with src.
				// Originally designed for 1-bit mode to make white pixels
				// transparent.
				*dst = *dst | src;
			} else {
				// In 32-bit mode, this is an AND.
				*dst = *dst & src;
			}
		}
		break;
	case kInkTypeNotTrans:
		if (p->oneBitImage || p->applyColor) {
			*dst = (src == p->colorWhite) ? p->foreColor : *dst;
		} else {
			if (sizeof(T) == 1) {
				// OR dst palette index with the inverse of src.
				*dst = *dst | ~src;
			} else {
				// In 32-bit mode, this is an AND.
				*dst = *dst & ~(src & rgbMask(wm->_pixelformat));
			}
		}
		break;
	case kInkTypeReverse:
		if (sizeof(T) == 1) {
			// XOR dst palette index with src, for 8-bit bitmaps
			// too: the Mac player passes the ink to CopyBits as
			// srcXor, and Windows D5 does the same (T_REVI01).
			// Spaceship Warlock's prologue text relies on this:
			// index ^ 255 gives a grey ramp on the black stage.
			*dst ^= src;
		} else {
			// Invert where src is black, as index 255 does in 8-bit.
			// Leave alpha alone: flipping it made the pixels
			// transparent, and The Apartment's panel text broke up
			// when the stage was copied to the screen.
			*dst ^= ~src & rgbMask(wm->_pixelformat);
		}
		break;
	case kInkTypeNotReverse:
		if (sizeof(T) == 1) {
			// XOR dst palette index with the inverse of src.
			*dst ^= ~(src);
		} else {
			*dst ^= src & rgbMask(wm->_pixelformat);
		}
		break;
	case kInkTypeGhost:
		if (p->ms && sizeof(T) == 1 && p->d->hasWindowsD4Inks()) {
			// Shapes come colourized: the pattern's set bits draw in the
			// background colour
			*dst = (src == p->ms->foreColor) ? p->ms->backColor : *dst;
		} else if (p->oneBitImage || p->applyColor) {
			*dst = (src == p->colorBlack) ? p->backColor : *dst;
		} else {
			if (sizeof(T) == 1) {
				// AND dst palette index with the inverse of src.
				// Originally designed for 1-bit mode so that
				// black pixels would be invisible until they were
				// over a black background, showing as white.
				*dst = *dst & ~src;
			} else {
				// In 32-bit mode, OR dst RGBA with inverse src
				*dst = *dst | ~src;
			}
		}
		break;
	case kInkTypeNotGhost:
		if (p->oneBitImage || p->applyColor) {
			*dst = (src == p->colorWhite) ? p->backColor : *dst;
		} else {
			if (sizeof(T) == 1) {
				// AND dst palette index with src.
				*dst = *dst & src;
			} else {
				// In 32-bit mode, OR dst RGBA with src
				*dst = *dst | src;
			}
		}
		break;
	case kInkTypeAddPin:
	case kInkTypeAdd:
	case kInkTypeSubPin:
	case kInkTypeLight:
	case kInkTypeSub:
	case kInkTypeDark: {
		// Arithmetic ink types, based on real color values
		if (sizeof(T) == 1 && p->d->hasMacArithmeticInks()) {
			*dst = p->d->applyMacArithmeticInk(p->ink, src, *dst);
			break;
		}
		if (sizeof(T) == 1 && p->d->hasWindowsD3Inks()) {
			*dst = p->d->applyWinD3Ink(p->ink, src, *dst);
			break;
		}

		byte rSrc, gSrc, bSrc;
		byte rDst, gDst, bDst;

		decomposeColor(wm, src, rSrc, gSrc, bSrc);
		decomposeColor(wm, *dst, rDst, gDst, bDst);

		switch (p->ink) {
		case kInkTypeAddPin:
			// Add src to dst, but pinning each channel so it can't go above 0xff.
			*dst = wm->findBestColor(rDst + MIN(0xff - rDst, (int)rSrc), gDst + MIN(0xff - gDst, (int)gSrc), bDst + MIN(0xff - bDst, (int)bSrc));
			break;
		case kInkTypeAdd:
			// Add src to dst, allowing each channel to overflow and wrap around.
			*dst = wm->findBestColor(rDst + rSrc, gDst + gSrc, bDst + bSrc);
			break;
		case kInkTypeSubPin:
			// Subtract src from dst, but pinning each channel so it can't go below 0x00.
			// Nothing is lost in true color (T_STRC02 in Win D6 and D7).
			if (sizeof(T) == 1)
				*dst = wm->findBestColor(MAX(rDst - rSrc, 1) - 1, MAX(gDst - gSrc, 1) - 1, MAX(bDst - bSrc, 1) - 1);
			else
				*dst = wm->findBestColor(MAX(rDst - rSrc, 0), MAX(gDst - gSrc, 0), MAX(bDst - bSrc, 0));
			break;
		case kInkTypeLight:
			// Pick the higher of src and dst for each channel, lightening the image.
			*dst = wm->findBestColor(MAX(rSrc, rDst), MAX(gSrc, gDst), MAX(bSrc, bDst));
			break;
		case kInkTypeSub:
			// Subtract src from dst, allowing each channel to underflow and wrap around.
			*dst = wm->findBestColor(rDst - rSrc, gDst - gSrc, bDst - bSrc);
			break;
		case kInkTypeDark:
			// Pick the lower of src and dst for each channel, darkening the image.
			*dst = wm->findBestColor(MIN(rSrc, rDst), MIN(gSrc, gDst), MIN(bSrc, bDst));
			break;
		default:
			break;
		}
		break;
	}
	default:
		break;
	}
}

Graphics::Primitives *DirectorEngine::getInkPrimitives() {
	if (!_primitives) {
		if (_pixelformat.bytesPerPixel == 1)
			_primitives = new InkPrimitives<byte>();
		else if (_pixelformat.bytesPerPixel == 2)
			_primitives = new InkPrimitives<uint16>();
		else
			_primitives = new InkPrimitives<uint32>();
	}

	return _primitives;
}

uint32 DirectorEngine::getColorBlack() {
	if (_pixelformat.bytesPerPixel == 1)
		// needs to be the last entry in the palette.
		// we can't use findBestColor, as it might
		// pick a different entry that's also black.
		return 0xff;
	else
		// send RGB through findBestColor to avoid endian issues
		return _wm->findBestColor(0, 0, 0);
}

uint32 DirectorEngine::getColorWhite() {
	if (_pixelformat.bytesPerPixel == 1)
		// needs to be the first entry in the palette.
		// we can't use findBestColor, as it might
		// pick a different entry that's also white.
		return 0x00;
	else
		// send RGB through findBestColor to avoid endian issues
		return _wm->findBestColor(255, 255, 255);
}

void DirectorPlotData::setApplyColor() {
	// Director has two ways of rendering an ink setting.
	// The default is to incorporate the full range of colors in the image.
	// "applyColor" is used to denote the other option; reduce the image
	// to some combination of the currently set foreground and background color.
	applyColor = false;

	// Windows Director 3 only sets the text and background colours of GDI,
	// which do nothing to a bitmap with more than one bit per pixel
	// (Body Park: the talking face). Background Transparent still compares
	// the pixels with the background colour.
	if (sprite == kBitmapSprite && !oneBitImage && d->getPlatform() == Common::kPlatformWindows && d->getVersion() < 400)
		return;

	switch (ink) {
	case kInkTypeMatte:
	case kInkTypeCopy:
	case kInkTypeNotCopy:
		applyColor = (foreColor != colorBlack) || (backColor != colorWhite);
		break;
	case kInkTypeTransparent:
	case kInkTypeNotTrans:
	case kInkTypeBackgndTrans:
	case kInkTypeGhost:
	case kInkTypeNotGhost:
		applyColor = !((foreColor == colorBlack) && (backColor == colorWhite));
		break;
	default:
		break;
	}
}

uint32 DirectorPlotData::preprocessColor(uint32 src) {
	// HACK: Right now this method is just used for adjusting the colourization on text
	// sprites, as it would be costly to colourize the chunks on the fly each
	// time a section needs drawing. It's ugly but mostly works.
	if (sprite == kTextSprite || sprite == kButtonSprite || sprite == kCheckboxSprite || sprite == kRadioButtonSprite) {
		switch(ink) {
		case kInkTypeMask:
			src = (src == backColor ? foreColor : 0xff);
			break;
		// 8-bit reverse inks XOR the raw palette index, like CopyBits
		// srcXor. Mapping the pixels here would turn every one of them
		// into 0 (white), which XORs to nothing: The Apartment's
		// "Testing User Entry" buttons and text vanished.
		case kInkTypeReverse:
			if (d->_wm->_pixelformat.bytesPerPixel != 1)
				src = (src == foreColor ? 0 : colorWhite);
			break;
		case kInkTypeNotReverse:
			if (d->_wm->_pixelformat.bytesPerPixel != 1)
				src = (src == backColor ? colorWhite : 0);
			break;
			// looks like this part is wrong, maybe it's very same as reverse?
			// check warlock/DATA/WARLOCKSHIP/ENG/ABOUT to see more detail.
//		case kInkTypeGhost:
//			src = (src == foreColor ? backColor : colorWhite);
//			break;
		case kInkTypeNotGhost:
			src = (src == backColor ? colorWhite : backColor);
			break;
		case kInkTypeNotCopy:
			src = (src == foreColor ? backColor : foreColor);
			break;
		case kInkTypeNotTrans:
			src = (src == foreColor ? backColor : colorWhite);
			break;
		default:
			break;
		}
	}

	return src;
}

void DirectorPlotData::inkBlitShape(Common::Rect &srcRect) {
	if (!ms)
		return;

	// Preprocess shape colours
	switch (ink) {
	case kInkTypeNotTrans:
	case kInkTypeNotReverse:
	case kInkTypeNotGhost:
		return;
	case kInkTypeReverse:
		if (d->_wm->_pixelformat.bytesPerPixel == 1) {
			ms->foreColor = 255;
			ms->backColor = 0;
		} else {
			// 32-bit reverse XORs dst with ~src: black inverts, white
			// leaves it alone, as index 255 and 0 do in 8-bit. The raw
			// indices drew The Apartment's menu lines red and cyan.
			ms->foreColor = colorBlack;
			ms->backColor = colorWhite;
		}
		break;
	default:
		break;
	}

	Common::Rect fillAreaRect((int)srcRect.width(), (int)srcRect.height());
	fillAreaRect.moveTo(srcRect.left, srcRect.top);
	// QuickDraw aligns patterns to the port, not to the shape: overlapping
	// shapes with the same pattern line up. Meet MediaBand's AFRICA "dance
	// delay" checkerboard shapes became a dense noise when each kept its own
	// phase
	Graphics::MacPlotData plotFill(dst, nullptr, &d->getPatterns(), ms->pattern, 0, 0, {1, 1}, ms->backColor);

	uint strokePattern = 1;

	// Mac Director 7 hands its shapes to IML (imGcFillShape and
	// imGcOutlineShape), which still draws them with QuickDraw. The Bad Milk
	// projector (FUN_10090714) turns a filled shape with pattern 0 into its
	// outline, and draws every outline and line in the solid fore colour
	bool macD7 = d->getPlatform() != Common::kPlatformWindows && d->getVersion() >= 700;
	if (macD7 && ms->pattern == 0) {
		if (ms->spriteType == kRectangleSprite)
			ms->spriteType = kOutlinedRectangleSprite;
		else if (ms->spriteType == kRoundedRectangleSprite)
			ms->spriteType = kOutlinedRoundedRectangleSprite;
		else if (ms->spriteType == kOvalSprite)
			ms->spriteType = kOutlinedOvalSprite;
	}

	bool outline = (ms->spriteType == kOutlinedRectangleSprite || ms->spriteType == kOutlinedRoundedRectangleSprite
			|| ms->spriteType == kOutlinedOvalSprite);

	if (outline && !macD7)
		strokePattern = ms->pattern;

	Common::Rect strokeRect(MAX((int)srcRect.width() - ms->lineSize, 0), MAX((int)srcRect.height() - ms->lineSize, 0));
	strokeRect.moveTo(srcRect.left, srcRect.top);
	Graphics::MacPlotData plotStroke(dst, nullptr, &d->getPatterns(), strokePattern, 0, 0, {(int16)ms->lineSize, (int16)ms->lineSize}, ms->backColor);

	// Windows ovals draw their frame in single pixels inside the oval
	Graphics::MacPlotData plotFrame(dst, nullptr, &d->getPatterns(), strokePattern, 0, 0, {1, 1}, ms->backColor);

	Graphics::Primitives *primitives = g_director->getInkPrimitives();

	// A blended shape is drawn into a buffer first: the fill spans of an oval
	// overlap, and the stroke goes over the fill, which would blend those
	// pixels twice
	Common::Array<uint64> blendBuf;
	if (alpha) {
		ms->blendRect = srcRect.findIntersectingRect(destRect);
		if (ms->blendRect.isEmpty())
			return;
		blendBuf.resize(ms->blendRect.width() * ms->blendRect.height());
		for (uint i = 0; i < blendBuf.size(); i++)
			blendBuf[i] = 0;
		ms->blendBuf = &blendBuf;
	}

	// Mac Director draws its shapes with QuickDraw (D3 L-Zone FUN_00042162,
	// D4 FUN_0005de82). The pen is lineSize; with a pen the fill goes on the
	// box inset by it, and only then is there a frame. Round rectangles have
	// 24-pixel corner ovals on the frame and 16-pixel ones on the fill. D3
	// fills first, D4 frames first; it shows where the two overlap. D7 is
	// back to the D3 order (IML FUN_10047330).
	bool macShapes = d->getPlatform() != Common::kPlatformWindows;
	if (macShapes) {
		int pen = MAX<int>(ms->lineSize, 0);
		bool filled = (ms->spriteType == kRectangleSprite || ms->spriteType == kRoundedRectangleSprite
				|| ms->spriteType == kOvalSprite);
		auto shapeCorners = [&](bool frame, const Common::Rect &r, int &ow, int &oh) {
			switch (ms->spriteType) {
			case kRoundedRectangleSprite:
			case kOutlinedRoundedRectangleSprite:
				ow = oh = frame ? 24 : 16;
				break;
			case kOvalSprite:
			case kOutlinedOvalSprite:
				ow = r.width();
				oh = r.height();
				break;
			default:
				ow = oh = 0;
				break;
			}
		};
		auto drawFill = [&]() {
			if (!filled)
				return;
			Common::Rect r = fillAreaRect;
			if (pen > 0) {
				if (r.width() <= 2 * pen || r.height() <= 2 * pen)
					return;
				r.grow(-pen);
			}
			int ow, oh;
			shapeCorners(false, r, ow, oh);
			ms->pd = &plotFill;
			drawMacArcShape(*primitives, r, ow, oh, 0, ms->foreColor, this);
		};
		auto drawFrame = [&]() {
			if (pen <= 0)
				return;
			Common::Rect r = fillAreaRect;
			int ow, oh;
			shapeCorners(true, r, ow, oh);
			ms->pd = &plotFrame;
			if (!outline || macD7)
				ms->tile = nullptr;
			drawMacArcShape(*primitives, r, ow, oh, pen, ms->foreColor, this);
		};

		switch (ms->spriteType) {
		case kRectangleSprite:
		case kOutlinedRectangleSprite:
		case kRoundedRectangleSprite:
		case kOutlinedRoundedRectangleSprite:
		case kOvalSprite:
		case kOutlinedOvalSprite:
			if (d->getVersion() < 400 || macD7) {
				drawFill();
				drawFrame();
			} else {
				drawFrame();
				drawFill();
			}
			break;
		case kLineTopBottomSprite:
		case kLineBottomTopSprite: {
			// No line without a pen. The line runs between the corners of
			// the box shrunk by the pen; a box no bigger than the pen is
			// painted whole
			if (pen <= 0)
				break;
			ms->pd = &plotFrame;
			const Common::Rect &r = fillAreaRect;
			if (r.left < r.right - pen && r.top < r.bottom - pen) {
				if (ms->spriteType == kLineTopBottomSprite)
					drawMacLine(*primitives, Common::Point(r.left, r.top), Common::Point(r.right - pen, r.bottom - pen), pen, ms->foreColor, this);
				else
					drawMacLine(*primitives, Common::Point(r.left, r.bottom - pen), Common::Point(r.right - pen, r.top), pen, ms->foreColor, this);
			} else {
				drawMacArcShape(*primitives, r, 0, 0, 0, ms->foreColor, this);
			}
			break;
		}
		default:
			warning("DirectorPlotData::inkBlitShape: Expected shape type but got type %d", ms->spriteType);
		}
	} else if (d->getPlatform() == Common::kPlatformWindows) {
		// Windows Director emulates QuickDraw on GDI (sc_eng.exe FUN_0041eb10):
		// the same steps as on the Mac, frame then fill, but its own shapes
		int pen = MAX<int>(ms->lineSize, 0);
		auto *fillTile = ms->tile;
		// The frame is black unless it takes the sprite's pattern
		auto setFrame = [&](bool ownPattern) {
			ms->pd = ownPattern ? &plotFill : &plotFrame;
			ms->tile = ownPattern ? fillTile : nullptr;
		};
		auto setFill = [&]() {
			ms->pd = &plotFill;
			ms->tile = fillTile;
		};
		const Common::Rect &r = fillAreaRect;
		Common::Rect inner = r;
		bool innerOk = r.width() > 2 * pen && r.height() > 2 * pen;
		if (innerOk)
			inner.grow(-pen);

		switch (ms->spriteType) {
		case kRectangleSprite:
		case kOutlinedRectangleSprite:
			if (pen > 0) {
				setFrame(outline);
				drawWindowsFrameRect(*primitives, r, pen, ms->foreColor, this);
			}
			if (ms->spriteType == kRectangleSprite && innerOk) {
				setFill();
				fillWindowsRect(*primitives, inner.left, inner.top, inner.right, inner.bottom, ms->foreColor, this);
			}
			break;
		case kRoundedRectangleSprite:
		case kOutlinedRoundedRectangleSprite:
			if (pen > 0) {
				setFrame(outline);
				drawWindowsRoundRect(*primitives, r, 24, 24, pen, ms->foreColor, this);
			}
			if (ms->spriteType == kRoundedRectangleSprite && innerOk) {
				setFill();
				drawWindowsRoundRect(*primitives, inner, d->getVersion() >= 700 ? 24 : 16, d->getVersion() >= 700 ? 24 : 16, 0, ms->foreColor, this);
			}
			break;
		case kOvalSprite:
		case kOutlinedOvalSprite:
			if (pen > 0) {
				// A filled oval's frame takes a pen of at least two
				bool filledOval = ms->spriteType == kOvalSprite;
				setFrame(outline);
				drawWindowsOval(*primitives, r, filledOval ? MAX(pen, 2) : pen, false, ms->foreColor, this);
			}
			if (ms->spriteType == kOvalSprite && innerOk) {
				setFill();
				drawWindowsOval(*primitives, inner, 0, true, ms->foreColor, this);
			}
			break;
		case kLineTopBottomSprite:
		case kLineBottomTopSprite:
			if (pen <= 0)
				break;
			setFrame(false);
			if (pen == 1 && d->getVersion() >= 700 && ink == kInkTypeCopy && !alpha && !r.isEmpty()) {
				// Since Director 7 a plain line of one pixel skips the mask
				// and goes straight to the screen as a GDI line, with its
				// own end points (Iml32.dll 7.0.2 0x6902ea44, 8.5
				// FUN_69042cb0). The end pixel is left out. Director 7
				// subtracts one too many for a line from the top left that
				// is not wider than high; 8.0 and 8.5 do not (T_SHPW1B,
				// T_SHPW02).
				int w = r.width(), h = r.height();
				Common::Point from, to;
				if (ms->spriteType == kLineTopBottomSprite) {
					from = Common::Point(r.left, r.top);
					if (w > h)
						to = Common::Point(r.right, r.bottom - 1);
					else if (d->getVersion() < 800)
						to = Common::Point(r.right - 1, r.bottom - 1);
					else if (w < h)
						to = Common::Point(r.right - 1, r.bottom);
					else
						to = Common::Point(r.right, r.bottom);
				} else {
					from = Common::Point(r.right - 1, r.top);
					if (w > h)
						to = Common::Point(r.left - 1, r.bottom - 1);
					else if (w < h)
						to = Common::Point(r.left, r.bottom);
					else
						to = Common::Point(r.left - 1, r.bottom);
				}
				drawWindowsLine(*primitives, from, to, ms->foreColor, this, true);
			} else if (r.left < r.right - pen && r.top < r.bottom - pen) {
				if (ms->spriteType == kLineTopBottomSprite)
					drawWindowsPenLine(*primitives, Common::Point(r.left, r.top), Common::Point(r.right - pen, r.bottom - pen), pen, ms->foreColor, this);
				else
					drawWindowsPenLine(*primitives, Common::Point(r.left, r.bottom - pen), Common::Point(r.right - pen, r.top), pen, ms->foreColor, this);
			} else {
				fillWindowsRect(*primitives, r.left, r.top, r.right, r.bottom, ms->foreColor, this);
			}
			break;
		default:
			warning("DirectorPlotData::inkBlitShape: Expected shape type but got type %d", ms->spriteType);
		}
	} else {
		switch (ms->spriteType) {
		case kRectangleSprite:
			ms->pd = &plotFill;
			primitives->drawFilledRect1(fillAreaRect, ms->foreColor, this);
			// fall through
		case kOutlinedRectangleSprite:
			// if we have lineSize <= 0, means we are not drawing anything. so we may return directly.
			if (ms->lineSize <= 0)
				break;
			ms->pd = &plotStroke;

			if (!outline)
				ms->tile = nullptr;

			primitives->drawRect1(strokeRect, ms->foreColor, this);
			break;
		case kRoundedRectangleSprite:
			ms->pd = &plotFill;
			primitives->drawRoundRect1(fillAreaRect, 12, ms->foreColor, true, this);
			// fall through
		case kOutlinedRoundedRectangleSprite:
			if (ms->lineSize <= 0)
				break;
			ms->pd = &plotStroke;

			if (!outline)
				ms->tile = nullptr;

			primitives->drawRoundRect1(strokeRect, 12, ms->foreColor, false, this);
			break;
		case kOvalSprite:
			ms->pd = &plotFill;
			if (d->getPlatform() == Common::kPlatformWindows)
				drawWindowsOval(*primitives, fillAreaRect, ms->lineSize, true, ms->foreColor, this);
			else
				primitives->drawEllipse(fillAreaRect.left, fillAreaRect.top, fillAreaRect.right, fillAreaRect.bottom, ms->foreColor, true, this);
			// Windows draws no frame around a filled oval (T_SPRT18)
			if (d->getPlatform() == Common::kPlatformWindows)
				break;
			// fall through
		case kOutlinedOvalSprite:
			if (ms->lineSize <= 0)
				break;
			if (d->getPlatform() == Common::kPlatformWindows) {
				// The frame is drawn in single pixels inside the oval
				ms->pd = &plotFrame;
				if (!outline)
					ms->tile = nullptr;
				drawWindowsOval(*primitives, fillAreaRect, ms->lineSize, false, ms->foreColor, this);
				break;
			}
			ms->pd = &plotStroke;

			if (!outline)
				ms->tile = nullptr;

			primitives->drawEllipse(strokeRect.left, strokeRect.top, strokeRect.right, strokeRect.bottom, ms->foreColor, false, this);
			break;
		case kLineTopBottomSprite:
			ms->pd = &plotStroke;
			primitives->drawLine(strokeRect.left, strokeRect.top, strokeRect.right, strokeRect.bottom, ms->foreColor, this);
			break;
		case kLineBottomTopSprite:
			ms->pd = &plotStroke;
			primitives->drawLine(strokeRect.left, strokeRect.bottom, strokeRect.right, strokeRect.top, ms->foreColor, this);
			break;
		default:
			warning("DirectorPlotData::inkBlitShape: Expected shape type but got type %d", ms->spriteType);
		}
	}

	if (alpha) {
		ms->blendBuf = nullptr;
		MacShape *shape = ms;
		ms = nullptr;	// drawPoint blends the collected colour as it is
		for (int y = shape->blendRect.top; y < shape->blendRect.bottom; y++) {
			for (int x = shape->blendRect.left; x < shape->blendRect.right; x++) {
				uint64 src = blendBuf[(y - shape->blendRect.top) * shape->blendRect.width() + (x - shape->blendRect.left)];
				if (src)
					primitives->drawPoint(x, y, (uint32)src, this);
			}
		}
		ms = shape;
	}
}

// Draws a text field with any ink but Copy, or with Copy when its text has a
// shadow. The ink applies to the text only:
// the box shadow, the border and the scroll bar are always drawn as they are.
// Measured in Director 4 and 5 for Windows; the Mac players from version 3 to 6
// have the same order of drawing and hand the ink to QuickDraw as text mode.
void DirectorPlotData::inkBlitField(const Common::Rect &srcRect) {
	if (!srf || !srfMask || !fieldBoxMask)
		return;

	Common::Rect area(destRect);
	area.clip(Common::Rect(srcRect.left, srcRect.top,
		srcRect.left + MIN<int>(srf->w, MIN<int>(srfMask->w, fieldBoxMask->w)),
		srcRect.top + MIN<int>(srf->h, MIN<int>(srfMask->h, fieldBoxMask->h))));
	area.clip(dst->getBounds());
	if (area.isEmpty())
		return;

	const bool clut8 = d->_wm->_pixelformat.bytesPerPixel == 1;
	const uint32 invert = clut8 ? 0xff : d->_wm->_pixelformat.ARGBToColor(0, 0xff, 0xff, 0xff);
	const bool blended = alpha || blendMode;
	// The Windows players use these inks on a black and white image of the
	// text, whatever its colors are
	const bool blackAndWhite = d->getPlatform() == Common::kPlatformWindows && !alpha;
	Graphics::Primitives *primitives = d->getInkPrimitives();

	// Director 7 paints the whole field in its background color before it
	// draws the text with one of these inks, so the arithmetic inks work on
	// that color and not on the stage. Mask and a full blend then look like
	// Copy. Measured in Director 7.0.2 for Windows (T_TINK03, T_TINK04).
	bool fillsField = false;
	bool plainText = false;
	if (d->getVersion() >= 700 && !alpha && (!blendMode || ink == kInkTypeBlend)) {
		switch (ink) {
		case kInkTypeMask:
		case kInkTypeBlend:
			plainText = true;
			// fall through
		case kInkTypeNotCopy:
		case kInkTypeAddPin:
		case kInkTypeAdd:
		case kInkTypeSubPin:
		case kInkTypeLight:
		case kInkTypeSub:
		case kInkTypeDark:
			fillsField = true;
			break;
		default:
			break;
		}
	}
	// The shadow lies outside the box of the field
	const int boxRight = srcRect.left + srf->w - fieldShadow;
	const int boxBottom = srcRect.top + srf->h - fieldShadow;

	applyColor = false;

	for (int y = area.top; y < area.bottom; y++) {
		const int sy = y - srcRect.top;
		for (int x = area.left; x < area.right; x++) {
			const int sx = x - srcRect.left;
			const byte glyphMask = *(const byte *)srfMask->getBasePtr(sx, sy);
			const uint32 src = srf->getPixel(sx, sy);

			if (glyphMask == Graphics::MacText::kMaskFrame) {
				dst->setPixel(x, y, src);
				continue;
			}

			// The shadow is a whole black box behind the field, and shows
			// where the field is see-through
			if (fieldShadow && sx >= fieldShadow && sy >= fieldShadow)
				dst->setPixel(x, y, colorBlack);

			if (fillsField && x < boxRight && y < boxBottom) {
				if (plainText) {
					dst->setPixel(x, y, src);
					continue;
				}
				dst->setPixel(x, y, backColor);
			}

			const bool glyph = glyphMask != 0;

			// Copy fills the box, and then draws like Transparent
			if (ink == kInkTypeCopy)
				dst->setPixel(x, y, src);

			// The shadow of the text is the same text in black, moved to the
			// right and down, and drawn first. Only these three inks have it
			// (0x42d2e and 0x42e00 in the D3 projector of L-Zone, 0x5ebdc in
			// Mac D4; T_TSHD01 in Director 4.0.4 for Windows and Mac).
			if (textShadow > 0 && (ink == kInkTypeCopy || ink == kInkTypeTransparent || ink == kInkTypeBackgndTrans) &&
					!glyph && sx >= textShadow && sy >= textShadow) {
				const byte above = *(const byte *)srfMask->getBasePtr(sx - textShadow, sy - textShadow);
				if (above && above != Graphics::MacText::kMaskFrame)
					dst->setPixel(x, y, colorBlack);
			}

			if (ink == kInkTypeCopy)
				continue;

			const byte boxMask = *(const byte *)fieldBoxMask->getBasePtr(sx, sy);
			if (!glyph && !boxMask)
				continue;

			// The inks that fill the box use the color of the text in it
			const uint32 boxColor = (fieldBoxColors && boxMask && boxMask <= fieldBoxColors->size()) ?
				(*fieldBoxColors)[boxMask - 1] : foreColor;

			if (blended && ink != kInkTypeBlend) {
				if (glyph || ink == kInkTypeMatte)
					primitives->drawPoint(x, y, src, this);
				continue;
			}

			switch (ink) {
			case kInkTypeTransparent:
			case kInkTypeBackgndTrans:
			case kInkTypeMask:
				if (glyph)
					dst->setPixel(x, y, src);
				break;
			case kInkTypeReverse:
				if (glyph)
					dst->setPixel(x, y, dst->getPixel(x, y) ^ invert);
				break;
			case kInkTypeGhost:
				if (glyph)
					dst->setPixel(x, y, backColor);
				break;
			case kInkTypeNotCopy:
				dst->setPixel(x, y, glyph ? backColor : boxColor);
				break;
			case kInkTypeNotTrans:
				if (!glyph)
					dst->setPixel(x, y, boxColor);
				break;
			case kInkTypeNotReverse:
				if (!glyph)
					dst->setPixel(x, y, dst->getPixel(x, y) ^ invert);
				break;
			case kInkTypeNotGhost:
				if (!glyph)
					dst->setPixel(x, y, backColor);
				break;
			case kInkTypeMatte:
				dst->setPixel(x, y, src);
				break;
			default:
				primitives->drawPoint(x, y, blackAndWhite ? (glyph ? colorBlack : colorWhite) : src, this);
				break;
			}
		}
	}
}

/**
 * One line of the anti-aliasing of the Mac D3 player: where the shape of the
 * sprite begins or ends, a pixel is averaged with its two neighbours.
 */
static void antiAliasLine(byte *rgb, const byte *shape, int count, int step, int level) {
	byte prev[3] = { rgb[0], rgb[1], rgb[2] };
	for (int i = 1; i < count - 1; i++) {
		byte *p = rgb + i * step * 3;
		const byte *s = shape + i * step;
		const bool edge = s[0] != s[-step] || s[0] != s[step];
		for (int c = 0; c < 3; c++) {
			const byte own = p[c];
			if (edge) {
				const int sides = prev[c] + p[c + step * 3];
				if (level == 1)
					p[c] = (sides + 6 * own) >> 3;
				else if (level == 2)
					p[c] = (sides + 2 * own) >> 2;
				else
					p[c] = (sides + own) / 3;
			}
			prev[c] = own;
		}
	}
}

/**
 * Draw a bitmap with the Anti-Alias setting of Director 3 for the Mac (Low,
 * Middle or High in the score window). The player composes the sprite over the
 * stage in 32 bits, smooths the edges of its shape, first along the rows, then
 * along the columns, and copies the result back without dithering. The colours
 * of the sprite aren't used, and only white is transparent.
 *
 * @param srcRect  the rect of the sprite; two more pixels around it are drawn
 * @param mask     the matte, or null for Background Transparent
 * @param original the pixels of the member in true color, if it has them
 */
void DirectorPlotData::inkBlitAntiAliased(const Common::Rect &srcRect, const Graphics::Surface *mask, const Graphics::Surface *original, int level) {
	Common::Rect work(srcRect);
	work.grow(2);
	const int w = work.width(), h = work.height();
	const bool indexed = d->_wm->_pixelformat.bytesPerPixel == 1;

	Common::Array<byte> rgb(w * h * 3, 0xff);
	Common::Array<byte> shape(w * h, 0);

	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			const Common::Point src(x - 2, y - 2);
			const Common::Point stage(work.left + x, work.top + y);
			byte *p = &rgb[(y * w + x) * 3];
			uint32 color;

			if (srcRect.contains(stage) && src.x < srf->w && src.y < srf->h) {
				bool inside;
				if (mask) {
					inside = src.x < mask->w && src.y < mask->h && *(const byte *)mask->getBasePtr(src.x, src.y);
				} else if (original) {
					byte r, g, b;
					original->format.colorToRGB(original->getPixel(src.x, src.y), r, g, b);
					inside = (r & g & b) != 0xff;
				} else {
					inside = srf->getPixel(src.x, src.y) != colorWhite;
				}
				if (inside) {
					shape[y * w + x] = 1;
					if (original) {
						original->format.colorToRGB(original->getPixel(src.x, src.y), p[0], p[1], p[2]);
						continue;
					}
					color = srf->getPixel(src.x, src.y);
					if (indexed)
						memcpy(p, d->getPalette() + color * 3, 3);
					else
						d->_wm->_pixelformat.colorToRGB(color, p[0], p[1], p[2]);
					continue;
				}
			}

			if (!dst->getBounds().contains(stage))
				continue;
			color = dst->getPixel(stage.x, stage.y);
			if (indexed)
				memcpy(p, d->getPalette() + color * 3, 3);
			else
				d->_wm->_pixelformat.colorToRGB(color, p[0], p[1], p[2]);
		}
	}

	if (w >= 4 && h >= 4) {
		for (int y = 0; y < h; y++)
			antiAliasLine(&rgb[y * w * 3], &shape[y * w], w, 1, level);
		for (int x = 0; x < w; x++)
			antiAliasLine(&rgb[x * 3], &shape[x], h, w, level);
	}

	Common::Rect area(destRect);
	area.clip(work);
	area.clip(dst->getBounds());
	for (int y = area.top; y < area.bottom; y++) {
		for (int x = area.left; x < area.right; x++) {
			const byte *p = &rgb[((y - work.top) * w + x - work.left) * 3];
			dst->setPixel(x, y, indexed ? d->findMacColorIndex(p[0], p[1], p[2]) : d->_wm->_pixelformat.RGBToColor(p[0], p[1], p[2]));
		}
	}
}

void DirectorPlotData::inkBlitSurface(Common::Rect &srcRect, const Graphics::Surface *mask) {
	if (!srf)
		return;

	if (mask && srfMask)
		error("DirectorPlotData::inkBlitSurface: Masking not supported on surfaces with separate mask");

	// TODO: Determine why colourization causes problems in Warlock
	if (sprite == kTextSprite || sprite == kButtonSprite || sprite == kCheckboxSprite || sprite == kRadioButtonSprite)
		applyColor = false;

	Common::Rect srfClip = srf->getBounds();
	bool failedBoundsCheck = false;

	if (alphaMask) {
		// A bitmap with an alpha channel: blend each pixel by its own
		// alpha, scaled down by any sprite blend
		const Graphics::PixelFormat &fmt = d->_wm->_pixelformat;
		// The ink works on the image as if it had no alpha, and the result
		// is mixed with the stage. A sprite blend replaces the ink. Measured
		// in Director 8.0 for Windows.
		const int blend = alpha;
		const bool plainInk = blend || ink == kInkTypeCopy || ink == kInkTypeMatte || ink == kInkTypeMask ||
			ink == kInkTypeBackgndTrans || ink == kInkTypeBlend;
		Graphics::Primitives *inkPrimitives = d->getInkPrimitives();
		alpha = 0;
		applyColor = false;
		srcPoint.y = abs(srcRect.top - destRect.top);
		for (int i = 0; i < destRect.height(); i++, srcPoint.y++) {
			srcPoint.x = abs(srcRect.left - destRect.left);
			for (int j = 0; j < destRect.width(); j++, srcPoint.x++) {
				if (!srfClip.contains(srcPoint)) {
					failedBoundsCheck = true;
					continue;
				}
				int a = 255;
				if (srcPoint.x < alphaMask->w && srcPoint.y < alphaMask->h)
					a = *(const byte *)alphaMask->getBasePtr(srcPoint.x, srcPoint.y);
				if (blend)
					a = a * (255 - blend) / 255;
				if (a == 0)
					continue;
				uint32 srcColor = srf->getPixel(srcPoint.x, srcPoint.y);
				const uint32 dstColor = dst->getPixel(destRect.left + j, destRect.top + i);
				if (!plainInk) {
					inkPrimitives->drawPoint(destRect.left + j, destRect.top + i, srcColor, this);
					srcColor = dst->getPixel(destRect.left + j, destRect.top + i);
				}
				if (a == 255) {
					dst->setPixel(destRect.left + j, destRect.top + i, srcColor);
					continue;
				}
				byte rS, gS, bS, rD, gD, bD;
				if (fmt.bytesPerPixel == 1) {
					d->_wm->getPaletteEntry(srcColor, rS, gS, bS);
					d->_wm->getPaletteEntry(dstColor, rD, gD, bD);
				} else {
					fmt.colorToRGB(srcColor, rS, gS, bS);
					fmt.colorToRGB(dstColor, rD, gD, bD);
				}
				dst->setPixel(destRect.left + j, destRect.top + i,
					d->findBlendColor(lerpByte(rD, rS, a, 255), lerpByte(gD, gS, a, 255), lerpByte(bD, bS, a, 255)));
			}
		}
		alpha = blend;
		if (failedBoundsCheck)
			warning("DirectorPlotData::inkBlitSurface: Out of bounds in alpha mask blit");
		return;
	}

	// FAST PATH: if we're not doing any per-pixel ops,
	// use the stock blitter. Your CPU will thank you.
	if (!applyColor && !alpha && !ms) {
		Common::Rect offsetRect(
			Common::Point(abs(srcRect.left - destRect.left), abs(srcRect.top - destRect.top)),
			destRect.width(),
			destRect.height()
		);
		offsetRect.clip(srfClip);
		switch (ink) {
		case kInkTypeCopy:
			if (!mask) {
				// Blit to a point, not to destRect: blitFrom scales when the
				// two rects differ, and the surface can be smaller than the
				// sprite, as for a fixed field in a larger score box. The
				// slow path below doesn't scale either.
				if (!offsetRect.isEmpty())
					dst->blitFrom(*srf, offsetRect, Common::Point(destRect.left, destRect.top));
				return;
			}
			break;
		default:
			break;
		}
	}

	if (srcAlpha && !mask && !srfMask && dst->format == srf->format) {
		const Graphics::PixelFormat &fmt = srf->format;
		srcPoint.y = abs(srcRect.top - destRect.top);
		for (int i = 0; i < destRect.height(); i++, srcPoint.y++) {
			srcPoint.x = abs(srcRect.left - destRect.left);
			for (int j = 0; j < destRect.width(); j++, srcPoint.x++) {
				if (!srfClip.contains(srcPoint)) {
					failedBoundsCheck = true;
					continue;
				}
				uint32 *dp = (uint32 *)dst->getBasePtr(destRect.left + j, destRect.top + i);
				uint8 a, rS, gS, bS, rD, gD, bD;
				fmt.colorToARGB(*(const uint32 *)srf->getBasePtr(srcPoint.x, srcPoint.y), a, rS, gS, bS);
				if (a == 0)
					continue;
				if (a == 255) {
					*dp = fmt.RGBToColor(rS, gS, bS);
					continue;
				}
				fmt.colorToRGB(*dp, rD, gD, bD);
				*dp = fmt.RGBToColor(lerpByte(rD, rS, a, 255), lerpByte(gD, gS, a, 255), lerpByte(bD, bS, a, 255));
			}
		}
		if (failedBoundsCheck)
			warning("DirectorPlotData::inkBlitSurface: Out of bounds in alpha blit");
		return;
	}

	// For blit efficiency, surfaces passed here need to be the same
	// format as the window manager. Most of the time this is
	// the job of BitmapCastMember::createWidget.

	Graphics::Primitives *primitives = g_director->getInkPrimitives();

	srcPoint.y = abs(srcRect.top - destRect.top);
	for (int i = 0; i < destRect.height(); i++, srcPoint.y++) {
		srcPoint.x = abs(srcRect.left - destRect.left);
		const byte *msk = mask ? (const byte *)mask->getBasePtr(srcPoint.x, srcPoint.y) : nullptr;

		if (srfMask) {
			if (srcPoint.y >= srfMask->h)
				continue;

			msk = (const byte *)srfMask->getBasePtr(srcPoint.x, srcPoint.y);
		}

		for (int j = 0; j < destRect.width(); j++, srcPoint.x++) {
			if (!srfClip.contains(srcPoint)) {
				failedBoundsCheck = true;
				continue;
			}

			if (skipBackColor && srf->getPixel(srcPoint.x, srcPoint.y) == backColor)
				continue;

			// Do not try render beyond the mask bounds
			if (srfMask && (srcPoint.x >= srfMask->w))
				continue;

			if (!(mask || srfMask) || (msk && (*msk++))) {
				if (mask && maskColor) {
					byte rM, gM, bM, rS, gS, bS, rD, gD, bD;
					maskColor->format.colorToRGB(maskColor->getPixel(srcPoint.x, srcPoint.y), rM, gM, bM);
					if (alpha) {
						// A blend adds its share of the background to the mask's
						rM += (255 - rM) * alpha / 255;
						gM += (255 - gM) * alpha / 255;
						bM += (255 - bM) * alpha / 255;
					}
					uint32 srcColor = srf->getPixel(srcPoint.x, srcPoint.y);
					uint32 dstColor = dst->getPixel(destRect.left + j, destRect.top + i);
					if (d->_wm->_pixelformat.bytesPerPixel == 1) {
						d->_wm->getPaletteEntry(srcColor, rS, gS, bS);
						d->_wm->getPaletteEntry(dstColor, rD, gD, bD);
					} else {
						d->_wm->_pixelformat.colorToRGB(srcColor, rS, gS, bS);
						d->_wm->_pixelformat.colorToRGB(dstColor, rD, gD, bD);
					}
					dst->setPixel(destRect.left + j, destRect.top + i,
						d->findBlendColor(lerpByte(rS, rD, rM, 255), lerpByte(gS, gD, gM, 255), lerpByte(bS, bD, bM, 255)));
					continue;
				}

				// Where a shrunk matte covers a pixel partly, its grey picks
				// bits: of the palette indices in 8-bit, of the components in
				// true color (T_STRC01 in Win D5 and D6)
				const byte cover = mask && ink != kInkTypeMask ? msk[-1] : 0xff;
				if (cover != 0xff && applyColor && ink == kInkTypeMatte && (oneBitImage || d->_wm->_pixelformat.bytesPerPixel == 1))
					continue;
				const uint32 below = cover != 0xff ? dst->getPixel(destRect.left + j, destRect.top + i) : 0;

				if (d->_wm->_pixelformat.bytesPerPixel == 1) {
					primitives->drawPoint(destRect.left + j, destRect.top + i,
										preprocessColor(*((byte *)srf->getBasePtr(srcPoint.x, srcPoint.y))), this);
				} else if (d->_wm->_pixelformat.bytesPerPixel == 2) {
					primitives->drawPoint(destRect.left + j, destRect.top + i,
										preprocessColor(*((uint16 *)srf->getBasePtr(srcPoint.x, srcPoint.y))), this);
				} else {
					primitives->drawPoint(destRect.left + j, destRect.top + i,
										preprocessColor(*((uint32 *)srf->getBasePtr(srcPoint.x, srcPoint.y))), this);
				}

				if (cover != 0xff) {
					const byte grey = 0xff - cover;
					const uint32 drawn = dst->getPixel(destRect.left + j, destRect.top + i);
					uint32 bits = d->findBlendColor(grey, grey, grey);
					if (d->_wm->_pixelformat.bytesPerPixel != 1)
						bits = ~bits & d->_wm->_pixelformat.RGBToColor(0xff, 0xff, 0xff);
					dst->setPixel(destRect.left + j, destRect.top + i, (drawn & bits) | (below & ~bits));
				}
			}
		}
	}

	if (failedBoundsCheck) {
		warning("DirectorPlotData::inkBlitSurface: Out of bounds - srfClip: %d,%d,%d,%d, srcRect: %d,%d,%d,%d, dstRect: %d,%d,%d,%d",
				srfClip.left, srfClip.top, srfClip.right, srfClip.bottom,
				srcRect.left, srcRect.top, srcRect.right, srcRect.bottom,
				destRect.left, destRect.top, destRect.right, destRect.bottom);
	}

}

} // End of namespace Director
