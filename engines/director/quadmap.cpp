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

#include "common/util.h"

#include "director/quadmap.h"

namespace Director {

static bool isAlmostEqual(double a, double b) {
	return a * 0.95 <= b && b <= a * 1.05;
}

static double squaredLength(const double (&a)[2], const double (&b)[2]) {
	return (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]);
}

static int64 toFixed(double d) {
	return (int64)floor(d * 65536.0 + 0.5);
}

QuadMapper::QuadMapper(const double (&quad)[4][2], const Common::Rect &src, bool fast) :
		_y(0), _x(0), _fast(fast), _started(false), _valid(false), _src(src), _bottom(0) {
	if (src.isEmpty())
		return;

	for (int i = 0; i < 4; i++) {
		_quad[i][0] = CLIP(quad[i][0], -32000.0, 32000.0);
		_quad[i][1] = CLIP(quad[i][1], -32000.0, 32000.0);
		_fixX[i] = (int64)((_quad[i][0] + 0.5) * 65536.0 + 0.5);
		_fixY[i] = (int64)((_quad[i][1] + 0.5) * 65536.0 + 0.5);
		_cornerU[i] = (i == 1 || i == 2) ? src.right : src.left;
		_cornerV[i] = i >= 2 ? src.bottom : src.top;
	}

	// The exact mapper is only for what isn't more or less a parallelogram
	if ((src.width() == 1 && src.height() == 1) ||
			(isAlmostEqual(squaredLength(_quad[0], _quad[1]), squaredLength(_quad[2], _quad[3])) &&
			 isAlmostEqual(squaredLength(_quad[1], _quad[2]), squaredLength(_quad[3], _quad[0]))))
		_fast = true;

	int top = 0;
	for (int i = 1; i < 4; i++) {
		if (_fast ? _fixY[i] < _fixY[top] : _quad[i][1] < _quad[top][1])
			top = i;
		if (_fast ? _fixY[i] > _fixY[_bottom] : _quad[i][1] > _quad[_bottom][1])
			_bottom = i;
	}
	_y = _fast ? (int)(_fixY[top] >> 16) : (int)_quad[top][1];

	_edges[0].dir = 1;
	_edges[1].dir = -1;
	_valid = startEdge(_edges[0], top) && startEdge(_edges[1], top);
}

// Finds the next edge that crosses a row, on the way to the bottom corner
bool QuadMapper::startEdge(Edge &edge, int from) {
	while (from != _bottom) {
		const int to = (from + edge.dir) & 3;
		const double height = _quad[to][1] - _quad[from][1];
		const int rows = _fast ? (int)((_fixY[to] - _fixY[from] + 0xffff) >> 16) : (int)(height + 0.99);
		if (rows <= 0) {
			from = to;
			continue;
		}

		edge.from = from;
		edge.to = to;
		edge.rows = rows;
		const int du = _cornerU[to] - _cornerU[from], dv = _cornerV[to] - _cornerV[from];
		if (_fast) {
			edge.u = (int64)_cornerU[from] * 65536;
			edge.v = (int64)_cornerV[from] * 65536;
			edge.du = (int64)du * 65536 / rows;
			edge.dv = (int64)dv * 65536 / rows;
			edge.x = (int)(_fixX[from] >> 16);
			const int dx = (int)((_fixX[to] - _fixX[from]) >> 16);
			edge.xSign = dx < 0 ? -1 : 1;
			edge.xError = dx < 0 ? 1 - rows : 0;
			edge.dx = dx / rows;
			edge.xRemainder = ABS(dx) % rows;
			edge.xRows = rows;
		} else {
			edge.fu = _cornerU[from];
			edge.fv = _cornerV[from];
			edge.fdu = du / height;
			edge.fdv = dv / height;
			edge.fx = (int)_quad[from][0];
			edge.fdx = (_quad[to][0] - _quad[from][0]) / rows;
		}
		return true;
	}
	return false;
}

bool QuadMapper::stepEdge(Edge &edge) {
	if (--edge.rows == 0)
		return startEdge(edge, edge.to);

	if (_fast) {
		edge.u += edge.du;
		edge.v += edge.dv;
		edge.x += edge.dx;
		edge.xError += edge.xRemainder;
		if (edge.xError > 0) {
			edge.x += edge.xSign;
			edge.xError -= edge.xRows;
		}
	} else {
		edge.fu += edge.fdu;
		edge.fv += edge.fdv;
		edge.fx += edge.fdx;
	}
	return true;
}

bool QuadMapper::nextRow() {
	if (!_valid)
		return false;
	if (_started) {
		_y++;
		_valid = stepEdge(_edges[0]) && stepEdge(_edges[1]);
		if (!_valid)
			return false;
	}
	_started = true;
	_source.resize(0);
	if (_fast)
		fillFast();
	else
		fillExact();
	return true;
}

void QuadMapper::add(int64 u, int64 v) {
	_source.push_back(Common::Point(CLIP<int>((int)(u >> 16), _src.left, _src.right - 1),
		CLIP<int>((int)(v >> 16), _src.top, _src.bottom - 1)));
}

void QuadMapper::fillFast() {
	const bool swapped = _edges[0].x >= _edges[1].x;
	const Edge &left = _edges[swapped ? 1 : 0], &right = _edges[swapped ? 0 : 1];
	const int count = right.x - left.x;
	_x = left.x;
	if (!count)
		return;

	const int64 du = (right.u - left.u) / count, dv = (right.v - left.v) / count;
	int64 u = left.u, v = left.v;
	// Half a step in, to the pixel's centre. An edge that comes from the far
	// side of the source would start outside of it.
	const int64 stepV = !dv && left.from >= 2 ? left.dv : dv;
	const int64 stepU = !du && (left.from == 1 || left.from == 2) ? left.du : du;
	v += !stepV && left.from >= 2 ? -0x8000 : stepV / 2;
	u += !stepU && (left.from == 1 || left.from == 2) ? -0x8000 : stepU / 2;
	if (u < 0 || v < 0 || u >= (int64)_src.right * 65536 || v >= (int64)_src.bottom * 65536)
		return;
	for (int i = 0; i < count; i++)
		add(u + i * du, v + i * dv);
}

void QuadMapper::fillExact() {
	const bool swapped = _edges[1].fx <= _edges[0].fx;
	const Edge &left = _edges[swapped ? 1 : 0], &right = _edges[swapped ? 0 : 1];
	_x = (int)left.fx;
	int count = (int)(right.fx + 0.99) - _x;
	if (count <= 0)
		return;

	const double maxU = _src.right - 0.1, maxV = _src.bottom - 0.1;
	int64 u = toFixed(CLIP(left.fu, 0.0, maxU)), v = toFixed(CLIP(left.fv, 0.0, maxV));
	// The position is exact at every 16th pixel, and evenly spread in between
	double x = left.fx;
	for (; count > 16; count -= 16) {
		double nextU, nextV;
		x += 16.0;
		invert(x, _y, nextU, nextV);
		const int64 du = (toFixed(nextU) - u + 8) >> 4, dv = (toFixed(nextV) - v + 8) >> 4;
		for (int i = 0; i < 16; i++, u += du, v += dv)
			add(u, v);
	}
	const int64 du = (toFixed(CLIP(right.fu, 0.1, maxU)) - u) / MAX(count - 1, 1);
	const int64 dv = (toFixed(CLIP(right.fv, 0.1, maxV)) - v) / MAX(count - 1, 1);
	for (int i = 0; i < count; i++, u += du, v += dv)
		add(u, v);
}

static bool isOutside(double t) {
	return t < 0.0 || t > 1.0;
}

// Of two solutions, the one inside of the source, or else the one closer to it
static double pickRoot(double first, double second) {
	if (isOutside(first) && (!isOutside(second) || fabs(second - 0.5) < fabs(first - 0.5)))
		return second;
	return first;
}

// The picture is spread evenly along the edges, with no perspective:
// p = p0 + u b + v c + u v a, solved for u and v
void QuadMapper::invert(double x, double y, double &u, double &v) const {
	const double epsilon = 1e-5;
	const double ax = _quad[0][0] - _quad[1][0] - _quad[3][0] + _quad[2][0];
	const double ay = _quad[0][1] - _quad[1][1] - _quad[3][1] + _quad[2][1];
	const double bx = _quad[1][0] - _quad[0][0], by = _quad[1][1] - _quad[0][1];
	const double cx = _quad[3][0] - _quad[0][0], cy = _quad[3][1] - _quad[0][1];
	const double dx = _quad[0][0], dy = _quad[0][1];
	const double scaleU = 2.0 * (by * ax - ay * bx), scaleV = 2.0 * (cy * ax - ay * cx);
	const double base = x * ay - y * ax + dy * ax - ay * dx;

	const double pu = base + cx * by - cy * bx;
	const double qu = x * cy - y * cx + cx * dy - dx * cy;
	if (fabs(scaleU) > epsilon) {
		const double root = sqrt(MAX(pu * pu - 2.0 * qu * scaleU, 0.0));
		u = pickRoot((-pu - root) / scaleU, (root - pu) / scaleU);
	} else {
		u = pu == 0.0 ? 0.0 : -qu / pu;
	}

	const double pv = base - cx * by + cy * bx;
	const double qv = x * by - y * bx + dy * bx - by * dx;
	if (fabs(scaleV) > epsilon) {
		const double divisor = u * ax + cx;
		v = -1.0;
		if (fabs(divisor) > epsilon)
			v = (x - u * bx - dx) / divisor;
		if (isOutside(v)) {
			const double root = sqrt(MAX(pv * pv - 2.0 * qv * scaleV, 0.0));
			v = pickRoot((root - pv) / scaleV, (-pv - root) / scaleV);
		}
	} else {
		v = pv == 0.0 ? 0.0 : -qv / pv;
	}

	u = CLIP(_src.left + u * _src.width(), 0.1, _src.right - 0.1);
	v = CLIP(_src.top + v * _src.height(), 0.1, _src.bottom - 0.1);
}

} // End of namespace Director
