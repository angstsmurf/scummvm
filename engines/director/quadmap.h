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

#ifndef DIRECTOR_QUADMAP_H
#define DIRECTOR_QUADMAP_H

#include "common/array.h"
#include "common/rect.h"

namespace Director {

// Finds the source pixel for each pixel of a rotated, skewed, flipped or freely
// warped picture, the way Iml32.dll of Director 7 and 8.5 does. The corners of
// the quad are those of the source: top left, top right, bottom right, bottom
// left.
class QuadMapper {
public:
	QuadMapper(const double (&quad)[4][2], const Common::Rect &src, bool fast);

	// Goes to the next row, from the top. Returns false after the last one.
	bool nextRow();

	int _y; // The current row
	int _x; // Its first pixel
	Common::Array<Common::Point> _source; // The source pixels from there on, inside the source rect

private:
	struct Edge {
		int dir, from, to, rows;
		// The fast mapper counts in 16.16 fixed point
		int64 u, v, du, dv;
		int x, dx, xSign, xError, xRemainder, xRows;
		// and the exact one in floating point
		double fu, fv, fx, fdu, fdv, fdx;
	};

	bool startEdge(Edge &edge, int from);
	bool stepEdge(Edge &edge);
	void fillFast();
	void fillExact();
	void invert(double x, double y, double &u, double &v) const;
	void add(int64 u, int64 v);

	bool _fast, _started, _valid;
	Common::Rect _src;
	double _quad[4][2];
	int64 _fixX[4], _fixY[4];
	int _cornerU[4], _cornerV[4];
	int _bottom;
	Edge _edges[2];
};

} // End of namespace Director

#endif
