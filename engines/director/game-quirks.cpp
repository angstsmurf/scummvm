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

#include "common/compression/dcl_installer.h"
#include "common/compression/stuffit.h"
#include "common/compression/vise.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/hashmap.h"
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/platform.h"
#include "common/punycode.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/tokenizer.h"
#include "director/director.h"
#include "director/movie.h"
#include "director/util.h"
#include "director/window.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/xtras/s/smacker.h"

namespace Director {

class CachedArchive : public Common::Archive {
public:
	struct InputEntry {
		Common::Path name;

		const byte *data;
		uint32 size;

		InputEntry(Common::String n, const byte *d, uint32 s) : name(n), data(d), size(s) {}
	};

	typedef Common::List<InputEntry> FileInputList;

	CachedArchive(const FileInputList &files);
	~CachedArchive() override;

	bool hasFile(const Common::Path &path) const override;
	int listMembers(Common::ArchiveMemberList &list) const override;
	const Common::ArchiveMemberPtr getMember(const Common::Path &path) const override;
	Common::SeekableReadStream *createReadStreamForMember(const Common::Path &path) const override;
private:
	struct Entry {
		const byte *data;
		uint32 size;
	};

	typedef Common::HashMap<Common::Path, Entry, Common::Path::IgnoreCase_Hash, Common::Path::IgnoreCase_EqualTo> FileMap;
	FileMap _files;
};

struct CachedFile {
	const char *target;
	Common::Platform platform;

	const char *fileName;
	const byte *data;
	int32 size;			// Specify -1 if strlen(data) is the size
} const cachedFiles[] = {
	{
		"directortest", Common::kPlatformUnknown,
		"0testfile",
			(const byte *)"", 0
	},
	{ "nine", Common::kPlatformWindows,
		"TRIBECA.ini",
			(const byte *)"[Main]\r\nCDROM=d:", -1
	},
	{ "trektech", Common::kPlatformWindows,
		"NCC1701D.INI",
			(const byte *)"cdromdrive=D\n", -1
	},
	{ "myneighborhood", Common::kPlatformWindows,
		"MNHood.PRF",	// Written by the installer
			(const byte *)"Drive=D", -1
	},
	{ "wolfgang", Common::kPlatformUnknown,
		"WOLFGANG.dat",	// It needs an empty file
			(const byte *)"", 0
	},
	{ "teamxtreme1", Common::kPlatformWindows,
		// In Operation: Weather Disaster, the game will try and check if the
		// save file exists with getNthFileNameInFolder before attempting to
		// read it with FileIO (which uses the save data store).
		"WINDOWS/TXSAVES",
			(const byte *)"", 0
	},
	{ "teamxtreme2", Common::kPlatformWindows,
		// In Operation: Eco-Nightmare, the game will try and check if the
		// save file exists with getNthFileNameInFolder before attempting to
		// read it with FileIO (which uses the save data store).
		"WINDOWS/TX2SAVES",
			(const byte *)"", 0
	},
	{ "paws", Common::kPlatformWindows,
		// PAWS: Personal Automated Wagging System checks a file to determine
		// the location of the CD.
		"INSTALL.INF",
			(const byte *)"CDDrive=D:\\\r\nSourcePath=D:\\\r\nDestPath=C:\\", -1
	},
	{"tkkg1", Common::kPlatformWindows,
		// TKKG1 checks a file to determine the location of the CD.
		"PATH.INI",
		(const byte *)"[cd-path]\r\npath=d:\\\r\n", -1
	},
	{"tkkg2", Common::kPlatformWindows,
		// TKKG2 checks a file to determine the location of the CD.
		"PATH.INI",
		(const byte *)"[cd-path]\r\npath=d:\\\r\n", -1
	},
	{"tkkg3", Common::kPlatformWindows,
		// TKKG3 checks a file to determine the location of the CD.
		"PATH.INI",
		(const byte *)"[cd-path]\r\npath=d:\\\r\n", -1
	},
	{"tkkg4", Common::kPlatformWindows,
		// TKKG4 checks a file to determine the location of the CD.
		"PATH.INI",
		(const byte *)"[cd-path]\r\npath=d:\\\r\n", -1
	},
	{"tkkg5", Common::kPlatformWindows,
		"TKKG_5.ini",
		(const byte *)"[CD]\r\npath=d\r\n", -1
	},
	{"tkkg6", Common::kPlatformWindows,
		"TKKG_6.ini",
		(const byte *)"[CD]\r\npath=d\r\n", -1
	},
	{"tkkg7", Common::kPlatformWindows,
		"TKKG_7.ini",
		(const byte *)"[CDpath]\r\npath=d:\\\r\n", -1
	},
	{"tkkg8", Common::kPlatformWindows,
		"TKKG_8.ini",
		(const byte *)"[CDpath]\r\npath=d:\\\r\n", -1
	},
	{"tkkg9", Common::kPlatformWindows,
		"TKKG_9.ini",
		(const byte *)"[CDpath]\r\npath=d:\\\r\n", -1
	},
	{"oscar5", Common::kPlatformWindows,
		"Oscar_Be.ini",
		(const byte *)"[CDpath]\r\npath=d:\\\r\n", -1
	},

	// Professor Finkle's Times Table Factory has an installer that copies a bunch of empty files,
	// which the game gets upset about if they don't exist.
	{"finkletimes", Common::kPlatformWindows, "finkle.ini", (const byte *)"", 0},
	{"finkletimes", Common::kPlatformWindows, "beatswch.txt", (const byte *)"", 0},
	{"finkletimes", Common::kPlatformWindows, "fctrlist.txt", (const byte *)"", 0},
	{"finkletimes", Common::kPlatformWindows, "gridscor.txt", (const byte *)"", 0},
	{"finkletimes", Common::kPlatformWindows, "jokelist.txt", (const byte *)"", 0},
	{"finkletimes", Common::kPlatformWindows, "lastplay.txt", (const byte *)"", 0},
	{"finkletimes", Common::kPlatformWindows, "lernscor.txt", (const byte *)"", 0},
	{"finkletimes", Common::kPlatformWindows, "namelist.txt", (const byte *)"", 0},
	{"finkletimes", Common::kPlatformWindows, "userlist.txt", (const byte *)"", 0},

	// Mission Code: Millennium expects the installer to have added an empty save file.
	{"mcmillennium", Common::kPlatformWindows, "pc/players", (const byte *)"", 0},

	// Noir has a config file which it expects to contain information about the system paths.
	{"noir", Common::kPlatformWindows, "NOIRCNFG.TXT", (const byte *)"1 C:\\ C:\\", -1},

	// Pingu: A Barrel of Fun! expects a text file containing system paths to be written by InstallShield,
	// and the placeholder text file in the archive will not work.
	{ "pingu1", Common::kPlatformWindows, "PINGUDRV.PNG", (const byte *)"C:\\\r\nC:\\\r\nD:\\\r\n", -1},
	{ "pingu1", Common::kPlatformWindows, "CHECKDRV.PNG", (const byte *)"D:\\\r\n", -1},

	// Stephen King's F13 reads the install folder from the file its installer
	// writes into the Windows system folder. The Mac disc carries a copy of it.
	{ "f13", Common::kPlatformWindows, "ajsoftdat.ini",
		(const byte *)"[Prefs]\r\nInstallDirectory=C:\\\r\nCDROM=D:\r\n", -1},

	// The Jolly Postman's Party reads the CD path from a file which its installer fills in.
	{ "jollypost2", Common::kPlatformWindows, "jpp.ini", (const byte *)"D:\r\n", -1},

	{ "frankenstein", Common::kPlatformWindows, "GAMEFILE/VOLUME", (const byte *)"D:\\", -1},
	{ "frankenstein", Common::kPlatformMacintosh, "GAMEFILE/VOLUME", (const byte *)"@", -1},

	{ nullptr, Common::kPlatformUnknown, nullptr, nullptr, 0 }
};

struct SaveFilePath {
	const char *target;
	Common::Platform platform;
	const char *path;
} const saveFilePaths[] = {
	{ "darkeye", Common::kPlatformWindows, "SAVEDDKY/" },
	{ "missionplanetx", Common::kPlatformWindows, "" },
	{"simpsonsstudio", Common::kPlatformWindows, "SIMPSONS/SUPPORT/TOONDATA/"},
	{"simpsonsstudio", Common::kPlatformMacintosh, "SIMPSONS/SUPPORT/TOONDATA/"},
	{ nullptr, Common::kPlatformUnknown, nullptr },
};

static bool quirkSmacker(const Common::String &whichDocument) {
	Common::StringTokenizer tok(whichDocument);
	Common::String videoFile = tok.nextToken();
	SmackerXtra::playSmacker(videoFile, g_director->getCurrentMovie()->_movieRect, true);
	return true;
}

// Show a document or a folder of the game in the program that the player's
// system has for it. Anything that could run code is left alone
static bool quirkOpenOutside(const Common::String &whichDocument) {
	static const char *const extensions[] = { ".avi", ".bmp", ".doc", ".jpg", ".mov", ".mpg", ".pdf", ".rtf", ".tga", ".tif", ".txt", nullptr };

	if (!g_system->hasFeature(OSystem::kFeatureOpenUrl))
		return false;

	Common::String document = whichDocument;
	const Common::String root = g_director->getCurrentAbsolutePath();	// the moviePath
	if (document.hasPrefixIgnoreCase(root))
		document = document.substr(root.size());

	// Only goes down from the game folder
	Common::FSNode node(ConfMan.getPath("path"));
	Common::StringTokenizer tok(document, "\\/");
	while (!tok.empty()) {
		const Common::String name = tok.nextToken();
		if (name.empty())
			continue;
		Common::FSList children;
		bool found = false;
		if (!node.getChildren(children, Common::FSNode::kListAll, true))
			return false;
		for (auto &child : children) {
			if (child.getName().equalsIgnoreCase(name)) {
				node = child;
				found = true;
				break;
			}
		}
		if (!found) {
			warning("quirkOpenOutside: %s not found", whichDocument.c_str());
			return false;
		}
	}

	if (!node.isDirectory()) {
		bool allowed = false;
		for (const char *const *ext = extensions; *ext; ext++)
			allowed |= node.getName().hasSuffixIgnoreCase(*ext);
		if (!allowed)
			return false;
	}

	Common::String url = "file://";
	const Common::String path = node.getPath().toString('/');
	if (!path.hasPrefix("/"))
		url += '/';
	for (uint i = 0; i < path.size(); i++) {
		const byte c = path[i];
		if (Common::isAlnum(c) || strchr("/-_.~:", c))
			url += c;
		else
			url += Common::String::format("%%%02X", c);
	}
	debugC(1, kDebugEvents, "quirkOpenOutside: %s", url.c_str());
	return g_system->openUrl(url);
}

struct LingoOpenWrapper {
	const char *target;
	Common::Platform platform;
	const char *application;
	bool (*quirk)(const Common::String &whichDocument);	// false if it could not open it
} const lingoOpenWrappers[] = {
	{"noir", Common::kPlatformWindows, "C:\\SPLAY", quirkSmacker },
	// The press kit shows its documents and folders in the Explorer
	{"stalker", Common::kPlatformWindows, "explorer.exe", quirkOpenOutside },
	{ nullptr, Common::kPlatformUnknown, nullptr, nullptr }
};

bool DirectorEngine::lingoOpenWrapper(const char *target, Common::Platform platform, const Common::String &whichApplication, const Common::String &whichDocument) {
	for (auto q = lingoOpenWrappers; q->target != nullptr; q++) {
		if (q->platform == Common::kPlatformUnknown || q->platform == platform)
			if (!strcmp(q->target, target) && whichApplication.equalsIgnoreCase(q->application)) {
				return q->quirk(whichDocument);
			}
	}
	return false;
}

static void quirkWarlock() {
	g_director->_loadSlowdownFactor = 150000;  // emulate a 1x CD drive
	g_director->_fpsLimit = 15;
}

static void quirkLimit15FPS() {
	g_director->_fpsLimit = 15;
}

static void quirkPretend16Bit() {
	g_director->_colorDepth = 16;
}

static void quirkDesktop800x600() {
	// The launcher switches the screen to 800x600 before it starts the projector.
	// At any other size, the projector first asks the player to do so.
	g_director->_wmWidth = 800;
	g_director->_wmHeight = 600;
}

static void quirkMacPortable() {
	// The player's window covers the screen of the computer that the tour came
	// with (0x6a8a), and the movies don't tell its size
	g_director->_videoWorksWidth = 640;
	g_director->_videoWorksHeight = 400;
}

static void quirkForceFileIOXObj() {
	g_director->_fileIOType = kXObj;
}

static void quirkForceFileIOXtra() {
	g_director->_fileIOType = kXtraObj;
}

static void quirkVideoForWindowsPalette() {
	g_director->_vfwPaletteHack = true;
}

static void quirkHollywoodHigh() {
	// Hollywood High demo has a killswitch that stops playback
	// if the year is after 1996.
	g_director->_forceDate.tm_year = 1996 - 1900;
	g_director->_forceDate.tm_mon = 0;
	g_director->_forceDate.tm_mday = 1;
	g_director->_forceDate.tm_wday = 0;
}

static void quirkLzone() {
	SearchMan.addSubDirectoryMatching(g_director->_gameDataDir, "win_data", 0, 2);
}

// The scripts play the sound effects from the folders "*Human:*HumanP" and
// "*Human:*Human7". A name can't have a '*' on Windows, and the known copy of
// the demo has them as "+Human/_HumanP" and "+Human/_Human7".
static void quirkBigTimeMovieMac() {
	static const char *const folders[] = { "HumanP", "Human7" };
	for (auto &folder : folders) {
		Common::String archiveName = Common::String::format("bigtimemovie-%s", folder);
		// The quirks run again whenever the game lists a folder
		if (SearchMan.hasArchive(archiveName))
			continue;

		Common::FSNode node = g_director->_gameDataDir.getChild("BigTime Demo").getChild("+Human").getChild(Common::String("_") + folder);
		if (!node.isDirectory())
			continue;

		Common::Path prefix("BigTime Demo");
		prefix.joinInPlace(Common::punycode_encodefilename(Common::U32String("*Human")));
		prefix.joinInPlace(Common::punycode_encodefilename(Common::U32String(Common::String("*") + folder)));
		SearchMan.add(archiveName, new Common::FSDirectory(prefix, node));
	}
}

static void quirkJollyPost() {
	// Each user has a folder with files of the same names
	g_director->_fileIOKeepFolder = true;

	// The Windows installer copies the user data files next to the projector
	SearchMan.addSubDirectoryMatching(g_director->_gameDataDir, "INSTDATA/INDATA", 0, 5);
}

static void quirkMcLuhanWin() {
	g_director->_extraSearchPath.push_back("mcluhan\\");
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	fontMan->loadWindowsFont("MCLUHAN/SYSTEM/MCBOLD13.FON");
	fontMan->loadWindowsFont("MCLUHAN/SYSTEM/MCLURG__.FON");
	fontMan->loadWindowsFont("MCLUHAN/SYSTEM/MCL1N___.FON");
}

static void quirkMyWorldWin() {
	// Installed into Windows by the setup program
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	fontMan->loadWindowsFont("VARIOUS/MYWLD18.FON");
	fontMan->loadWindowsFont("VARIOUS/MYWLD20.FON");
	fontMan->loadWindowsFont("VARIOUS/MYWLD24.FON");
	// The projector sets them as the textFont of a field, to see if they exist
	fontMan->registerFontName("Tom 18-serif condensed");
	fontMan->registerFontName("Tom 20-serif light");
	fontMan->registerFontName("Tom 24-serif light");
}

// Safecracker's European releases name each language's projector after a
// language code: "sc_fra.exe" on Windows, "SafeCracker (FRA)" on Mac
static const char *safecrackerLangCode(Common::Language language) {
	static const struct {
		Common::Language language;
		const char *code;
	} codes[] = {
		{ Common::FR_FRA, "fra" },
		{ Common::DE_DEU, "ger" },
		{ Common::IT_ITA, "ita" },
		{ Common::NL_NLD, "nl" },
		{ Common::ES_ESP, "spa" },
		{ Common::SV_SWE, "swe" },
	};

	for (auto &c : codes) {
		if (c.language == language)
			return c.code;
	}
	return "eng";
}

static Common::File *openSafecrackerInstaller(const char *installerName) {
	Common::File *installer = new Common::File();
	if (!installer->open(Common::Path(installerName))) {
		warning("quirkSafecrackerWin(): Cannot open installer \"%s\"", installerName);
		delete installer;
		return nullptr;
	}
	return installer;
}

// Mounts the files inside the installer on the CD and runs the projector
// from there, so that the game can be played without installing it
static void quirkSafecrackerWin() {
	const char *installerName = "sc32inst.exe";
	if (!g_director->getRawEXEName().equalsIgnoreCase(installerName))
		return;

	// The English DreamCatcher release has an Installer VISE executable.
	// The archive readers take ownership of the stream and delete it when
	// loading fails, so the file is opened again for the second reader.
	Common::File *installer = openSafecrackerInstaller(installerName);
	if (!installer)
		return;

	Common::Archive *archive = Common::createWinVISEArchive(installer);
	if (archive) {
		SearchMan.add(installerName, archive, 5);
		g_director->_exeNameOverride = "sc_eng.exe";
		return;
	}

	// The European multi-language release has another installer, holding
	// the projector and movies for each language
	installer = openSafecrackerInstaller(installerName);
	if (!installer)
		return;

	archive = Common::createDCLInstallerArchive(installer);
	if (!archive) {
		warning("quirkSafecrackerWin(): Failed to open installer \"%s\"", installerName);
		return;
	}

	SearchMan.add(installerName, archive, 5);
	g_director->_exeNameOverride = Common::String::format("sc_%s.exe", safecrackerLangCode(g_director->getLanguage()));
}

// Mounts the files inside an Installer VISE archive on a Mac CD, so that
// the projector can run from there without installing the game
static bool mountMacVISEInstaller(const char *installerName) {
	Common::SeekableReadStream *installer = Common::MacResManager::openFileOrDataFork(installerName);
	if (!installer) {
		warning("mountMacVISEInstaller(): Cannot open installer \"%s\"", installerName);
		return false;
	}

	Common::Archive *archive = Common::createMacVISEArchive(installer);
	if (!archive) {
		warning("mountMacVISEInstaller(): Failed to open installer \"%s\"", installerName);
		delete installer;
		return false;
	}

	SearchMan.add(installerName, createMacRomanPathArchive(archive, installer), 5);
	return true;
}

// The European Mac release has the projectors for all languages in one
// Installer VISE archive on the CD, each in a "SafeCracker (XXX)" folder
static void quirkSafecrackerMac() {
	// The detection entry holds the punycode-encoded file name
	if (g_director->getRawEXEName() != "xn--Install Safecracker-jo0l")
		return;

	if (!mountMacVISEInstaller("Install Safecracker\xe2\x84\xa2"))
		return;

	Common::String lang = safecrackerLangCode(g_director->getLanguage());
	lang.toUppercase();

	g_director->_exeNameOverride = Common::String::format("SafeCracker\xe2\x84\xa2 (%s):SafeCracker\xe2\x84\xa2 PPC (%s)", lang.c_str(), lang.c_str());
}

// The Mac side of the hybrid CD has the projector, Main.dxr and the Xtras
// only inside its Installer VISE archive; the movies are on the CD
static void quirkEgyptMac() {
	if (g_director->getRawEXEName() != "Install Egypt")
		return;

	if (!mountMacVISEInstaller("Install Egypt"))
		return;

	g_director->_exeNameOverride = "Montparnasse - La 5eme:Egypt:Egypt";
}

// The Mac CD has the projector and its sounds only inside StuffIt
// archives, which an installer program unpacks to the hard disk; the
// movies and videos are on the CD
static void quirkIronHelixMac() {
	const char *installerName;
	const char *projector;
	if (g_director->getRawEXEName() == "xn--Iron Helix Installer-yh7l") {
		installerName = "Iron Helix\xe2\x84\xa2 Installer";
		projector = "Iron Helix\xe2\x84\xa2:Iron Helix\xe2\x84\xa2";
	} else if (g_director->getRawEXEName() == "xn--Iron Helix Minimum Installer-g11r") {
		installerName = "Iron Helix\xe2\x84\xa2 Minimum Installer";
		projector = "Iron Helix\xe2\x84\xa2 Minimum:Iron Helix\xe2\x84\xa2 Minimum";
	} else {
		return;
	}

	// The quirks run again whenever the game lists a folder
	if (SearchMan.hasArchive(installerName)) {
		g_director->_exeNameOverride = projector;
		return;
	}

	Common::SeekableReadStream *installer = Common::MacResManager::openFileOrDataFork(installerName);
	if (!installer) {
		warning("quirkIronHelixMac(): Cannot open installer \"%s\"", installerName);
		return;
	}

	// The archive takes the stream, even when it fails
	Common::Archive *archive = Common::createStuffItArchive(installer);
	if (!archive) {
		warning("quirkIronHelixMac(): Failed to open installer \"%s\"", installerName);
		return;
	}

	SearchMan.add(installerName, createMacRomanPathArchive(archive, nullptr), 5);
	g_director->_exeNameOverride = projector;
}

static void quirkTrekTechWin() {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	fontMan->loadWindowsFont("TREKCON4.FON");
}

static void quirkTrekGuideTNGWin() {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	fontMan->loadWindowsFont("OMNI2/TREKENCY.FON");
	fontMan->loadWindowsFont("OMNI2/TREKOMNI.FON");
}


static void quirkPipCatalog() {
	g_director->_dirSeparator = '/';
}

static void quirkMcLuhanMac() {
	Common::SeekableReadStream *installer = Common::MacResManager::openFileOrDataFork("Understanding McLuhan Installer");

	if (!installer) {
		warning("quirkMcLuhanMac(): Cannot open installer file");
		return;
	}

	Common::Archive *archive = Common::createMacVISEArchive(installer);

	if (!archive) {
		warning("quirkMcLuhanMac(): Failed to open installer");
		return;
	}

	Common::MacResManager font;

	if (!font.open("McLuhan-Regular", *archive)) {
		warning("quirkMcLuhanMac(): Failed to load font file \"McLuhan-Regular\"");
		return;
	}

	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	fontMan->loadFonts(&font);

	delete archive;
	delete installer;
}

const struct Quirk {
	const char *target;
	Common::Platform platform;
	void (*quirk)();
} quirks[] = {
	// Spaceship Warlock is designed to run as quickly as possible on a
	// single speed CD drive; there's often content just before a movie
	// transition which would otherwise get skipped past.
	{ "warlock", Common::kPlatformMacintosh, &quirkWarlock },
	{ "warlock", Common::kPlatformWindows, &quirkWarlock },

	// Eastern Mind sets the score to play back at a high frame rate,
	// however the developers were using slow hardware, so some
	// animations play back much faster than intended.
	// Limit the score framerate to be no higher than 15fps.
	{ "easternmind", Common::kPlatformMacintosh, &quirkLimit15FPS },
	{ "easternmind", Common::kPlatformWindows, &quirkLimit15FPS },

	// Sections of Hell Cab such as the prehistoric times need capped framerate.
	{ "hellcab", Common::kPlatformMacintosh, &quirkLimit15FPS },
	{ "hellcab", Common::kPlatformWindows, &quirkLimit15FPS },

	// Wrath of the Gods has shooting gallery minigames which are
	// clocked to 60fps; in reality this is far too fast to be playable.
	{ "wrath", Common::kPlatformMacintosh, &quirkLimit15FPS },
	{ "wrath", Common::kPlatformWindows, &quirkLimit15FPS },

	{ "hollywoodhigh", Common::kPlatformWindows, &quirkHollywoodHigh },

	{ "bigtimemovie", Common::kPlatformMacintosh, &quirkBigTimeMovieMac },

	{ "lzone", Common::kPlatformWindows, &quirkLzone },

	{ "jollypost1", Common::kPlatformUnknown, &quirkJollyPost },
	{ "jollypost2", Common::kPlatformUnknown, &quirkJollyPost },

	{ "mcluhan", Common::kPlatformWindows, &quirkMcLuhanWin },
	{ "myworld", Common::kPlatformWindows, &quirkMyWorldWin },
	{ "mcluhan", Common::kPlatformMacintosh, &quirkMcLuhanMac },

	// Safecracker can run straight from the installers on its CDs
	{ "safecracker", Common::kPlatformWindows, &quirkSafecrackerWin },
	{ "safecracker", Common::kPlatformMacintosh, &quirkSafecrackerMac },
	{ "egypt", Common::kPlatformMacintosh, &quirkEgyptMac },
	{ "ironhelix", Common::kPlatformMacintosh, &quirkIronHelixMac },

	// Star Trek titles install fonts into the system
	{ "trektech", Common::kPlatformWindows, &quirkTrekTechWin },
	{ "trekguidetng", Common::kPlatformWindows, &quirkTrekGuideTNGWin },

	// Pippin game that uses Unix path separators rather than Mac
	{ "pipcatalog", Common::kPlatformPippin, &quirkPipCatalog },

	// Some games expect the desktop size that their launcher sets
	{ "barbpauper", Common::kPlatformWindows, &quirkDesktop800x600 },
	{ "macportable", Common::kPlatformMacintosh, &quirkMacPortable },

	// Some games pop up a nag mesasage if the color depth isn't exactly 16 bit.
	{ "badday", Common::kPlatformWindows, &quirkPretend16Bit },
	{ "badday", Common::kPlatformMacintosh, &quirkPretend16Bit },
	{ "vnc", Common::kPlatformWindows, &quirkPretend16Bit },
	{ "vnc", Common::kPlatformMacintosh, &quirkPretend16Bit },
	{ "finkletimes", Common::kPlatformWindows, &quirkPretend16Bit },
	{ "finkletimes", Common::kPlatformMacintosh, &quirkPretend16Bit },
	{ "flipper", Common::kPlatformMacintosh, &quirkPretend16Bit },
	{ "flipper", Common::kPlatformWindows, &quirkPretend16Bit },
	{ "incarnatia", Common::kPlatformMacintosh, &quirkPretend16Bit },
	{ "incarnatia", Common::kPlatformWindows, &quirkPretend16Bit },
	{ "loewe4", Common::kPlatformWindows, &quirkPretend16Bit },

	// The standard FileIO xlib exists as both an XObject and Xtra version, with similar functionality
	// but incompatible APIs.
	// We don't currently do any kind of introspection apart from filename, so for now here's a hint.
	// Puppet Motel New Edition includes the Xtra edition in the Xtra folder, but embeds the XObject
	// in the projector as a resource. New edition expects Xtra, old edition is D4 and won't be affected.
	{ "puppetmotel", Common::kPlatformWindows, &quirkForceFileIOXtra },
	{ "puppetmotel", Common::kPlatformMacintosh, &quirkForceFileIOXtra },

	// Pink Gear Collection uses the Xtra version, but loads it manually with openXLib.
	{ "pinkgear", Common::kPlatformWindows, &quirkForceFileIOXtra },
	{ "pinkgear", Common::kPlatformMacintosh, &quirkForceFileIOXtra },

	// Stay Tooned is D5, but expects the XObject version to be used.
	{ "staytooned", Common::kPlatformWindows, &quirkForceFileIOXObj },
	{ "staytooned", Common::kPlatformMacintosh, &quirkForceFileIOXObj },

	// Noir is D5, but expects the XObject version to be used.
	{ "noir", Common::kPlatformWindows, &quirkForceFileIOXObj },

	// Ingenious bundles both the Xtra and XObject editions in the Xtra folder, but expects the XObject
	// version to be available.
	{ "ingenious", Common::kPlatformWindows, &quirkForceFileIOXObj },
	{ "ingenious", Common::kPlatformMacintosh, &quirkForceFileIOXObj },

	// McKenzie & Co. uses a greyscale palette in 8-bit mode, along with the standard 16 colour Windows palette.
	// Remove the 16-colours from the video decoder.
	{"mckenzie", Common::kPlatformWindows, &quirkVideoForWindowsPalette },

	{ nullptr, Common::kPlatformUnknown, nullptr }
};

void DirectorEngine::gameQuirks(const char *target, Common::Platform platform) {
	for (auto q = quirks; q->target != nullptr; q++) {
		if (q->platform == Common::kPlatformUnknown || q->platform == platform)
			if (!strcmp(q->target, target)) {
				debugC(1, kDebugLoading, "Applying quirk for the target %s", target);

				q->quirk();
				break;
			}
	}

	CachedArchive::FileInputList list;
	for (auto f = cachedFiles; f->target != nullptr; f++) {
		if (f->platform == Common::kPlatformUnknown || f->platform == platform)
			if (!strcmp(f->target, target)) {
				int32 size = f->size;
				if (size == -1)
					size = strlen((const char *)f->data);
				list.push_back(CachedArchive::InputEntry(f->fileName, f->data, size));

				debugC(1, kDebugLoading, "Added file '%s' of size %d to the file cache", f->fileName, size);
			}
	}

	for (auto f = saveFilePaths; f->target != nullptr; f++) {
		if (f->platform == Common::kPlatformUnknown || f->platform == platform)
			if (!strcmp(f->target, target)) {
				// Inject files from the save game storage into the path
				// As save games are name-mangled by FileIO, demangle them here
				Common::String prefix = savePrefix() + '*';
				for (auto &it : listOwnSavefiles(prefix)) {
					Common::String demangled = f->path + it.substr(prefix.size() - 1);
					if (demangled.hasSuffixIgnoreCase(".txt")) {
						demangled = demangled.substr(0, demangled.size() - 4);
					}
					list.push_back(CachedArchive::InputEntry(demangled, nullptr, 0));
				}
			}

	}

	if (!list.empty()) {
		CachedArchive *archive = new CachedArchive(list);

		// If gameQuirks is called as an update we need to remove the old quirks cache
		// archive before adding the new one.
		if (SearchMan.hasArchive(kQuirksCacheArchive)) {
			SearchMan.remove(kQuirksCacheArchive);
		}

		// The order of precedence for file loading should be:
		// - Save system
		// - Quirks list
		// - File system
		SearchMan.add(kQuirksCacheArchive, archive, 5);
	}
}

void DirectorEngine::loadSlowdownCooloff(uint32 delay) {
	if (_loadSlowdownFactor)
		_loadSlowdownCooldownTime = g_system->getMillis() + delay;
}

/*****************
 * CachedArchive
 *****************/

CachedArchive::CachedArchive(const FileInputList &files)
	: _files() {
	for (FileInputList::const_iterator i = files.begin(); i != files.end(); ++i) {
		Entry entry;

		entry.data = i->data;
		entry.size = i->size;

		Common::Path name = i->name;
		name.toLowercase();
		_files[name] = entry;
	}
}

CachedArchive::~CachedArchive() {
	_files.clear();
}

bool CachedArchive::hasFile(const Common::Path &path) const {
	return (_files.find(path) != _files.end());
}

int CachedArchive::listMembers(Common::ArchiveMemberList &list) const {
	int count = 0;

	for (FileMap::const_iterator i = _files.begin(); i != _files.end(); ++i) {
		list.push_back(Common::ArchiveMemberList::value_type(new Common::GenericArchiveMember(i->_key, *this)));
		++count;
	}

	return count;
}

const Common::ArchiveMemberPtr CachedArchive::getMember(const Common::Path &path) const {
	if (!hasFile(path))
		return Common::ArchiveMemberPtr();

	return Common::ArchiveMemberPtr(new Common::GenericArchiveMember(path, *this));
}

Common::SeekableReadStream *CachedArchive::createReadStreamForMember(const Common::Path &path) const {
	FileMap::const_iterator fDesc = _files.find(path);
	if (fDesc == _files.end())
		return nullptr;

	return new Common::MemoryReadStream(fDesc->_value.data, fDesc->_value.size, DisposeAfterUse::NO);
}


} // End of namespace Director
