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
 * Gadget: Invention, Travel & Adventure (Mac)
 *
 *************************************/

/*
 * QuitDialog() is XFCN 601 in the Gadget projector. It shows DLOG 128,
 * "Are you sure you want to quit?" with OK (the default) and Cancel, and
 * returns "OK" or "Cancel". The Quit menu item runs
 * `if QuitDialog() = "OK" then quit`.
 */

#include "gui/message.h"

#include "director/director.h"
#include "director/util.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/xlibs/q/quitdialogxfcn.h"

namespace Director {

const char *const QuitDialogXFCN::xlibName = "QuitDialog";
const XlibFileDesc QuitDialogXFCN::fileNames[] = {
	{ "QuitDialog",	nullptr },
	{ nullptr,		nullptr },
};

static const BuiltinProto builtins[] = {
	{ "QuitDialog", QuitDialogXFCN::m_quitDialog, 0, 0, 300, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void QuitDialogXFCN::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void QuitDialogXFCN::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

void QuitDialogXFCN::m_quitDialog(int nargs) {
	g_lingo->dropStack(nargs);

	g_director->_wm->clearHandlingWidgets();
	GUI::MessageDialog dialog(Common::U32String("Are you sure you want to quit?"), Common::U32String("OK"), Common::U32String("Cancel"));
	int result = runModalDialog(dialog);

	g_lingo->push(Datum(result == GUI::kMessageOK ? "OK" : "Cancel"));
}

} // End of namespace Director
