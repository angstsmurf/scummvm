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

#include "common/punycode.h"
#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/lingo/lingo-codegen.h"

namespace Director {

using namespace Common;

struct ScriptPatch {
	const char *gameId;
	const char *extra;
	Common::Platform platform; // Specify kPlatformUnknown for skipping platform check
	const char *movie;
	ScriptType type;
	uint16 id;
	uint16 castLib;
	int linenum;
	const char *orig;
	const char *replace;
} const scriptPatches[] = {
	// Garbage at end of script
	{"warlock", nullptr, kPlatformMacintosh, "WARLOCKSHIP:UpForeECall", kScoreScript, 12, DEFAULT_CAST_LIB,
			2, "SS Warlock:DATA:WARLOCKSHIP:Up.GCGunner", ""},
	{"warlock", nullptr, kPlatformMacintosh, "WARLOCKSHIP:UpForeECall", kScoreScript, 12, DEFAULT_CAST_LIB,
			3, "Channels 17 to 18", ""},
	{"warlock", nullptr, kPlatformMacintosh, "WARLOCKSHIP:UpForeECall", kScoreScript, 12, DEFAULT_CAST_LIB,
			4, "Frames 150 to 160", ""},

	// Garbage at end of script
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:HE.Aft", kScoreScript, 8, DEFAULT_CAST_LIB,
			2, "SS Warlock:DATA:WARLOCKSHIP:HangStairsFore", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:HE.Aft", kScoreScript, 8, DEFAULT_CAST_LIB,
			3, "Channels 4 to 5", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:HE.Aft", kScoreScript, 8, DEFAULT_CAST_LIB,
			4, "Frames 20 to 20", ""},

	// Garbage at end of script
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:ENG:D10", kScoreScript, 8, DEFAULT_CAST_LIB,
			2, "SS Warlock:ENG.Fold:C9", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:ENG:D10", kScoreScript, 8, DEFAULT_CAST_LIB,
			3, "Channels 19 to 20", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:ENG:D10", kScoreScript, 8, DEFAULT_CAST_LIB,
			4, "Frames 165 to 180", ""},

	// Garbage at end of script
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:Up.c2", kScoreScript, 10, DEFAULT_CAST_LIB,
			2, "Frames 150 to 160", ""},

	// Garbage at end of script
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:Up.ForeECall", kScoreScript, 12, DEFAULT_CAST_LIB,
			2, "SS Warlock:DATA:WARLOCKSHIP:Up.GCGunner", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:Up.ForeECall", kScoreScript, 12, DEFAULT_CAST_LIB,
			3, "Channels 17 to 18", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:Up.ForeECall", kScoreScript, 12, DEFAULT_CAST_LIB,
			4, "Frames 150 to 160", ""},

	// Garbage at end of script
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:Up.B2", kScoreScript, 9, DEFAULT_CAST_LIB,
			2, "SS Warlock:DATA:WARLOCKSHIP:Up.GCGunner", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:Up.B2", kScoreScript, 9, DEFAULT_CAST_LIB,
			3, "Channels 17 to 18", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:Up.B2", kScoreScript, 9, DEFAULT_CAST_LIB,
			4, "Frames 150 to 160", ""},

	// Garbage at end of script
	{"warlock", nullptr, kPlatformMacintosh, "DATA:BELSHAZZAR:STELLA:ORIGIN", kScoreScript, 12, DEFAULT_CAST_LIB,
			2, "Frames 1 to 1", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:BELSHAZZAR:STELLA:ORIGIN", kScoreScript, 13, DEFAULT_CAST_LIB,
			2, "Frames 1 to 1", ""},

	// Garbage at end of script
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:HangHallAft", kScoreScript, 7, DEFAULT_CAST_LIB,
			2, "SS Warlock:DATA:WARLOCKSHIP:HangStairsFore", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:HangHallAft", kScoreScript, 7, DEFAULT_CAST_LIB,
			3, "Channels 4 to 5", ""},
	{"warlock", nullptr, kPlatformMacintosh, "DATA:WARLOCKSHIP:HangHallAft", kScoreScript, 7, DEFAULT_CAST_LIB,
			4, "Frames 20 to 20", ""},

	// Stray 'then' (obvious copy/paste error)
	{"warlock", nullptr, kPlatformMacintosh, "DATA:K:KT:OutMarauderKT", kMovieScript, 14, DEFAULT_CAST_LIB,
			23, "set Spacesuit = 0 then", "set Spacesuit = 0"},

	// Missing '&'
	{"warlock", nullptr, kPlatformMacintosh, "DATA:NAV:Shared Cast", kMovieScript, 510, DEFAULT_CAST_LIB,
			19, "alert \"Failed Save.\" & return & \"Error message number: \" string ( filer )",
				"alert \"Failed Save.\" & return & \"Error message number: \" & string ( filer )"},

	// Garbage at end of script
	{"warlock", "v1.1.3 MPC", kPlatformWindows, "WRLCKSHP:UpForeECall", kScoreScript, 12, DEFAULT_CAST_LIB,
			2, "SS Warlock:DATA:WARLOCKSHIP:Up.GCGunner", ""},
	{"warlock", "v1.1.3 MPC", kPlatformWindows, "WRLCKSHP:UpForeECall", kScoreScript, 12, DEFAULT_CAST_LIB,
			3, "Channels 17 to 18", ""},
	{"warlock", "v1.1.3 MPC", kPlatformWindows, "WRLCKSHP:UpForeECall", kScoreScript, 12, DEFAULT_CAST_LIB,
			4, "Frames 150 to 160", ""},

	// Missing '&'
	{"warlock", nullptr, kPlatformUnknown, "NAV:Shared Cast", kMovieScript, 510, DEFAULT_CAST_LIB,
			23, "alert \"Failed Save.\" & return & \"Error message number: \" string ( filer )",
				"alert \"Failed Save.\" & return & \"Error message number: \" & string ( filer )"},

	// Non-existent menu cast reference
	{"warlock", nullptr, kPlatformWindows, "STARBIRD:ABOUT", kScoreScript, 4, DEFAULT_CAST_LIB,
			1, "installmenu A13", ""},

	// Typo
	{"rodneyfs", nullptr, kPlatformMacintosh, "Shared Cast", kMovieScript, 496, DEFAULT_CAST_LIB,
			7, "if the soundLevel <> 7 then set the the soundLevel to 7", "if the soundLevel <> 7 then set the soundLevel to 7"},

	// Patching dead loop which was fixed in v2
	{"lzone", "", kPlatformMacintosh, "DATA:R-A:Ami-00", kScoreScript, 3, DEFAULT_CAST_LIB,
			2, "continue", "go \"OUT\""},

	// Garbage at end of statements
	{"lzone", "", kPlatformMacintosh, "DATA:R-E:ZD2-LAS", kScoreScript, 7, DEFAULT_CAST_LIB,
			4, "go to the frame 0", "go to the frame"},
	{"lzone", "", kPlatformMacintosh, "DATA:R-E:zd1-con1", kScoreScript, 27, DEFAULT_CAST_LIB,
			1, "go to the frame 0", "go to the frame"},
	{"lzone", "", kPlatformMacintosh, "DATA:R-E:zd1-con1", kScoreScript, 30, DEFAULT_CAST_LIB,
			4, "go the frame 0", "go to the frame"},
	{"lzone", "", kPlatformMacintosh, "DATA:R-G:st-c", kScoreScript, 14, DEFAULT_CAST_LIB,
			1, "go to the frame 0", "go to the frame"},
	{"lzone", "", kPlatformMacintosh, "DATA:R-G:st-d.mo", kScoreScript, 4, DEFAULT_CAST_LIB,
			1, "go to the frame 0", "go to the frame"},
	{"lzone", "", kPlatformMacintosh, "DATA:R-F:ARCH-U.D-1", kScoreScript, 8, DEFAULT_CAST_LIB,
			1, "GO \"SPACE\" OF MOVIE \"L-ZONE:DATA:R-G:ST-A2\",\"242,197\"",
			   "GO \"SPACE\" OF MOVIE \"L-ZONE:DATA:R-G:ST-A2\""},


	{"lingoexpo", "", kPlatformMacintosh, "Lingo Expo:Navigator", kMovieScript, 9, DEFAULT_CAST_LIB,
			97, "  append(codeExampleList,\"6,301,302,303,304,305,306\")  - KIOSK SCRIPTS",
				"  append(codeExampleList,\"6,301,302,303,304,305,306\")"},


	{"jman", "", kPlatformWindows, "mmm:Mars Space Game 05", kMovieScript, 10, DEFAULT_CAST_LIB,
			68, "set DamageParameter = (gProcessorSpeed/2) + 7)",
				"set DamageParameter = (gProcessorSpeed/2) + 7"},

	{"jman", "", kPlatformWindows, "MMM:Shared Cast B&W", kMovieScript, 323, DEFAULT_CAST_LIB,
			187, "set the trails of sprite 19 to 0", "set the locH of sprite 19 to 408"},
	{"jman", "", kPlatformWindows, "MMM:Shared Cast B&W", kMovieScript, 323, DEFAULT_CAST_LIB,
			188, "set the locH of sprite 19 to 408", "set the locV of sprite 19 to 168"},
	{"jman", "", kPlatformWindows, "MMM:Shared Cast B&W", kMovieScript, 323, DEFAULT_CAST_LIB,
			189, "set the locV of sprite 19 to 168", "set the text of field \"Description\" = description"},
	{"jman", "", kPlatformWindows, "MMM:Shared Cast B&W", kMovieScript, 323, DEFAULT_CAST_LIB,
			190, "set the text of field \"Description\" = description", "set the castnum of sprite 19 to the number of cast \"Description\""},
	{"jman", "", kPlatformWindows, "MMM:Shared Cast B&W", kMovieScript, 323, DEFAULT_CAST_LIB,
			191, "set the castnum of sprite 19 to the number of cast \"Description\"", "updateStage"},
	{"jman", "", kPlatformWindows, "MMM:Shared Cast B&W", kMovieScript, 323, DEFAULT_CAST_LIB,
			192, "updateStage", "set the trails of sprite 19 to 0"},
	// FIXME: the Lingo parser treats ".5" as "5"
	{"jman", "v1.2", kPlatformMacintosh, "Support Files:Mars ESG 07", kMovieScript, 129, DEFAULT_CAST_LIB,
			169, "LoopIt .5", ""},


	{"snh", "Hybrid release", kPlatformWindows, "SNHstart", kMovieScript, 0, DEFAULT_CAST_LIB,
			3, "changedrive", ""}, // HACK: This macro inserts \x01 after the first character in myCD/myHD
	{"snh", "Hybrid release", kPlatformWindows, "SNHstart", kMovieScript, 0, DEFAULT_CAST_LIB,
			6, "set mytest2 = FileIO(mnew, \"read\" mymovie)", "set mytest2 = FileIO(mnew, \"read\", mymovie)"},
	{"snh", "Hybrid release", kPlatformWindows, "SNHstart", kMovieScript, 0, DEFAULT_CAST_LIB,
			14, "set mytest3 = FileIO(mnew, \"read\" mymovie)", "set mytest3 = FileIO(mnew, \"read\", mymovie)"},


	// Ambiguous syntax that's parsed differently between D3 and later versions
	{"henachoco03", "", kPlatformMacintosh, "xn--oj7cxalkre7cjz1d2agc0e8b1cm", kMovieScript, 0, DEFAULT_CAST_LIB,
			183, "locaobject(mLHizikaraHand (rhenka + 1),dotti)", "locaobject(mLHizikaraHand,(rhenka + 1),dotti)"},
	{"henachoco03", "", kPlatformMacintosh, "xn--oj7cxalkre7cjz1d2agc0e8b1cm", kMovieScript, 0, DEFAULT_CAST_LIB,
			196, "locaobject(mRHizikaraHand (rhenka + 1),dotti)", "locaobject(mRHizikaraHand,(rhenka + 1),dotti)"},

	// Same patch applied to the demos, with different line numbers
	{"henachoco03", "Trial Version", kPlatformMacintosh, "ITA Choco", kMovieScript, 0, DEFAULT_CAST_LIB,
			123, "locaobject(mLHizikaraHand (rhenka + 1),dotti)", "locaobject(mLHizikaraHand,(rhenka + 1),dotti)"},
	{"henachoco03", "Trial Version", kPlatformMacintosh, "ITA Choco", kMovieScript, 0, DEFAULT_CAST_LIB,
			136, "locaobject(mRHizikaraHand (rhenka + 1),dotti)", "locaobject(mRHizikaraHand,(rhenka + 1),dotti)"},
	{"henachoco03", "Demo", kPlatformMacintosh, "Muzukashiihon", kMovieScript, 0, DEFAULT_CAST_LIB,
			123, "locaobject(mLHizikaraHand (rhenka + 1),dotti)", "locaobject(mLHizikaraHand,(rhenka + 1),dotti)"},
	{"henachoco03", "Demo", kPlatformMacintosh, "Muzukashiihon", kMovieScript, 0, DEFAULT_CAST_LIB,
			136, "locaobject(mRHizikaraHand (rhenka + 1),dotti)", "locaobject(mRHizikaraHand,(rhenka + 1),dotti)"},


	// The same ambiguous syntax as above, in a different disc
	{"journey2source", "", kPlatformMacintosh, "StartJourney", kScoreScript, 2, DEFAULT_CAST_LIB,
			2, "set DiskChk = FileIO(mnew,\"read\"¬\"The Source:Put Contents on Hard Drive:Journey to the Source:YZ.DATA\")", "set DiskChk = FileIO(mnew,\"read\",¬\"The Source:Put Contents on Hard Drive:Journey to the Source:YZ.DATA\")"},


	// C.H.A.O.S
	{"chaos", "", kPlatformWindows, "Intro", kCastScript, 10, DEFAULT_CAST_LIB,
			9, "rHyperPACo \"blank\", 498, 350 gGenPathWay", "rHyperPACo \"blank\", 498, 350, gGenPathWay"},


	{"smile", "v1.1", kPlatformMacintosh, "SMILE! The Splattering", kScoreScript, 24, DEFAULT_CAST_LIB,
			1, "go to frame \"Info b\"If you have not paid   ", "go to frame \"Info b\""},


	// Hack to fix the undefined sprite collision behaviour relied on by the boar hunt
	{"wrath", "", kPlatformWindows, "57AM1", kMovieScript, 1, DEFAULT_CAST_LIB,
			385, "(StartV57a-6) <=  YesV57a", "    if sprite 5 intersects 3 and StartV57a <=  YesV57a + 16 then"},
	{"wrath", "", kPlatformMacintosh, "Wrath:57AM1", kMovieScript, 1, DEFAULT_CAST_LIB,
			382, "(StartV57a-6) <=  YesV57a", "    if sprite 5 intersects 3 and StartV57a <=  YesV57a + 16 then"},


	{"amandastories", "", kPlatformWindows, "Shared Cast", kMovieScript, 512, DEFAULT_CAST_LIB,
			55, "    set mytest1 = FileIO(mnew, \"read\" mymovie)", "    set mytest1 = FileIO(mnew, \"read\", mymovie)"},
	{"amandastories", "", kPlatformWindows, "Shared Cast", kMovieScript, 512, DEFAULT_CAST_LIB,
			63, "      set mytest2 = FileIO(mnew, \"read\" mymovie)", "      set mytest2 = FileIO(mnew, \"read\", mymovie)"},
	{"amandastories", "", kPlatformWindows, "Shared Cast", kMovieScript, 512, DEFAULT_CAST_LIB,
			70, "          set mytest3 = FileIO(mnew, \"read\" mymovie)", "          set mytest3 = FileIO(mnew, \"read\", mymovie)"},
	{"amandastories", "", kPlatformWindows, "ASstart", kMovieScript, 0, DEFAULT_CAST_LIB,
			5, "  set mytest = FileIO(mnew, \"read\" mymovie)", "  set mytest = FileIO(mnew, \"read\", mymovie)"},
	{"amandastories", "", kPlatformWindows, "ASstart", kMovieScript, 0, DEFAULT_CAST_LIB,
			11, "    set mytest2 = FileIO(mnew, \"read\" mymovie)", "    set mytest2 = FileIO(mnew, \"read\", mymovie)"},
	{"amandastories", "", kPlatformWindows, "ASstart", kMovieScript, 0, DEFAULT_CAST_LIB,
			19, "      set mytest3 = FileIO(mnew, \"read\" mymovie)", "      set mytest3 = FileIO(mnew, \"read\", mymovie)"},


	{"erikotamuraoz", "Demo", kPlatformMacintosh, "Shared Cast", kMovieScript, 391, DEFAULT_CAST_LIB,
			21, "", "end repeat"},


	{"cts", "Metric", kPlatformMacintosh, "CTS", kMovieScript, 0, DEFAULT_CAST_LIB,
			307, "    alert(\"Sorry. No keyword was entered for this recipe.)", "    alert(\"Sorry. No keyword was entered for this recipe.\")"},
	{"cts", "Imperial", kPlatformMacintosh, "CTS", kMovieScript, 0, DEFAULT_CAST_LIB,
			307, "    alert(\"Sorry. No keyword was entered for this recipe.)", "    alert(\"Sorry. No keyword was entered for this recipe.\")"},


	// garbage script
	{"refixion2", "", kPlatformMacintosh, "data:Movie:ROgo", kScoreScript, 3, DEFAULT_CAST_LIB,
			1, "Are you sure to cut off  KANJI Talk", ""},


	// The title in the intro (frames 4 to 9) is scored at 20 fps, but Director 3 took 1.1 to 1.4 s
	// to draw each of these frames on a Mac IIci. Without that, the animation gets far ahead of
	// the CD music. Hold each frame for 66 ticks. The No CD hack has its own delays.
	{"the7colors", "", kPlatformMacintosh, "Opening:Opening3", kMovieScript, 0, DEFAULT_CAST_LIB,
			30, "end Nmovie", "end Nmovie\n\non stepMovie\n  if the frame > 3 and the frame < 10 then delay 66\nend stepMovie"},


	{nullptr, nullptr, kPlatformUnknown, nullptr, kNoneScript, 0, 0, 0, nullptr, nullptr}
};

/*
 * Cosmology of Kyoto has a text entry system, however for the English version
 * at least you are very unlikely to guess the correct sequence of letters that
 * constitute a valid answer. This is an attempt to make things fairer by removing
 * the need for precise whitespace and punctuation. As a fallback, "yes" should
 * always mean a yes response, and "no" should always mean a no response.
 */

const char *const kyotoTextEntryFix = " \
on scrubInput inputString \r\
  set result = \"\" \r\
  repeat with x = 1 to the number of chars in inputString \r\
    if chars(inputString, x, x) = \" \" then continue \r\
	else if chars(inputString, x, x) = \".\" then continue \r\
	else if chars(inputString, x, x) = \"!\" then continue \r\
	else if chars(inputString, x, x) = \"?\" then continue \r\
	else if chars(inputString, x, x) = \"。\" then continue \r\
	else \r\
      set result = result & char x of inputString \r\
	end if \r\
  end repeat \r\
  return result \r\
end \r\
\r\
on checkkaiwa kaiwatrue, kaiwafalse \r\
  global myparadata \r\
  if (keyCode() <> 36) and (keyCode() <> 76) then \r\
    exit \r\
  end if \r\
  put \"Original YES options: \" & kaiwatrue \r\
  put \"Original NO options: \" & kaiwafalse \r\
  -- yes and no should always give consistent results \r\
  if kaiwaans = \"yes\" then \r\
    return \"YES\" \r\
  else if kaiwaans = \"no\" then \r\
    return \"NO\" \r\
  end if \r\
  -- pre-scrub all input and choices to remove effect of whitespace/punctuation \r\
  set kaiwaans = scrubInput(field \"KaiwaWindow\") \r\
  set kaiwatrue = scrubInput(kaiwatrue) \r\
  set kaiwafalse = scrubInput(kaiwafalse) \r\
  repeat with y = 1 to the number of items in kaiwatrue \r\
    if item y of kaiwatrue starts kaiwaans then \r\
      when keyDown then CheckQuit \r\
      put EMPTY into field \"KaiwaWindow\" \r\
      return \"YES\" \r\
    end if \r\
  end repeat \r\
  repeat with n = 1 to the number of items in kaiwafalse \r\
    if item n of kaiwafalse starts kaiwaans then \r\
      when keyDown then CheckQuit \r\
      put EMPTY into field \"KaiwaWindow\" \r\
      return \"NO\" \r\
    end if \r\
  end repeat \r\
    set kaiwafool to scrubInput(\"あほんだら,ばか,うんこ,しっこ,しね,死ね,うるさい,うるせえ,\" & \"fool,simpleton,stupid person,kill,Shut up!,Get out of my hair!\") \r\
  repeat with f = 1 to the number of items in kaiwafool \r\
    if item f of kaiwafool starts kaiwaans then \r\
      myparadata(maddparadata, 2, 1) \r\
      when keyDown then CheckQuit \r\
      put EMPTY into field \"KaiwaWindow\" \r\
      return \"error\" \r\
    end if \r\
  end repeat \r\
  when keyDown then CheckQuit \r\
  put EMPTY into field \"KaiwaWindow\" \r\
  return \"error\" \r\
end \r\
";

/*
 * The Virtual Nightclub codebase is a large mass of spaghetti.
 * All VNC/VNC.EXE is meant to do is play the Thumb Candy logo,
 * then kick over to VNC2/_VNC.DXR which boots the game.
 *
 * However, VNC/VNC.EXE contains an internal copy of the SHARED.DXR similar
 * to the main game in VNC2/SHARED.DXR. The game handles pretty much
 * everything with an event loop in "idle", which (amongst other things)
 * assumes if certain stuff hasn't been initialised, the game has been
 * restarted and it should try and init -some- things (but not call init(),
 * which inits everything).
 *
 * This doesn't really work, as several of the subsystems don't have checks for
 * e.g. "mmxobj", a global object used for controlling the custom movie player.
 * As such, running the game in strict mode will crash on startup.
 * Instead of divining the exact order of operations which narrowly avoids a crash,
 * we can say "idle" isn't needed for the intro and nop it out.
 */
const char *const vncFixIntro = " \
on idle \r\
end \r\
";

/*
 * Virtual Nightclub will try and list all the files from all 26 drive letters
 * to determine which has the CD. This works, but takes forever.
 */

const char *const vncSkipDetection = " \
global cdDriveLetter, gMultiDisk \r\
on findVNCVolume \r\
  set cdDriveLetter to \"D\" \r\
  set gMultiDisk to 1 \r\
  return 1 \r\
end \r\
";

/*
 * Virtual Nightclub has a number of cheat codes for debugging.
 * These are normally enabled by pressing Option + 0, however the
 * released game has this code stubbed out with a return.
 */

const char *const vncEnableCheats = " \
on togCh\r\
  if getFlag(#cheats) then\r\
    setFlag(#cheats, 0)\r\
	setMode(0) -- disable debug logging\r\
    set the foreColor of field \"viewName_cast\" to 255\r\
    alert(\"VNC Cheats off\")\r\
  else\r\
    if platform() < 256 then\r\
      set the textFont of field \"viewName_cast\" to \"Monaco\"\r\
    end if\r\
    set the foreColor of field \"viewName_cast\" to 172\r\
    set the textSize of field \"viewName_cast\" to 9\r\
    setFlag(#cheats)\r\
	setMode(10) -- enable debug logging\r\
    alert(\"VNC Cheats on\")\r\
  end if\r\
end\r\
";

/*
 * AMBER: Journeys Beyond has a check to ensure that the CD and hard disk data are on
 * different drive letters. ScummVM will pretend that every drive letter contains the
 * game contents, so we need to hotpatch the CD detection routine to return D:.
 */
const char *const amberDriveDetectionFix = " \
on GetCDLetter tagFile, discNumber\r\
  return \"D:\"\r\
end \r\
";

/* Frankenstein: Through The Eyes Of The Monster uses a projector FRANKIE.EXE, which calls an
 * identically-named submovie FRANKIE.DIR. For now we can work around this mess by referring to
 * the full "path" of the embedded submovie so path detection doesn't collide with FRANKIE.EXE.
 */
const char *const frankensteinSwapFix = " \
on exitFrame \r\
  go(1, \"FRANKIE\\FRANKIE.DIR\")\r\
end \r\
";

/* GADGET: Past As Future was released on 4 CDs, and detects which CD is present by reading
 * a file "diskid.txt". Replace this with the honour system so we can support merging the
 * contents of all 4 discs.
 */
const char *const gadgetPafDetectionFixAlert = " \
on exitFrame \r\
end \r\
";
const char *const gadgetPafDetectionFix12 = " \
on exitFrame \r\
  go(\"start-ok\")\r\
end \r\
";
const char *const gadgetPafDetectionFix13 = " \
on exitFrame \r\
  go(\"load-ok\")\r\
end \r\
";
const char *const gadgetPafDetectionFix4 = " \
on exitFrame \r\
  go(\"eject1-ok\")\r\
end \r\
";
const char *const gadgetPafDetectionFix6 = " \
on exitFrame \r\
  go(\"eject3-ok\")\r\
end \r\
";
const char *const gadgetPafDetectionFix9 = " \
on exitFrame \r\
  go(\"eject2-ok\")\r\
end \r\
";

/*
 * Pink Gear Collection has a check to ensure that the CD and hard disk data are on
* different drive letters by checking if "PINKPINK.TXT" is the first file in the
* "PG_WORLD\PINKCD" folder. Later, it iterates over every drive letter to find the CD
* using the same method. Removing this check as ScummVM will pretend that every drive
* letter contains the game contents.
*/
const char *const pinkGearDriveDetectionFix1 = " \
on startMovie\r\
  global oricolor, projname, mtype\r\
  cursor(200)\r\
  set oricolor to the colorDepth\r\
  set projname to the pathName\r\
  if oricolor <> 8 then\r\
    sound fadeIn 1, 1 * 60\r\
    puppetSound(\"BAMEN11k\")\r\
    go(\"noH2\")\r\
  else\r\
    set mtype to 2\r\
    go(\"01\")\r\
  end if\r\
";

const char *const pinkGearDriveDetectionFix2 = " \
on exitFrame\r\
  go(1, \"C:\\PG_WORLD\\A_IN01\")\r\
";

/*
 * Mission Code: Millennium has some drive detection code which prevents the game from loading
 * if it detects DESTINA.MLD is present "on the hard disk". Provide the same code without that check.
 */
const char *const mcmillenniumDriveDetectionFix = "\
on initPaths\r\
  global PD, theCDPath, theHDPath, theVCAudioPath, theNotePath, proxPath\r\
  if the machineType = 256 then\r\
    set PD to \"\\\"\r\
  else\r\
    set PD to \":\"\r\
  end if\r\
  if the machineType = 256 then\r\
    set theCDPath to getAt(the searchPaths, 2)\r\
  else\r\
    if checkFileExists(the pathName & \"DESTINA.MLD\") = 1 then\r\
      set theCDPath to the pathName\r\
    else\
      set theCDPath to \"Millennium:\"\r\
    end if\r\
  end if\r\
  set theHDPath to the pathName\r\
  set theVCAudioPath to theCDPath & \"AUDIO\" & PD & \"VIDCOM\" & PD\r\
  set theNotePath to the pathName\r\
  set proxPath to theCDPath & \"prox\" & PD\r\
end\r\
";

/*
 * Mission Code: Millennium has a bizarre method of checking the dimensions of the screen by
 * measuring the stage position of a 512x384 movie and seeing if it matches 640x480.
 * Even when forcing desktop mode this doesn't match up exactly, so patch it out.
 */
const char *const mcmillenniumResDetectionFix = "\
on getRes\r\
end\r\
";

/*
 * GORD@K has a complicated CD detection method which includes writing a temp file to the CD
 * drive. Since this always works, we have to stub out the entire method.
 */
const char *const gordakDetectionFix = "\
on checkFiles\r\
   go to movie \"gordak\\intro.dxr\"\r\
end\r\
";

/*
 * Math Heads checks if the program is running from the "HDFiles" folder, infers
 * that to be on the CD, then bails. This method sets up the path for the game, so we need to
 * remove the check/abort.
 */
const char *const getaheadmathDiskFix = "\
on readHDPath me\r\
  set channelsFolder to the pathName\r\
  setPath(me, #Channels, channelsFolder)\r\
  set HDPath to channelsFolder\r\
  set theOldDelim to the itemDelimiter\r\
  set the itemDelimiter to gColon\r\
  set lastColon to the number of items in HDPath\r\
  delete item (lastColon - 1) of HDPath\r\
  if macOS() then\r\
    set hardDiskVolume to item 1 of HDPath\r\
  else\r\
    set hardDiskVolume to char 1 of HDPath & \":\\\"\r\
  end if\r\
  set lastItem to the number of items in HDPath\r\
  set folderName to item (lastItem - 1) of HDPath\r\
  set the itemDelimiter to theOldDelim\r\
  setPath(me, #HD, HDPath)\r\
end\r\
";

/*
 * Journeyman Project has inventory scroll buttons which repeat while the mouse button
 * is held down. On fast systems (i.e. us) this is quite unpleasant to use.
 */
const char *const jmanInventory = "\
macro InventoryArrowsClicked\r\
  if the castnum of sprite 9 = the number of cast \"MsgBoxGraphic\" then\r\
    CloseMessageBox\r\
  end if\r\
  ScrollIt\r\
  set the castnum of sprite 13 to the number of cast \"InventoryArrows\"\r\
  updateStage\r\
";

/*
 * All Dogs Go To Heaven Activity Center looks for its Start Menu shortcut, and when it
 * is missing offers only to install the game, which makes the shortcut, runs the QuickTime
 * installer and quits. Go to the menu that an installed copy starts with.
 */
const char *const alldogsInstallCheck = "\
on startMovie\r\
  global gWindowsDirectory, gActualInstalledFolder\r\
  set gWindowsDirectory to \"C:\\Windows\\\"\r\
  set gActualInstalledFolder to \"C:\\Windows\\Start Menu\\Programs\\MGM Interactive\\\"\r\
  go(\"Main\")\r\
end\r\
";

/*
 * The Paula games run a Windows program, datedir.exe, which checks the date of the CD and
 * leaves it in the registry. Without it they quit. Skip the check.
 */
const char *const paulaDiscCheck = "\
on exitFrame me\r\
  go(1, \"ini2\")\r\
end\r\
";

/*
 * Mia's Math Adventure tells its two discs apart by their volume names and asks
 * for the other one when a scene isn't on the disc in the drive. The data folders
 * of both discs are merged into one folder, so every scene is available.
 */
const char *const miamathCDCheck = "\
on checkDiskNumber me\r\
  set p_DiskInserted to #DISK1\r\
  return p_DiskInserted\r\
end\r\
";

const char *const miamathLoadGame = "\
on exitFrame\r\
  unload()\r\
  cursor(200)\r\
  setMovieSwitch(theMenuControl, 0)\r\
  set movieName to getCurrentMovieName(theControlUnit)\r\
  set del to the itemDelimiter\r\
  set chapter to getCurrentChapterName(theControlUnit)\r\
  if chapter = \"chapterOne\" or chapter = \"chapterTwo\" then\r\
    set initialFolder to \"DataOne\"\r\
  end if\r\
  if chapter = \"chapterThree\" or chapter = \"chapterFour\" then\r\
    set initialFolder to \"DataTwo\"\r\
  end if\r\
  if voidp(initialFolder) or voidp(movieName) then\r\
    alert(\"error: unknown chapter selected!\")\r\
    halt()\r\
  else\r\
    set gPlayActivityOnly to 0\r\
    clear(theMenuControl)\r\
    go(gNewMarker, gCDPath & initialFolder & del & movieName & del & movieName)\r\
  end if\r\
end\r\
";

const char *const miamathActivity = "\
on exitFrame\r\
  setMovieSwitch(theMenuControl, 0)\r\
  gGameFileManager.upDateGameFile()\r\
  clear(theMenuControl)\r\
  set gPlayActivityOnly to 1\r\
  go(gNewMarker, gCDPath & the path of gWhichAct)\r\
  set gGamePhase to #PlayActivityOnly\r\
  cursor(200)\r\
  set gWhichAct to VOID\r\
  unload()\r\
end\r\
";

/*
 * Noir: A Shadowy Thriller checks a file to determine if CD 1 or 2 is inserted.
 * We assume all the files are in the same path.
 */
const char *const noirCDCheck = "\
on hCorrectCD lNeedCD 	\r\
   return 1 \r\
end \r\
";

/*
 * Mean City: Learn Spanish or Die! asks for the other disc when a scene is not on the
 * disc whose marker file is in MeanCity\DSKCHECK. Both discs are merged into one
 * folder, so every scene is available.
 */
const char *const meancityCDCheck = "\
on checkLoadedDisk whichdisk\r\
  return 1\r\
end\r\
";

/*
 * The Mac version looks for the disc as the volume "Mean_City:". Look in the game
 * root instead.
 */
const char *const meancityMacDriveCheck = "\
on CheckMacDrive volume, folderName\r\
  global gvolumeName\r\
  if voidp(volume) then\r\
    set theVolume to \"@:\"\r\
  else\r\
    set theVolume to volume\r\
    if the last char in theVolume <> \":\" then\r\
      put \":\" after theVolume\r\
    end if\r\
  end if\r\
  if voidp(folderName) then\r\
    set theFolder to \"MeanCity:\"\r\
  else\r\
    set theFolder to folderName\r\
    if the last char in theFolder <> \":\" then\r\
      put \":\" after theFolder\r\
    end if\r\
  end if\r\
  set diskNumber to getLoadedDisk(theVolume & theFolder & \"DSKCHECK:\")\r\
  if diskNumber > 0 then\r\
    set gvolumeName to theVolume & theFolder\r\
  end if\r\
  return diskNumber\r\
end\r\
";

/*
 * The Dark Eye, Tell-Tale Heart: the Old Man can put out the bedside candle only once
 * OM_NASleepWell has fired. That happens in the OMSupper block, which cannot end
 * without it, so it is always true by the time the candle is shown in OMSleep. But
 * saved games keep no interaction state, so after restoring a game saved in OMSleep
 * the check fails and the candle can never be put out (#16495). Drop it.
 */
const char *const darkeyeCandleFix = "\
on mInitInView me, mode\r\
  if voidp(icandleStatus) then\r\
    set icandleStatus to 1\r\
  end if\r\
  if icandleStatus then\r\
    mPresentViewObject(gCVH, #snuffCandleHS, #show)\r\
    mGrabHotSpot(ancestor, me, #snuffCandleHS)\r\
    if voidp(iPlydVO) then\r\
      set iPlydVO to 0\r\
    end if\r\
    if voidp(iEnabled) then\r\
      set iEnabled to 0\r\
    end if\r\
  else\r\
    mPlayVO(gSoundMgr, 3670, 0, 1, 255)\r\
    set iPlydVO to 1\r\
    mPresentViewObject(gCVH, #NavLeft, #Std)\r\
  end if\r\
  mInitInView(ancestor)\r\
end\r\
";

/*
 * Gus Goes to Cyberopolis: the crane in the Recycling game moves 3 pixels per
 * updateStage for as long as a button is held down, and grabs in steps of 20 pixels.
 * The original does about 60 steps per second on a 486.
 */
const char *const gusolisCraneSpeed = "\
on moveleft\r\
  global snag, trigger\r\
  set load to the locH of sprite snag\r\
  set goleft to the locH of sprite 35\r\
  repeat while the stillDown\r\
    set startTicks to the ticks\r\
    set goleft to goleft - 3\r\
    set load to load - 3\r\
    if goleft < 0 then\r\
      exit\r\
    end if\r\
    set the locH of sprite 35 to goleft\r\
    set the locH of sprite snag to load\r\
    set the locH of sprite trigger to load\r\
    updateStage()\r\
    repeat while the ticks < startTicks + 1\r\
      nothing\r\
    end repeat\r\
  end repeat\r\
end\r\
\r\
on moveRight\r\
  global snag, trigger\r\
  set load to the locH of sprite snag\r\
  set goright to the locH of sprite 35\r\
  repeat while the stillDown\r\
    set startTicks to the ticks\r\
    set goright to goright + 3\r\
    set load to load + 3\r\
    if goright > 640 then\r\
      exit\r\
    end if\r\
    set the locH of sprite 35 to goright\r\
    set the locH of sprite snag to load\r\
    set the locH of sprite trigger to load\r\
    updateStage()\r\
    repeat while the ticks < startTicks + 1\r\
      nothing\r\
    end repeat\r\
  end repeat\r\
end\r\
\r\
on moveFor\r\
  global grabob, snag, trigger\r\
  set loadv to the locV of sprite snag\r\
  set goforv to the locV of sprite 35\r\
  if grabob = 1 then\r\
    repeat while the stillDown\r\
      set startTicks to the ticks\r\
      set loadv to loadv + 3\r\
      set goforv to goforv + 3\r\
      if goforv > -75 then\r\
        exit\r\
      end if\r\
      set the locV of sprite snag to loadv\r\
      set the locV of sprite trigger to loadv\r\
      set the locV of sprite 35 to goforv\r\
      updateStage()\r\
      repeat while the ticks < startTicks + 1\r\
        nothing\r\
      end repeat\r\
    end repeat\r\
  else\r\
    repeat while the stillDown\r\
      set startTicks to the ticks\r\
      set goforv to goforv + 3\r\
      if goforv > 30 then\r\
        exit\r\
      end if\r\
      set the locV of sprite 35 to goforv\r\
      updateStage()\r\
      repeat while the ticks < startTicks + 1\r\
        nothing\r\
      end repeat\r\
    end repeat\r\
  end if\r\
end\r\
\r\
on moveback\r\
  global grabob, snag, trigger\r\
  set loadv to the locV of sprite snag\r\
  set gobackv to the locV of sprite 35\r\
  if grabob = 1 then\r\
    repeat while the stillDown\r\
      set startTicks to the ticks\r\
      set loadh to loadh - 3\r\
      set loadv to loadv - 3\r\
      set gobackv to gobackv - 3\r\
      if the locV of sprite 35 < -180 then\r\
        exit\r\
      end if\r\
      set the locV of sprite snag to loadv\r\
      set the locV of sprite trigger to loadv\r\
      set the locV of sprite 35 to gobackv\r\
      updateStage()\r\
      repeat while the ticks < startTicks + 1\r\
        nothing\r\
      end repeat\r\
    end repeat\r\
  else\r\
    repeat while the stillDown\r\
      set startTicks to the ticks\r\
      set gobackv to gobackv - 3\r\
      if the locV of sprite 35 < -30 then\r\
        exit\r\
      end if\r\
      set the locV of sprite 35 to gobackv\r\
      updateStage()\r\
      repeat while the ticks < startTicks + 1\r\
        nothing\r\
      end repeat\r\
    end repeat\r\
  end if\r\
end\r\
\r\
on grabdownbot\r\
  set cranev to the locV of sprite 35\r\
  repeat with i = 1 to 5\r\
    set startTicks to the ticks\r\
    set cranev to cranev + 20\r\
    set the locV of sprite 35 to cranev\r\
    updateStage()\r\
    repeat while the ticks < startTicks + 1\r\
      nothing\r\
    end repeat\r\
  end repeat\r\
  set the castNum of sprite 35 to cast \"jawsClosed\"\r\
  updateStage()\r\
  getobjdown()\r\
end\r\
\r\
on grabup\r\
  global snag, trigger\r\
  set load to the locV of sprite trigger\r\
  set cranev to the locV of sprite 35\r\
  repeat with i = 1 to 5\r\
    set startTicks to the ticks\r\
    set cranev to cranev - 20\r\
    set load to load - 20\r\
    set the locV of sprite 35 to cranev\r\
    set the locV of sprite snag to load\r\
    set the locV of sprite trigger to load\r\
    updateStage()\r\
    repeat while the ticks < startTicks + 1\r\
      nothing\r\
    end repeat\r\
  end repeat\r\
end\r\
";

/*
 * Gus Goes to the Kooky Carnival: the arrows of the icon bar in the Creature Creator
 * scroll by one icon per updateStage for as long as the mouse button is held down.
 * The original does about 36 steps per second on a 486.
 */
const char *const guscarnScrollLeft = "\
global gIconBarCHan8, gIconBarChan1, gActiveTool, gNumofIcons\r\
\r\
on mouseDown\r\
  if (gActiveTool = \"face\") or (gActiveTool = \"music\") then\r\
    nothing()\r\
  else\r\
    set the castNum of sprite the clickOn to cast \"scrollleftdown\"\r\
    puppetSound(\"click.aif\")\r\
    updateStage()\r\
    set tCheckCastString to \"s\" & gActiveTool & \"1\"\r\
    puppetSound(\"wind.aif\")\r\
    repeat while the stillDown\r\
      set startTicks to the ticks\r\
      repeat with n = 0 to 6\r\
        set the castNum of sprite (gIconBarCHan8 - n) to the castNum of sprite (gIconBarCHan8 - n - 1)\r\
      end repeat\r\
      if the name of cast the castNum of sprite gIconBarChan1 = tCheckCastString then\r\
        set the castNum of sprite gIconBarChan1 to cast (\"s\" & gActiveTool & gNumofIcons)\r\
      else\r\
        set the castNum of sprite gIconBarChan1 to the castNum of sprite gIconBarChan1 - 1\r\
      end if\r\
      updateStage()\r\
      repeat while the ticks < startTicks + 2\r\
        nothing\r\
      end repeat\r\
    end repeat\r\
    repeat with n = 0 to 6\r\
      set the castNum of sprite (gIconBarCHan8 - n) to the castNum of sprite (gIconBarCHan8 - n - 1)\r\
    end repeat\r\
    if the name of cast the castNum of sprite gIconBarChan1 = (\"s\" & gActiveTool & \"1\") then\r\
      set the castNum of sprite gIconBarChan1 to cast (\"s\" & gActiveTool & gNumofIcons)\r\
    else\r\
      set the castNum of sprite gIconBarChan1 to the castNum of sprite gIconBarChan1 - 1\r\
    end if\r\
    set the castNum of sprite the clickOn to cast \"scrollleft\"\r\
    puppetSound(\"click.aif\")\r\
    updateStage()\r\
  end if\r\
end\r\
";

const char *const guscarnScrollRight = "\
global gIconBarCHan8, gIconBarChan1, gActiveTool, gNumofIcons\r\
\r\
on mouseDown\r\
  if (gActiveTool = \"face\") or (gActiveTool = \"music\") then\r\
    nothing()\r\
  else\r\
    set the castNum of sprite the clickOn to cast \"scrollrightdown\"\r\
    puppetSound(\"click.aif\")\r\
    updateStage()\r\
    set tCheckCastString to \"s\" & gActiveTool & gNumofIcons\r\
    puppetSound(\"wind.aif\")\r\
    repeat while the stillDown\r\
      set startTicks to the ticks\r\
      repeat with n = 0 to 6\r\
        set the castNum of sprite (gIconBarChan1 + n) to the castNum of sprite (gIconBarChan1 + n + 1)\r\
      end repeat\r\
      if the name of cast the castNum of sprite gIconBarCHan8 = tCheckCastString then\r\
        set the castNum of sprite gIconBarCHan8 to cast (\"s\" & gActiveTool & \"1\")\r\
      else\r\
        set the castNum of sprite gIconBarCHan8 to the castNum of sprite gIconBarCHan8 + 1\r\
      end if\r\
      updateStage()\r\
      repeat while the ticks < startTicks + 2\r\
        nothing\r\
      end repeat\r\
    end repeat\r\
    repeat with n = 0 to 6\r\
      set the castNum of sprite (gIconBarChan1 + n) to the castNum of sprite (gIconBarChan1 + n + 1)\r\
    end repeat\r\
    if the name of cast the castNum of sprite gIconBarCHan8 = (\"s\" & gActiveTool & gNumofIcons) then\r\
      set the castNum of sprite gIconBarCHan8 to cast (\"s\" & gActiveTool & \"1\")\r\
    else\r\
      set the castNum of sprite gIconBarCHan8 to the castNum of sprite gIconBarCHan8 + 1\r\
    end if\r\
    set the castNum of sprite the clickOn to cast \"scrollright\"\r\
    puppetSound(\"click.aif\")\r\
    updateStage()\r\
  end if\r\
end\r\
";

struct ScriptHandlerPatch {
	const char *gameId;
	const char *extra;
	Common::Platform platform; // Specify kPlatformUnknown for skipping platform check
	const char *movie;
	ScriptType type;
	uint16 id;
	uint16 castLib;
	const char *const *handlerBody;
} const scriptHandlerPatches[] = {
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\dd_dairi\\shared.dxr", kMovieScript, 906, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\findfldr\\shared.dxr", kMovieScript, 802, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\ichi\\shared.dxr", kMovieScript, 906, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\jigoku\\shared.dxr", kMovieScript, 840, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\kusamura\\shared.dxr", kMovieScript, 906, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\map01\\shared.dxr", kMovieScript, 906, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\map02\\shared.dxr", kMovieScript, 906, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\map03\\shared.dxr", kMovieScript, 906, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\map04\\shared.dxr", kMovieScript, 906, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\opening\\shared.dxr", kMovieScript, 802, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\rajoumon\\shared.dxr", kMovieScript, 840, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"kyoto", nullptr, kPlatformWindows, "ck_data\\rokudou\\shared.dxr", kMovieScript, 846, DEFAULT_CAST_LIB, &kyotoTextEntryFix},
	{"vnc", nullptr, kPlatformWindows, "VNC\\VNC.EXE", kMovieScript, 57, DEFAULT_CAST_LIB, &vncSkipDetection},
	{"vnc", nullptr, kPlatformWindows, "VNC2\\SHARED.DXR", kMovieScript, 1248, DEFAULT_CAST_LIB, &vncEnableCheats},
	{"vnc", nullptr, kPlatformWindows, "VNC\\Shared.DXR", kMovieScript, 1562, DEFAULT_CAST_LIB, &vncFixIntro},
	{"amber", nullptr, kPlatformWindows, "AMBER_F\\AMBER_JB.EXE", kMovieScript, 7, DEFAULT_CAST_LIB, &amberDriveDetectionFix},
	{"frankenstein", nullptr, kPlatformWindows, "FRANKIE.EXE", kScoreScript, 21, DEFAULT_CAST_LIB, &frankensteinSwapFix},
	{"gadgetpaf", nullptr, kPlatformWindows, "GADGET\\DISKCNG.DIR", kScoreScript, 2, DEFAULT_CAST_LIB, &gadgetPafDetectionFixAlert},
	{"gadgetpaf", nullptr, kPlatformWindows, "GADGET\\DISKCNG.DIR", kScoreScript, 8, DEFAULT_CAST_LIB, &gadgetPafDetectionFixAlert},
	{"gadgetpaf", nullptr, kPlatformWindows, "GADGET\\DISKCNG.DIR", kScoreScript, 10, DEFAULT_CAST_LIB, &gadgetPafDetectionFixAlert},
	{"gadgetpaf", nullptr, kPlatformWindows, "GADGET\\DISKCNG.DIR", kScoreScript, 11, DEFAULT_CAST_LIB, &gadgetPafDetectionFixAlert},
	{"gadgetpaf", nullptr, kPlatformWindows, "GADGET\\DISKCNG.DIR", kScoreScript, 18, DEFAULT_CAST_LIB, &gadgetPafDetectionFixAlert},
	{"gadgetpaf", nullptr, kPlatformWindows, "GADGET\\DISKCNG.DIR", kScoreScript, 12, DEFAULT_CAST_LIB, &gadgetPafDetectionFix12},
	{"gadgetpaf", nullptr, kPlatformWindows, "GADGET\\DISKCNG.DIR", kScoreScript, 13, DEFAULT_CAST_LIB, &gadgetPafDetectionFix13},
	{"gadgetpaf", nullptr, kPlatformWindows, "GADGET\\DISKCNG.DIR", kScoreScript, 4, DEFAULT_CAST_LIB, &gadgetPafDetectionFix4},
	{"gadgetpaf", nullptr, kPlatformWindows, "GADGET\\DISKCNG.DIR", kScoreScript, 6, DEFAULT_CAST_LIB, &gadgetPafDetectionFix6},
	{"gadgetpaf", nullptr, kPlatformWindows, "GADGET\\GADGET.EXE", kScoreScript, 9, DEFAULT_CAST_LIB, &gadgetPafDetectionFix9},
	{"pinkgear", nullptr, kPlatformWindows, "GOTOPINK.EXE", kMovieScript, 4, DEFAULT_CAST_LIB, &pinkGearDriveDetectionFix1},
	{"pinkgear", nullptr, kPlatformWindows, "GOTOPINK.EXE", kScoreScript, 6, DEFAULT_CAST_LIB, &pinkGearDriveDetectionFix2},
	{"mcmillennium", nullptr, kPlatformWindows, "PC\\MILL.EXE", kMovieScript, 15, DEFAULT_CAST_LIB, &mcmillenniumResDetectionFix},
	{"mcmillennium", nullptr, kPlatformMacintosh, "Mission Code Millennium:Mission Code Millennium", kMovieScript, 15, DEFAULT_CAST_LIB, &mcmillenniumResDetectionFix},
	{"mcmillennium", nullptr, kPlatformWindows, "PC\\SHARED.DXR", kMovieScript, 1013, DEFAULT_CAST_LIB, &mcmillenniumDriveDetectionFix},
	{"mcmillennium", nullptr, kPlatformMacintosh, "Mission Code Millennium:SHARED.Dxr", kMovieScript, 1013, DEFAULT_CAST_LIB, &mcmillenniumDriveDetectionFix},
	{"gordak", nullptr, kPlatformWindows, "GORDAKCD.EXE", kMovieScript, 2, DEFAULT_CAST_LIB, &gordakDetectionFix},
	{"getaheadmath", nullptr, kPlatformWindows, "HDFILES\\CHANNELS\\BASE.CST", kParentScript, 69, 2, &getaheadmathDiskFix},
	{"jman", "v1.2", kPlatformMacintosh, "Support Files:Mars ESG Upper 03", kMovieScript, 322, DEFAULT_CAST_LIB, &jmanInventory},
	{"alldogsactivity", nullptr, kPlatformWindows, "START95.EXE", kMovieScript, 43, DEFAULT_CAST_LIB, &alldogsInstallCheck},
	{"paulaafrica", nullptr, kPlatformWindows, "ini.dxr", kScoreScript, 11, DEFAULT_CAST_LIB, &paulaDiscCheck},
	{"paularoma", nullptr, kPlatformWindows, "ini.dxr", kScoreScript, 11, DEFAULT_CAST_LIB, &paulaDiscCheck},
	{"miamath", nullptr, kPlatformWindows, "Data\\MenuCode.cst", kParentScript, 9, 4, &miamathCDCheck},
	{"miamath", nullptr, kPlatformWindows, "Data\\MenuCode.cst", kScoreScript, 44, 4, &miamathLoadGame},
	{"miamath", nullptr, kPlatformWindows, "Data\\MenuCode.cst", kScoreScript, 46, 4, &miamathActivity},
	{"noir", nullptr, kPlatformWindows, "SHARED.CST", kMovieScript, 9, 2, &noirCDCheck},
	{"meancityspanish", nullptr, kPlatformWindows, "DKCODE\\Meancity.dir", kMovieScript, 583, DEFAULT_CAST_LIB, &meancityCDCheck},
	{"meancityspanish", nullptr, kPlatformMacintosh, "Copy folder to desktop:MEANCITY.DIR", kMovieScript, 583, DEFAULT_CAST_LIB, &meancityCDCheck},
	{"meancityspanish", nullptr, kPlatformMacintosh, "Copy folder to desktop:mcres.cst", kMovieScript, 1, 2, &meancityMacDriveCheck},
	{"darkeye", nullptr, kPlatformWindows, "DKYDATA\\DIRFILES\\TH.DIR", kScoreScript, 4620, DEFAULT_CAST_LIB, &darkeyeCandleFix},
	{"darkeye", nullptr, kPlatformMacintosh, "DKYData:DirFiles:TH.Dir", kScoreScript, 4620, DEFAULT_CAST_LIB, &darkeyeCandleFix},
	{"gusolis", nullptr, kPlatformUnknown, "RECY", kMovieScript, 37, DEFAULT_CAST_LIB, &gusolisCraneSpeed},
	{"guscarn", nullptr, kPlatformWindows, "CREATURE.DIR", kScoreScript, 12, DEFAULT_CAST_LIB, &guscarnScrollLeft},
	{"guscarn", nullptr, kPlatformWindows, "CREATURE.DIR", kScoreScript, 13, DEFAULT_CAST_LIB, &guscarnScrollRight},
	{"guscarn", nullptr, kPlatformPippin, "creature", kScoreScript, 12, DEFAULT_CAST_LIB, &guscarnScrollLeft},
	{"guscarn", nullptr, kPlatformPippin, "creature", kScoreScript, 13, DEFAULT_CAST_LIB, &guscarnScrollRight},
	{nullptr, nullptr, kPlatformUnknown, nullptr, kNoneScript, 0, 0, nullptr},

};

void LingoArchive::patchScriptHandler(ScriptType type, CastMemberID id) {
	const ScriptHandlerPatch *patch = scriptHandlerPatches;
	Common::String movie = g_director->getCurrentPath() + cast->getMacName();

	// So far, we have not many patches, so do linear lookup
	while (patch->gameId) {
		// First, we do cheap comparisons
		if (patch->type != type || patch->id != id.member || patch->castLib != id.castLib ||
				(patch->platform != kPlatformUnknown && patch->platform != g_director->getPlatform())) {
			patch++;
			continue;
		}

		// Now expensive ones
		U32String moviename = punycode_decode(patch->movie);
		if (movie.compareToIgnoreCase(moviename) || strcmp(patch->gameId, g_director->getGameId())
				|| (patch->extra && strcmp(patch->extra, g_director->getExtra()))) {
			patch++;
			continue;
		}
		patchCode(Common::U32String(*patch->handlerBody), patch->type, patch->id);
		patch++;
	}
}


Common::U32String LingoCompiler::patchLingoCode(const Common::U32String &line, LingoArchive *archive, ScriptType type, CastMemberID id, int linenum) {
	if (!archive)
		return line;

	const ScriptPatch *patch = scriptPatches;
	Common::String movie = g_director->getCurrentPath() + archive->cast->getMacName();

	// So far, we have not many patches, so do linear lookup
	while (patch->gameId) {
		// First, we do cheap comparisons
		if (patch->type != type || patch->id != id.member || patch->castLib != id.castLib || patch->linenum != linenum ||
				(patch->platform != kPlatformUnknown && patch->platform != g_director->getPlatform())) {
			patch++;
			continue;
		}

		// Now expensive ones
		U32String moviename = punycode_decode(patch->movie);
		if (movie.compareToIgnoreCase(moviename) || strcmp(patch->gameId, g_director->getGameId())
				|| (patch->extra && strcmp(patch->extra, g_director->getExtra()))) {
			patch++;
			continue;
		}

		// Now do a safeguard
		if (!line.contains(Common::U32String(patch->orig)) && line.encode().c_str() != Common::U32String()) {
			warning("Lingo::patchLingoCode(): Unmatched patch for '%s', '%s' %s:%s @ %d. Expecting '%s' but got '%s'",
					patch->gameId, patch->movie, scriptType2str(type), id.asString().c_str(), linenum,
					patch->orig, line.encode().c_str());
			return line;
		}

		// Now everything matched
		warning("Lingo::patchLingoCode(): Applied a patch for '%s', '%s' %s:%s @ %d. \"%s\" -> \"%s\"",
				patch->gameId, patch->movie, scriptType2str(type), id.asString().c_str(), linenum,
				patch->orig, patch->replace);
		return Common::U32String(patch->replace);
	}

	return line;
}

} // End of namespace Director
