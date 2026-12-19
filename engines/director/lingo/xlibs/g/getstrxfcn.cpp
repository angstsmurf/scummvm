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
#include "director/archive.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/g/getstrxfcn.h"

/**************************************************
 *
 * USED IN:
 * amandastories
 *
 **************************************************/

/*
 * GetStr(name)
 *   Returns the text of the named 'CSTR' resource
 */

namespace Director {

const char *const GetStrXFCN::xlibName = "GetStr";
const XlibFileDesc GetStrXFCN::fileNames[] = {
	{ "GetStr",	nullptr },
	{ nullptr,	nullptr },
};

static const BuiltinProto builtins[] = {
	{ "GetStr", GetStrXFCN::m_GetStr, 1, 1, 300, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void GetStrXFCN::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void GetStrXFCN::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

void GetStrXFCN::m_GetStr(int nargs) {
	ARGNUMCHECK(1);

	const uint32 tag = MKTAG('C', 'S', 'T', 'R');
	Common::String name = g_lingo->pop().asString();
	Common::String result;

	for (auto &it : g_director->_allOpenResFiles) {
		if (!g_director->_allSeenResFiles.contains(it))
			continue;

		Archive *archive = g_director->_allSeenResFiles[it].get();
		uint16 id = archive->findResourceID(tag, name, true);
		if (id == 0xFFFF)
			continue;

		Common::SeekableReadStreamEndian *stream = archive->getResource(tag, id);
		result = stream->readString(0, stream->size());
		delete stream;
		g_lingo->push(result);
		return;
	}

	warning("GetStrXFCN::m_GetStr: no CSTR resource named '%s'", name.c_str());
	g_lingo->push(result);
}

} // End of namespace Director
