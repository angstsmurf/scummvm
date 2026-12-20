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

#include "common/macresman.h"

#include "image/pict.h"

#include "director/director.h"
#include "director/picture.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/r/readpics.h"

/**************************************************
 *
 * USED IN:
 * myworld
 *
 **************************************************/

/*
IS         mNew     --Creates a new instance of the XObject and opens PICS File
I          mDispose --Disposes instance data
I          mClose   --Empty
I          mSize    --Returns the size of a PICT in File
II         mLoad    --Load Frame
I          mlocH    --Returns locH of Frame
I          mlocV    --Returns locV of Frame
P          mPicture --Returns picture of Frame
 */

namespace Director {

const char *const ReadPICSXObj::xlibName = "ReadPICS";
const XlibFileDesc ReadPICSXObj::fileNames[] = {
	{ "READPICS",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				ReadPICSXObj::m_new,	1, 1,	400 },
	{ "dispose",			ReadPICSXObj::m_dispose,	0, 0,	400 },
	{ "close",				ReadPICSXObj::m_close,	0, 0,	400 },
	{ "size",				ReadPICSXObj::m_size,	0, 0,	400 },
	{ "load",				ReadPICSXObj::m_load,	1, 1,	400 },
	{ "locH",				ReadPICSXObj::m_locH,	0, 0,	400 },
	{ "locV",				ReadPICSXObj::m_locV,	0, 0,	400 },
	{ "picture",			ReadPICSXObj::m_picture,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

ReadPICSXObject::ReadPICSXObject(ObjectType ObjectType) :Object<ReadPICSXObject>("ReadPICS") {
	_objType = ObjectType;
}

void ReadPICSXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		ReadPICSXObject::initMethods(xlibMethods);
		ReadPICSXObject *xobj = new ReadPICSXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void ReadPICSXObj::close(ObjectType type) {
	if (type == kXObj) {
		ReadPICSXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

// Read the map of a bare Mac resource fork, which holds one PICT resource per
// frame
static bool readFrames(Common::SeekableReadStream &stream, Common::HashMap<int, uint32> &frames) {
	uint32 dataOffset = stream.readUint32BE();
	uint32 mapOffset = stream.readUint32BE();
	if (!stream.seek(mapOffset + 24))
		return false;

	uint32 typeList = mapOffset + stream.readUint16BE();
	stream.seek(typeList);
	uint numTypes = (uint16)(stream.readUint16BE() + 1);
	for (uint i = 0; i < numTypes && !stream.eos() && !stream.err(); i++) {
		stream.seek(typeList + 2 + i * 8);
		uint32 type = stream.readUint32BE();
		uint count = (uint16)(stream.readUint16BE() + 1);
		uint32 refList = typeList + stream.readUint16BE();
		if (type != MKTAG('P', 'I', 'C', 'T'))
			continue;

		for (uint j = 0; j < count; j++) {
			stream.seek(refList + j * 12);
			int id = stream.readSint16BE();
			stream.skip(2);	// name
			uint32 offset = stream.readUint32BE() & 0xffffff;
			if (stream.eos() || stream.err())
				break;
			frames[id] = dataOffset + offset;
		}
	}
	return !frames.empty();
}

void ReadPICSXObj::m_new(int nargs) {
	ReadPICSXObject *me = static_cast<ReadPICSXObject *>(g_lingo->_state->me.u.obj);
	Common::String fileName = g_lingo->pop().asString();

	me->_stream.reset();
	me->_frames.clear();
	me->_frame.reset();
	me->_pos = Common::Point();

	Common::Path path = findPath(fileName, true, true, false);
	if (!path.empty())
		me->_stream.reset(Common::MacResManager::openFileOrDataFork(path));
	if (me->_stream && !readFrames(*me->_stream, me->_frames))
		me->_stream.reset();

	if (!me->_stream) {
		warning("ReadPICSXObj::m_new(): Can't open '%s'", fileName.c_str());
		g_lingo->push(Datum(-1));
		return;
	}
	g_lingo->push(g_lingo->_state->me);
}

void ReadPICSXObj::m_dispose(int nargs) {
	ReadPICSXObject *me = static_cast<ReadPICSXObject *>(g_lingo->_state->me.u.obj);
	me->_stream.reset();
	me->_frames.clear();
	me->_frame.reset();
	g_lingo->push(Datum(0));
}

XOBJSTUB(ReadPICSXObj::m_close, 0)
XOBJSTUB(ReadPICSXObj::m_size, 0)

// Takes the PICT with this resource ID, else the one with the next lower ID.
// Returns its size in bytes.
void ReadPICSXObj::m_load(int nargs) {
	ReadPICSXObject *me = static_cast<ReadPICSXObject *>(g_lingo->_state->me.u.obj);
	int frame = g_lingo->pop().asInt();
	int size = 0;

	if (me->_stream) {
		int best = INT_MIN, first = INT_MAX;
		for (auto &it : me->_frames) {
			first = MIN(first, it._key);
			if (it._key <= frame)
				best = MAX(best, it._key);
		}
		if (best == INT_MIN)
			best = first;

		me->_stream->seek(me->_frames[best]);
		uint32 length = me->_stream->readUint32BE();
		Common::ScopedPtr<Common::SeekableReadStream> pict;
		if (length > 10 && length < (uint32)me->_stream->size())
			pict.reset(me->_stream->readStream(length));
		if (pict) {
			pict->seek(2);
			me->_pos.y = pict->readSint16BE();
			me->_pos.x = pict->readSint16BE();
			pict->seek(0);

			Image::PICTDecoder decoder;
			if (decoder.loadStream(*pict)) {
				me->_frame.reset(new Picture(decoder));
				// Me & My World's frames have an empty colour table: their
				// pixels are indices into the palette of the screen
				if (!me->_frame->getPaletteCount())
					me->_frame->copyPalette(g_director->getPalette(), g_director->getPaletteColorCount());
				size = length;
			}
		}
	}

	if (!size)
		warning("ReadPICSXObj::m_load(): Can't load frame %d", frame);
	g_lingo->push(Datum(size));
}

void ReadPICSXObj::m_locH(int nargs) {
	ReadPICSXObject *me = static_cast<ReadPICSXObject *>(g_lingo->_state->me.u.obj);
	g_lingo->push(Datum(me->_pos.x));
}

void ReadPICSXObj::m_locV(int nargs) {
	ReadPICSXObject *me = static_cast<ReadPICSXObject *>(g_lingo->_state->me.u.obj);
	g_lingo->push(Datum(me->_pos.y));
}

void ReadPICSXObj::m_picture(int nargs) {
	ReadPICSXObject *me = static_cast<ReadPICSXObject *>(g_lingo->_state->me.u.obj);
	if (!me->_frame) {
		g_lingo->push(Datum(0));
		return;
	}

	Datum d;
	d.type = PICTUREREF;
	d.u.picture = new PictureReference;
	d.u.picture->_picture = new Picture(*me->_frame);
	// The XObject changes the transfer mode of every frame to transparent
	d.u.picture->_isTransparent = true;
	g_lingo->push(d);
}

} // End of namespace Director
