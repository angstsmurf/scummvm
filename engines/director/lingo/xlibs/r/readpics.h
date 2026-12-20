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

#ifndef DIRECTOR_LINGO_XLIBS_READPICS_H
#define DIRECTOR_LINGO_XLIBS_READPICS_H

#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/rect.h"

namespace Common {
class SeekableReadStream;
}

namespace Director {

class ReadPICSXObject : public Object<ReadPICSXObject> {
public:
	ReadPICSXObject(ObjectType objType);

	// Shared, because a factory instance is cloned by value
	Common::SharedPtr<Common::SeekableReadStream> _stream;
	Common::HashMap<int, uint32> _frames;	// file offset by resource ID
	Common::SharedPtr<Picture> _frame;
	Common::Point _pos;
};

namespace ReadPICSXObj {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_dispose(int nargs);
void m_close(int nargs);
void m_size(int nargs);
void m_load(int nargs);
void m_locH(int nargs);
void m_locV(int nargs);
void m_picture(int nargs);

} // End of namespace ReadPICSXObj

} // End of namespace Director

#endif
