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

/*************************************
 *
 * USED IN:
 * The Rosetta Stone (Mac)
 *
 *************************************/

/*
 * GetDir 2.2, an XFCN by Frederic Rinaldi, 1990. From its help text:
 *
 * GetDir(<pathName>[,<a|f|d[+]>][,<filter 1>[,<filter N>]])
 *
 * Lists all entries (the default), the files or the folders of a folder, one
 * on each line. "+" also lists its subfolders. A folder's name ends in a colon.
 * A filter is a letter, an operator and a value: "t=TEXT" keeps the files of
 * that type, "c=ttxt" those of that creator. "o=" selects what is written about
 * each entry, by default "n", its name.
 *
 * Errors are returned as a text that starts with "Error : ".
 */

#include "common/macresman.h"

#include "director/director.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/xlibs/g/getdirxfcn.h"

namespace Director {

const char *const GetDirXFCN::xlibName = "GetDir";
const XlibFileDesc GetDirXFCN::fileNames[] = {
	{ "GetDir",		nullptr },
	{ nullptr,		nullptr },
};

static const BuiltinProto builtins[] = {
	{ "GetDir", GetDirXFCN::m_GetDir, -1, 0, 300, FBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void GetDirXFCN::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void GetDirXFCN::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

namespace {

struct GetDirOptions {
	char mode = 'A';
	bool recursive = false;
	Common::String type;
	Common::String creator;
};

struct IgnoreCaseLess {
	bool operator()(const Common::String &a, const Common::String &b) const {
		return a.compareToIgnoreCase(b) < 0;
	}
};

// The volume name may be any, as for listFolder()
Common::Path findOnVolume(const Common::String &path, bool directory) {
	Common::Path result = findAbsolutePath(path, directory);
	if (result.empty())
		result = findAbsolutePath("@:" + path.substr(path.findFirstOf(':') + 1), directory);
	return result;
}

bool matchesFilters(const Common::String &path, const GetDirOptions &options) {
	if (options.type.empty() && options.creator.empty())
		return true;

	Common::MacFinderInfo info;
	if (!Common::MacResManager::getFileFinderInfo(findOnVolume(path, false), info))
		return false;

	return (options.type.empty() || options.type == Common::tag2string(info.type)) &&
		(options.creator.empty() || options.creator == Common::tag2string(info.creator));
}

// "folder" ends in a colon
void listEntries(const Common::String &folder, const GetDirOptions &options, Common::String &result) {
	Common::StringArray entries = listFolder(folder, false);
	Common::StringArray files = listFolder(folder, true);
	// The order of the HFS catalog
	Common::sort(entries.begin(), entries.end(), IgnoreCaseLess());

	for (auto &name : entries) {
		bool isFile = Common::find(files.begin(), files.end(), name) != files.end();

		if (isFile) {
			if (options.mode != 'D' && !name.equals("Icon\r") && matchesFilters(folder + name, options))
				result += name + "\r";
			continue;
		}

		if (options.mode != 'F')
			result += name + ":\r";
		if (options.recursive)
			listEntries(folder + name + ":", options, result);
	}
}

} // End of anonymous namespace

void GetDirXFCN::m_GetDir(int nargs) {
	Common::StringArray args;
	for (int i = 0; i < nargs; i++)
		args.insert_at(0, g_lingo->pop().asString());

	if (args.empty() || args[0].empty()) {
		g_lingo->push(Datum("Error : Missing or empty pathName"));
		return;
	}

	GetDirOptions options;
	for (uint i = 1; i < args.size(); i++) {
		const Common::String &arg = args[i];
		if (arg.empty())
			continue;

		char first = toupper(arg[0]);
		if (arg.size() <= 2 && (first == 'A' || first == 'D' || first == 'F')) {
			options.mode = first;
			options.recursive = arg.size() == 2 && arg[1] == '+';
		} else if (arg.hasPrefixIgnoreCase("t=")) {
			options.type = arg.substr(2);
		} else if (arg.hasPrefixIgnoreCase("c=")) {
			options.creator = arg.substr(2);
		} else if (!arg.equalsIgnoreCase("o=n")) {
			warning("STUB: GetDirXFCN::m_GetDir(): filter '%s' is not supported", arg.c_str());
		}
	}

	Common::String folder = args[0];
	while (folder.hasSuffix(":"))
		folder.deleteLastChar();

	// The name of a volume alone stands for the game folder
	if (folder.contains(':') && findOnVolume(folder, true).empty()) {
		g_lingo->push(Datum("Error : Folder not found"));
		return;
	}

	Common::String result;
	listEntries(folder + ":", options, result);
	if (!result.empty())
		result.deleteLastChar();

	g_lingo->push(Datum(result));
}

} // End of namespace Director
