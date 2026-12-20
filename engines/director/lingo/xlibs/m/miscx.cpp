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

#include "common/savefile.h"
#include "common/system.h"

#include "gui/dialog.h"
#include "gui/gui-manager.h"
#include "gui/message.h"
#include "gui/ThemeEval.h"
#include "gui/widget.h"
#include "gui/widgets/edittext.h"

#include "director/director.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/m/miscx.h"

/**************************************************
 *
 * USED IN:
 * Pippi
 * AMBER: Journeys Beyond
 * Total Distortion
 * Backpacker
 * Gus and the CyberBuds: Sing, Play & Paint
 * Highlights Puzzlemania
 *
 *************************************/

/*
 * -- Misc_X, Misc Utilities XObject v2.0
 * Misc_X
 * I      mNew
 * X      mDispose
 * S      mBootName                     -- get the name of the boot disk
 * S      mWindowsDirectory             -- get the path to the Windows directory
 * IS     mFileExists, filePath             -- return 1 if file is there, otherwise 0
 * ISS    mCopyFile, sourcePath, destPath   -- return 1 if successful, otherwise 0
 * IS     mFolderExists, folderPath         -- return 1 if folder exists, otherwise 0
 * IS     mInsureFolder, folderPath         -- create a full path to the folder, return possible error
 * XS     mDeleteFolder, folderPath         -- delete folder along with contents
 * SS     mFileList, fontainerPath          -- return list of files in the folder
 * SSSSS  mAsk, query, default, btnOK, btnCancel  -- dialog box that accepts user input
 * SSSSS  mAnswer, query, btnL, btnM, btnR        -- alert type dialog box with variable number of buttons
 * IS     mSpaceOnVol, volumeName     -- return the number of free bytes on volume
 * IS     mDeleteGroup, groupName     -- delete program group under Windows
 *
 * -- Only in the Mac version:
 * S      mSystemFolder                 -- get the path to the system folder
 * S      mPrefsFolder                  -- get the path to the preferences folder
 * ----
 * -- Copyright 1994 Sanctuary Woods --
 * --    written by Bob McKay and Brian Parkinson
 * --
 * -- Append folder name in mInsureFolder with a colon
 * --   gXObject(mInsureFolder, the pathName & "bands:genesis:"
 * --
 * -- The mAsk dialog box returns the text field if btnOk clicked, otherwise the btnCancel text
 * -- The mAnswer dialog box returns the text of the button clicked
 * --
 * -- For mAnswer dialog box, the number of buttons is variable
 * --   gXObject(mAnswer, "Are you sure ?", "", "Yes", "No")  -- two buttons
 * --   gXObject(mAnswer, "A simple alert box", "", "", "Ok") -- one button
 * ----
 */

namespace Director {

const char *const MiscX::xlibName = "Misc_X";
const XlibFileDesc MiscX::fileNames[] = {
	{ "MISC_X",		nullptr },
	{ "sharCOPY",	nullptr }, // TD loads this up using openXLib("@:sharCOPY.DLL")
	{ "BPXLIB",		nullptr }, // Backpacker
	{ nullptr, 		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",					MiscX::m_new,				0,	0,	400 },	// D4
	{ "dispose",				MiscX::m_dispose,			0,	0,	400 },	// D4
	{ "bootName",				MiscX::m_bootName,			0,	0,	400 },	// D4
	{ "windowsDirectory",		MiscX::m_windowsDirectory,	0,	0,	400 },	// D4
	{ "fileExists",				MiscX::m_fileExists,		1,	1,	400 },	// D4
	{ "copyFile",				MiscX::m_copyFile,			2,	2,	400 },	// D4
	{ "folderExists",			MiscX::m_folderExists,		1,	1,	400 },	// D4
	{ "insureFolder",			MiscX::m_insureFolder,		1,	1,	400 },	// D4
	{ "systemFolder",			MiscX::m_systemFolder,		0,	0,	400 },	// D4
	{ "prefsFolder",			MiscX::m_prefsFolder,		0,	0,	400 },	// D4
	{ "deleteFolder",			MiscX::m_deleteFolder,		1,	1,	400 },	// D4
	{ "fileList",				MiscX::m_fileList,			1,	1,	400 },	// D4
	{ "ask",					MiscX::m_ask,				4,	4,	400 },	// D4
	{ "answer",					MiscX::m_answer,			4,	4,	400 },	// D4
	{ "spaceOnVol",				MiscX::m_spaceOnVol,		1,	1,	400 },	// D4
	{ "deleteGroup",			MiscX::m_deleteGroup,		1,	1,	400 },	// D4
	{ nullptr, nullptr, 0, 0, 0 }
};

namespace {

enum {
	kAskOkCmd = 'AsOK',
	kAskCancelCmd = 'AsCn'
};

class AskDialog : public GUI::Dialog {
public:
	AskDialog(const Common::U32String &query, const Common::U32String &text, const Common::U32String &ok, const Common::U32String &cancel);

	void reflowLayout() override;
	void handleCommand(GUI::CommandSender *sender, uint32 cmd, uint32 data) override;

	const Common::U32String &getText() const { return _edit->getEditString(); }

private:
	GUI::StaticTextWidget *_query;
	GUI::EditTextWidget *_edit;
	GUI::ButtonWidget *_ok;
	GUI::ButtonWidget *_cancel;
};

AskDialog::AskDialog(const Common::U32String &query, const Common::U32String &text, const Common::U32String &ok, const Common::U32String &cancel)
	: GUI::Dialog(0, 0, 1, 1) {
	_query = new GUI::StaticTextWidget(this, 0, 0, 1, 1, query, Graphics::kTextAlignLeft);
	_edit = new GUI::EditTextWidget(this, 0, 0, 1, 1, text, Common::U32String(), 0, kAskOkCmd);
	_ok = new GUI::ButtonWidget(this, 0, 0, 1, 1, ok, Common::U32String(), kAskOkCmd, Common::ASCII_RETURN);
	_cancel = new GUI::ButtonWidget(this, 0, 0, 1, 1, cancel, Common::U32String(), kAskCancelCmd, Common::ASCII_ESCAPE);
}

void AskDialog::reflowLayout() {
	const int margin = 10;
	int16 screenW, screenH;
	const Common::Rect safeArea = g_system->getSafeOverlayArea(&screenW, &screenH);
	const int buttonW = g_gui.xmlEval()->getVar("Globals.Button.Width", 0);
	const int buttonH = g_gui.xmlEval()->getVar("Globals.Button.Height", 0);
	const int lineH = g_gui.getFontHeight() + 4;

	_w = MAX(g_gui.getStringWidth(_query->getLabel()), 2 * buttonW + margin) + 2 * margin;
	_w = MIN<int>(_w, safeArea.width());
	_h = 2 * lineH + buttonH + 4 * margin;
	_x = (screenW - _w) / 2;
	_y = (screenH - _h) / 2;
	safeArea.constrain(_x, _y, _w, _h);

	int y = margin;
	_query->setPos(margin, y);
	_query->setSize(_w - 2 * margin, lineH);
	y += lineH + margin;
	_edit->setPos(margin, y);
	_edit->setSize(_w - 2 * margin, lineH);
	y += lineH + margin;
	_ok->setPos(_w / 2 - margin / 2 - buttonW, y);
	_ok->setSize(buttonW, buttonH);
	_cancel->setPos(_w / 2 + margin / 2, y);
	_cancel->setSize(buttonW, buttonH);

	GUI::Dialog::reflowLayout();
	setFocusWidget(_edit);
}

void AskDialog::handleCommand(GUI::CommandSender *sender, uint32 cmd, uint32 data) {
	switch (cmd) {
	case kAskOkCmd:
		setResult(1);
		close();
		break;
	case kAskCancelCmd:
		setResult(0);
		close();
		break;
	default:
		GUI::Dialog::handleCommand(sender, cmd, data);
		break;
	}
}

} // End of anonymous namespace

MiscXObject::MiscXObject(ObjectType ObjectType) :Object<MiscXObject>("MiscX") {
	_objType = ObjectType;
}

void MiscX::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		MiscXObject::initMethods(xlibMethods);
		MiscXObject *xobj = new MiscXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void MiscX::close(ObjectType type) {
	if (type == kXObj) {
		MiscXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

void MiscX::m_new(int nargs) {
	if (nargs != 0) {
		warning("MiscX::m_new: expected 0 arguments");
		g_lingo->dropStack(nargs);
	}
	g_lingo->push(g_lingo->_state->me);
}

XOBJSTUBNR(MiscX::m_dispose)

void MiscX::m_bootName(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(g_director->getPlatform() == Common::kPlatformWindows ? "C:\\" : "Macintosh HD"));
}

void MiscX::m_windowsDirectory(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum("C:\\WINDOWS\\"));
}

void MiscX::m_systemFolder(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum("Macintosh HD:System Folder:"));
}

// Puzzlemania looks for each puzzle before it opens it, and shows a
// "Missing Puzzle" page otherwise
void MiscX::m_fileExists(int nargs) {
	Common::String name = g_lingo->pop().asString();
	bool found = !findPath(name, true, true, false).empty() ||
		g_system->getSavefileManager()->exists(savePrefix() + lastPathComponent(name, g_director->_dirSeparator));
	g_lingo->push(Datum(found ? 1 : 0));
}

XOBJSTUB(MiscX::m_copyFile, 0)
XOBJSTUB(MiscX::m_folderExists, 0)
XOBJSTUB(MiscX::m_insureFolder, 0)
XOBJSTUB(MiscX::m_prefsFolder, "")
XOBJSTUBNR(MiscX::m_deleteFolder)
XOBJSTUB(MiscX::m_fileList, "")

void MiscX::m_ask(int nargs) {
	if (nargs != 4) {
		warning("MiscX::m_ask: expected 4 arguments, got %d", nargs);
		g_lingo->dropStack(nargs);
		g_lingo->push(Datum(""));
		return;
	}
	Common::String cancel = g_lingo->pop().asString();
	Common::String ok = g_lingo->pop().asString();
	Common::String text = g_lingo->pop().asString();
	Common::String query = g_lingo->pop().asString();

	AskDialog dialog(query.decode(Common::kUtf8), text.decode(Common::kUtf8), ok.decode(Common::kUtf8), cancel.decode(Common::kUtf8));
	// The text of the Cancel button tells the movie that the user cancelled
	if (runMessageDialog(dialog) == 1)
		g_lingo->push(Datum(dialog.getText().encode(Common::kUtf8)));
	else
		g_lingo->push(Datum(cancel));
}

void MiscX::m_answer(int nargs) {
	if (nargs != 4) {
		warning("MiscX::m_answer: expected 4 arguments, got %d", nargs);
		g_lingo->dropStack(nargs);
		g_lingo->push(Datum(""));
		return;
	}
	Common::String labels[3];
	for (int i = 2; i >= 0; i--)
		labels[i] = g_lingo->pop().asString();
	Common::String query = g_lingo->pop().asString();

	// Unused buttons on the left have empty labels
	Common::StringArray used;
	for (int i = 0; i < 3; i++) {
		if (!labels[i].empty())
			used.push_back(labels[i]);
	}
	if (used.empty())
		used.push_back("OK");

	Common::U32StringArray others;
	for (uint i = 1; i < used.size(); i++)
		others.push_back(used[i].decode(Common::kUtf8));

	GUI::MessageDialog dialog(query.decode(Common::kUtf8), used[0].decode(Common::kUtf8), others);
	int result = runMessageDialog(dialog);

	uint button = 0;
	if (result >= GUI::kMessageAlt && result < GUI::kMessageAlt + (int)others.size())
		button = result - GUI::kMessageAlt + 1;
	g_lingo->push(Datum(used[button]));
}

void MiscX::m_spaceOnVol(int nargs) {
	g_lingo->dropStack(nargs);
	// Movies check this before saving. Say 100 MB, which is plenty for them.
	g_lingo->push(Datum(100 * 1024 * 1024));
}

XOBJSTUB(MiscX::m_deleteGroup, 0)

}
