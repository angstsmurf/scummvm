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

#include "graphics/macgui/macwindow.h"

#include "director/director.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/f/flashxcmd.h"

/**************************************************
 *
 * USED IN:
 * amandastories
 *
 **************************************************/

/*
 * Flash [count]
 *   Inverts the window and back again, 3 times by default
 */

namespace Director {

const char *const FlashXCMD::xlibName = "Flash";
const XlibFileDesc FlashXCMD::fileNames[] = {
	{ "Flash",	nullptr },
	{ nullptr,	nullptr },
};

static const BuiltinProto builtins[] = {
	{ "Flash", FlashXCMD::m_Flash, -1, 0, 300, CBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void FlashXCMD::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void FlashXCMD::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

static void invertSurface(Graphics::ManagedSurface *surface) {
	// QuickDraw inverts the palette index, or the colour in direct modes
	const uint32 mask = surface->format.bytesPerPixel == 1 ? 0xff : surface->format.RGBToColor(0xff, 0xff, 0xff) & ~surface->format.ARGBToColor(0xff, 0, 0, 0);

	for (int y = 0; y < surface->h; y++) {
		for (int x = 0; x < surface->w; x++)
			surface->setPixel(x, y, surface->getPixel(x, y) ^ mask);
	}
}

void FlashXCMD::m_Flash(int nargs) {
	int count = 0;
	if (nargs > 0) {
		g_lingo->dropStack(nargs - 1);
		count = g_lingo->pop().asInt();
	}
	if (count < 1)
		count = 3;

	Graphics::MacWindow *window = g_director->getCurrentWindow()->getMacWindow();

	for (int i = 0; i < count * 2; i++) {
		invertSurface(window->getSurface());
		window->setContentDirty(true);
		g_director->draw();
		// 4 ticks
		g_director->delayMillis(4 * 1000 / 60);
	}
}

} // End of namespace Director
