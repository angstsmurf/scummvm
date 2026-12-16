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
 * The Apartment (D2, XCMDGlue sample movie)
 *
 *************************************/

/*
 * DoList XCMD, (c) 1987 James L. Paul
 *
 * DoList "defaultButton","cancelButton","item1,item2,...,",mode[,left,top]
 *
 * Shows a modal list dialog and puts "count,item[,item...]" of the
 * selected items into the result. Reversed from the 68k code resource
 * in "XCMDGlue stack":
 * - 4 or 6 arguments: a 300x157 dBoxProc dialog at left,top in the
 *   current port (100,100 with 4 arguments). The 3-argument form loads
 *   a DLOG resource instead and is not supported here.
 * - The list is the item string cut at every comma; the piece after the
 *   last comma is dropped, so the string is meant to end with a comma.
 * - mode "DIS" allows a disjoint, "CON" a contiguous multiple selection;
 *   anything else, a single item. The first item starts selected.
 * - Select (item 1), Return, Enter or a double click in the list end the
 *   dialog with the selection; Cancel (item 2) leaves the result alone,
 *   which the real Player shows as "0".
 */

#include "common/events.h"
#include "common/system.h"

#include "common/util.h"

#include "graphics/font.h"
#include "graphics/managed_surface.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindow.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/d/dolistxcmd.h"

namespace Director {

const char *const DoListXCMD::xlibName = "DoList";
const XlibFileDesc DoListXCMD::fileNames[] = {
	{ "DoList",	nullptr },
	{ nullptr,	nullptr },
};

static const BuiltinProto builtins[] = {
	{ "DoList", DoListXCMD::m_DoList, -1, 0, 200, CBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void DoListXCMD::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void DoListXCMD::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

namespace {

enum SelectionMode {
	kSelectOne,
	kSelectContiguous,
	kSelectDisjoint
};

enum {
	// Dialog content size, from the SetRect in the XCMD
	kDialogWidth = 300,
	kDialogHeight = 157,
	// The dBoxProc frame reaches this far outside the content
	kFrame = 8,
	kCellHeight = 15,
	kScrollWidth = 16,
	kArrowRepeatMs = 100,
	kDoubleClickMs = 533	// 32 ticks, the Mac default
};

// The item rects of the DITL the XCMD builds, in content coordinates
static Common::Rect selectRect() { return Common::Rect(205, 37, 293, 65); }
static Common::Rect cancelRect() { return Common::Rect(205, 92, 293, 120); }
static Common::Rect listRect() { return Common::Rect(4, 4, 180, 154); }

// Up arrow of the System 7 scroll bar, in the 16x16 arrow box
static const char *const kUpArrow[] = {
	".......##.......",
	"......#..#......",
	".....#....#.....",
	"....#......#....",
	"...#........#...",
	"..####....####..",
	".....#....#.....",
	".....#....#.....",
	".....#....#.....",
	".....######....."
};

class DoListDialog {
public:
	DoListDialog(const Common::Point &origin, const Common::String &okText, const Common::String &cancelText,
			const Common::StringArray &items, SelectionMode mode);
	~DoListDialog();

	// Returns true when the dialog ended with Select
	bool run();
	const Common::Array<bool> &getSelection() const { return _selected; }

private:
	enum Part {
		kPartNone,
		kPartSelect,
		kPartCancel,
		kPartCell,
		kPartUp,
		kPartDown,
		kPartPageUp,
		kPartPageDown,
		kPartThumb
	};

	int visibleRows() const { return listRect().height() / kCellHeight; }
	int maxTop() const { return MAX<int>(0, (int)_items.size() - visibleRows()); }
	Common::Rect scrollRect() const { return Common::Rect(listRect().right, listRect().top - 1, listRect().right + kScrollWidth, listRect().bottom + 1); }
	Common::Rect thumbRect() const;
	int thumbRange() const;

	void draw();
	void drawFrame();
	void drawButton(const Common::Rect &r, const Common::String &text, bool pressed);
	void drawList();
	void drawScrollBar();
	void fillRoundRect(const Common::Rect &r, int diameter, uint32 color);
	void frameRoundRect(const Common::Rect &r, int diameter, int pen, uint32 color);
	void fillRect(const Common::Rect &r, uint32 color);
	void frameRect(const Common::Rect &r, uint32 color);
	void plot(int x, int y, uint32 color);
	void flush();

	Part hitTest(const Common::Point &p, int &cell) const;
	void clickCell(int cell, bool shift, bool command, bool drag);
	void scrollTo(int top);

	Graphics::MacWindowManager *_wm;
	Graphics::ManagedSurface *_screen;
	Graphics::ManagedSurface _saved;
	const Graphics::Font *_font;
	Common::Point _origin;
	Common::Rect _bounds;
	Common::String _okText, _cancelText;
	Common::StringArray _items;
	Common::Array<bool> _selected;
	SelectionMode _mode;
	int _top;
	int _anchor;
	int _pressed;
	bool _pressedInside;
};

DoListDialog::DoListDialog(const Common::Point &origin, const Common::String &okText, const Common::String &cancelText,
		const Common::StringArray &items, SelectionMode mode) :
		_origin(origin), _okText(okText), _cancelText(cancelText), _items(items), _mode(mode),
		_top(0), _anchor(0), _pressed(kPartNone), _pressedInside(false) {
	_wm = g_director->_wm;
	_screen = _wm->_screen;
	_font = _wm->_fontMan->getFont(Graphics::MacFont(Graphics::kMacFontSystem, 12));
	_selected.resize(_items.size());
	for (uint i = 0; i < _selected.size(); i++)
		_selected[i] = false;
	// LSetSelect(true, (0,0))
	if (!_selected.empty())
		_selected[0] = true;

	_bounds = Common::Rect(_origin.x - kFrame, _origin.y - kFrame,
		_origin.x + kDialogWidth + kFrame, _origin.y + kDialogHeight + kFrame);
	_bounds.clip(Common::Rect(_screen->w, _screen->h));
}

DoListDialog::~DoListDialog() {
	_saved.free();
}

void DoListDialog::plot(int x, int y, uint32 color) {
	x += _origin.x;
	y += _origin.y;
	if (_bounds.contains(x, y))
		_screen->setPixel(x, y, color);
}

void DoListDialog::fillRect(const Common::Rect &r, uint32 color) {
	Common::Rect s = r;
	s.translate(_origin.x, _origin.y);
	s.clip(_bounds);
	if (!s.isEmpty())
		_screen->fillRect(s, color);
}

void DoListDialog::frameRect(const Common::Rect &r, uint32 color) {
	for (int x = r.left; x < r.right; x++) {
		plot(x, r.top, color);
		plot(x, r.bottom - 1, color);
	}
	for (int y = r.top; y < r.bottom; y++) {
		plot(r.left, y, color);
		plot(r.right - 1, y, color);
	}
}

// QuickDraw rounds each corner with a quarter of a diameter x diameter oval
void DoListDialog::fillRoundRect(const Common::Rect &r, int diameter, uint32 color) {
	double rad = diameter / 2.0;
	int corner = diameter / 2;
	for (int y = r.top; y < r.bottom; y++) {
		int row = MIN(y - r.top, r.bottom - 1 - y);
		int inset = 0;
		if (row < corner) {
			double dy = rad - row - 0.5;
			inset = (int)(rad - sqrt(MAX(0.0, rad * rad - dy * dy)) + 0.5);
		}
		for (int x = r.left + inset; x < r.right - inset; x++)
			plot(x, y, color);
	}
}

void DoListDialog::frameRoundRect(const Common::Rect &r, int diameter, int pen, uint32 color) {
	fillRoundRect(r, diameter, color);
	Common::Rect inner(r.left + pen, r.top + pen, r.right - pen, r.bottom - pen);
	fillRoundRect(inner, MAX(0, diameter - 2 * pen), _wm->_colorWhite);
}

void DoListDialog::drawFrame() {
	// dBoxProc: a black line, two white, a two-pixel black line, three white
	Common::Rect outer(-kFrame, -kFrame, kDialogWidth + kFrame, kDialogHeight + kFrame);
	fillRect(outer, _wm->_colorWhite);
	frameRect(outer, _wm->_colorBlack);
	for (int i = 3; i <= 4; i++)
		frameRect(Common::Rect(outer.left + i, outer.top + i, outer.right - i, outer.bottom - i), _wm->_colorBlack);
}

void DoListDialog::drawButton(const Common::Rect &r, const Common::String &text, bool pressed) {
	uint32 black = _wm->_colorBlack;
	uint32 white = _wm->_colorWhite;
	// Push button corners: a 14 pixel oval for these 28 pixel high buttons
	frameRoundRect(r, r.height() / 2, 1, black);
	if (pressed)
		fillRoundRect(Common::Rect(r.left + 1, r.top + 1, r.right - 1, r.bottom - 1), r.height() / 2 - 2, black);
	int w = _font->getStringWidth(text);
	int x = r.left + (r.width() - w) / 2;
	int y = r.top + (r.height() - _font->getFontHeight()) / 2;
	Common::Rect clip(r.left + 1, r.top + 1, r.right - 1, r.bottom - 1);
	clip.translate(_origin.x, _origin.y);
	clip.clip(_bounds);
	if (clip.isEmpty())
		return;
	Graphics::ManagedSurface sub(*_screen, clip);
	_font->drawString(&sub, text, x + _origin.x - clip.left, y + _origin.y - clip.top, clip.width(), pressed ? white : black);
}

void DoListDialog::drawList() {
	uint32 black = _wm->_colorBlack;
	uint32 white = _wm->_colorWhite;
	frameRect(Common::Rect(listRect().left - 1, listRect().top - 1, listRect().right + 1, listRect().bottom + 1), black);
	fillRect(listRect(), white);

	Common::Rect clip = listRect();
	clip.translate(_origin.x, _origin.y);
	clip.clip(_bounds);
	if (clip.isEmpty())
		return;
	Graphics::ManagedSurface sub(*_screen, clip);
	for (int row = 0; row <= visibleRows(); row++) {
		int i = _top + row;
		if (i >= (int)_items.size())
			break;
		Common::Rect cell(listRect().left, listRect().top + row * kCellHeight, listRect().right, listRect().top + (row + 1) * kCellHeight);
		cell.clip(listRect());
		bool sel = _selected[i];
		if (sel)
			fillRect(cell, black);
		// LDEF 0 draws at an indent of 4, the baseline at the font ascent
		_font->drawString(&sub, _items[i], cell.left + 4 + _origin.x - clip.left, cell.top + _origin.y - clip.top,
			cell.width() - 4, sel ? white : black);
	}
}

int DoListDialog::thumbRange() const {
	Common::Rect s = scrollRect();
	// Between the two arrow boxes, which share their lines with the track
	return (s.bottom - kScrollWidth) - (s.top + kScrollWidth - 1) - kScrollWidth + 1;
}

Common::Rect DoListDialog::thumbRect() const {
	Common::Rect s = scrollRect();
	int range = thumbRange();
	int pos = maxTop() ? (range * _top + maxTop() / 2) / maxTop() : 0;
	int top = s.top + kScrollWidth - 1 + pos;
	return Common::Rect(s.left, top, s.right, top + kScrollWidth);
}

void DoListDialog::drawScrollBar() {
	uint32 black = _wm->_colorBlack;
	uint32 white = _wm->_colorWhite;
	Common::Rect s = scrollRect();
	fillRect(s, white);
	frameRect(s, black);
	// A list that fits leaves its scroll bar inactive: no arrows, no thumb
	if (maxTop() == 0)
		return;

	Common::Rect up(s.left, s.top, s.right, s.top + kScrollWidth);
	Common::Rect down(s.left, s.bottom - kScrollWidth, s.right, s.bottom);
	for (int y = up.bottom; y < down.top - 1; y++)
		for (int x = s.left + 1; x < s.right - 1; x++)
			plot(x, y, ((x + _origin.x + y + _origin.y) & 1) ? black : white);
	frameRect(up, black);
	frameRect(down, black);
	for (int row = 0; row < ARRAYSIZE(kUpArrow); row++) {
		for (int col = 0; kUpArrow[row][col]; col++) {
			if (kUpArrow[row][col] != '#')
				continue;
			plot(up.left + col, up.top + 3 + row, black);
			plot(down.left + col, down.bottom - 4 - row, black);
		}
	}
	Common::Rect thumb = thumbRect();
	fillRect(thumb, white);
	frameRect(thumb, black);
}

void DoListDialog::draw() {
	drawFrame();
	drawList();
	drawScrollBar();
	// The default button outline, a user item the XCMD draws with
	// PenSize(3,3) and FrameRoundRect(16,16) four pixels outside Select
	Common::Rect outline(selectRect().left - 4, selectRect().top - 4, selectRect().right + 4, selectRect().bottom + 4);
	frameRoundRect(outline, 16, 3, _wm->_colorBlack);
	drawButton(selectRect(), _okText, _pressed == kPartSelect && _pressedInside);
	drawButton(cancelRect(), _cancelText, _pressed == kPartCancel && _pressedInside);
	flush();
}

void DoListDialog::flush() {
	_wm->copyRectToScreen(_screen->getBasePtr(_bounds.left, _bounds.top), _screen->pitch,
		_bounds.left, _bounds.top, _bounds.width(), _bounds.height());
}

DoListDialog::Part DoListDialog::hitTest(const Common::Point &pt, int &cell) const {
	Common::Point p(pt.x - _origin.x, pt.y - _origin.y);
	cell = -1;
	if (selectRect().contains(p))
		return kPartSelect;
	if (cancelRect().contains(p))
		return kPartCancel;
	if (listRect().contains(p)) {
		cell = _top + (p.y - listRect().top) / kCellHeight;
		return kPartCell;
	}
	Common::Rect s = scrollRect();
	if (maxTop() && s.contains(p)) {
		if (p.y < s.top + kScrollWidth)
			return kPartUp;
		if (p.y >= s.bottom - kScrollWidth)
			return kPartDown;
		Common::Rect thumb = thumbRect();
		if (p.y < thumb.top)
			return kPartPageUp;
		if (p.y >= thumb.bottom)
			return kPartPageDown;
		return kPartThumb;
	}
	return kPartNone;
}

void DoListDialog::scrollTo(int top) {
	_top = CLIP(top, 0, maxTop());
}

void DoListDialog::clickCell(int cell, bool shift, bool command, bool drag) {
	if (cell < 0 || cell >= (int)_items.size())
		return;
	if (_mode == kSelectOne || (!shift && !command && !drag)) {
		for (uint i = 0; i < _selected.size(); i++)
			_selected[i] = false;
		_selected[cell] = true;
		if (!drag)
			_anchor = cell;
		if (_mode == kSelectOne || !drag)
			return;
	}
	if (command && _mode == kSelectDisjoint && !drag) {
		_selected[cell] = !_selected[cell];
		_anchor = cell;
		return;
	}
	// Shift click or drag: the range from the anchor
	int from = MIN(_anchor, cell), to = MAX(_anchor, cell);
	if (_mode == kSelectContiguous || !command) {
		for (uint i = 0; i < _selected.size(); i++)
			_selected[i] = false;
	}
	for (int i = from; i <= to; i++)
		_selected[i] = true;
}

bool DoListDialog::run() {
	_wm->draw();
	_saved.create(_bounds.width(), _bounds.height(), _screen->format);
	_saved.copyRectToSurface(*_screen, 0, 0, _bounds);
	_wm->pushCursor(Graphics::kMacCursorArrow, nullptr);

	draw();

	bool done = false, ok = false;
	bool needsRedraw = false;
	uint32 lastClickTime = 0, nextRepeat = 0;
	int lastClickCell = -1;
	int dragCell = -1;
	int thumbGrab = 0;
	Common::Point mouse = g_system->getEventManager()->getMousePos();

	while (!done) {
		Common::Event event;
		while (g_director->pollEvent(event)) {
			switch (event.type) {
			case Common::EVENT_QUIT:
			case Common::EVENT_RETURN_TO_LAUNCHER:
				g_director->processEventQUIT();
				done = true;
				break;
			case Common::EVENT_KEYDOWN:
				// ModalDialog takes Return and Enter as the default item
				if (event.kbd.keycode == Common::KEYCODE_RETURN || event.kbd.keycode == Common::KEYCODE_KP_ENTER) {
					ok = true;
					done = true;
				}
				break;
			case Common::EVENT_LBUTTONDOWN: {
				mouse = event.mouse;
				int cell;
				Part part = hitTest(mouse, cell);
				_pressed = part;
				_pressedInside = true;
				switch (part) {
				case kPartCell: {
					uint32 now = g_system->getMillis();
					bool shift = event.kbd.flags & Common::KBD_SHIFT;
					bool command = event.kbd.flags & (Common::KBD_META | Common::KBD_CTRL);
					if (cell == lastClickCell && now - lastClickTime < kDoubleClickMs && cell < (int)_items.size()) {
						// LClick returns true on a double click, which the XCMD takes as Select
						clickCell(cell, false, false, false);
						ok = true;
						done = true;
					} else {
						clickCell(cell, shift, command, false);
					}
					lastClickCell = cell;
					lastClickTime = now;
					dragCell = cell;
					break;
				}
				case kPartUp:
				case kPartDown:
				case kPartPageUp:
				case kPartPageDown:
					nextRepeat = 0;
					break;
				case kPartThumb:
					thumbGrab = mouse.y - _origin.y - thumbRect().top;
					break;
				default:
					break;
				}
				needsRedraw = true;
				break;
			}
			case Common::EVENT_MOUSEMOVE:
				mouse = event.mouse;
				if (_pressed == kPartSelect || _pressed == kPartCancel) {
					int cell;
					bool inside = hitTest(mouse, cell) == _pressed;
					if (inside != _pressedInside) {
						_pressedInside = inside;
						needsRedraw = true;
					}
				} else if (_pressed == kPartCell) {
					// LClick follows the mouse, scrolling past the edges
					int y = mouse.y - _origin.y;
					int cell = _top + (y - listRect().top) / kCellHeight;
					if (y < listRect().top)
						cell = _top - 1;
					cell = CLIP<int>(cell, 0, (int)_items.size() - 1);
					if (cell < _top)
						scrollTo(cell);
					else if (cell >= _top + visibleRows())
						scrollTo(cell - visibleRows() + 1);
					if (cell != dragCell) {
						dragCell = cell;
						clickCell(cell, false, false, true);
						needsRedraw = true;
					}
				} else if (_pressed == kPartThumb) {
					int range = thumbRange();
					if (range > 0) {
						int pos = mouse.y - _origin.y - thumbGrab - (scrollRect().top + kScrollWidth - 1);
						pos = CLIP(pos, 0, range);
						int top = (pos * maxTop() + range / 2) / range;
						if (top != _top) {
							scrollTo(top);
							needsRedraw = true;
						}
					}
				}
				break;
			case Common::EVENT_LBUTTONUP: {
				mouse = event.mouse;
				int cell;
				if (_pressed == kPartSelect && hitTest(mouse, cell) == kPartSelect) {
					ok = true;
					done = true;
				} else if (_pressed == kPartCancel && hitTest(mouse, cell) == kPartCancel) {
					done = true;
				}
				_pressed = kPartNone;
				_pressedInside = false;
				needsRedraw = true;
				break;
			}
			case Common::EVENT_WHEELUP:
				scrollTo(_top - 1);
				needsRedraw = true;
				break;
			case Common::EVENT_WHEELDOWN:
				scrollTo(_top + 1);
				needsRedraw = true;
				break;
			default:
				break;
			}
			if (done)
				break;
		}

		// Arrows and page areas repeat while the button stays down over them
		if (!done && (_pressed == kPartUp || _pressed == kPartDown || _pressed == kPartPageUp || _pressed == kPartPageDown)) {
			uint32 now = g_system->getMillis();
			int cell;
			if (now >= nextRepeat && hitTest(mouse, cell) == (Part)_pressed) {
				int page = MAX(1, visibleRows() - 1);
				switch (_pressed) {
				case kPartUp: scrollTo(_top - 1); break;
				case kPartDown: scrollTo(_top + 1); break;
				case kPartPageUp: scrollTo(_top - page); break;
				case kPartPageDown: scrollTo(_top + page); break;
				default: break;
				}
				nextRepeat = now + kArrowRepeatMs;
				needsRedraw = true;
			}
		}

		if (needsRedraw && !done) {
			draw();
			needsRedraw = false;
		}
		g_system->updateScreen();
		g_system->delayMillis(10);
	}

	_screen->copyRectToSurface(_saved, _bounds.left, _bounds.top, Common::Rect(_bounds.width(), _bounds.height()));
	flush();
	_wm->popCursor();
	return ok;
}

} // End of anonymous namespace

void DoListXCMD::m_DoList(int nargs) {
	Common::Array<Datum> args;
	args.resize(MAX(nargs, 0));
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();

	if (nargs != 4 && nargs != 6) {
		// Three arguments name a DLOG resource; anything else is refused
		warning("DoListXCMD::m_DoList: unsupported argument count %d", nargs);
		g_lingo->push(Datum());
		return;
	}

	Common::String list = args[2].asString();
	Common::StringArray items;
	uint start = 0;
	for (;;) {
		int comma = -1;
		for (uint i = start; i < list.size(); i++) {
			if (list[i] == ',') {
				comma = i;
				break;
			}
		}
		if (comma < 0)
			break;
		items.push_back(Common::String(list.c_str() + start, comma - start));
		start = comma + 1;
	}

	Common::String modeStr = args[3].asString();
	modeStr.toUppercase();
	SelectionMode mode = kSelectOne;
	if (modeStr == "DIS")
		mode = kSelectDisjoint;
	else if (modeStr == "CON")
		mode = kSelectContiguous;

	// The dialog sits at left,top of the current port, the stage
	Common::Point origin(100, 100);
	if (nargs == 6)
		origin = Common::Point(args[4].asInt(), args[5].asInt());
	Window *stage = g_director->getStage();
	if (stage && stage->getMacWindow()) {
		const Common::Rect &dims = stage->getMacWindow()->getInnerDimensions();
		origin.x += dims.left;
		origin.y += dims.top;
	}

	DoListDialog dialog(origin, args[0].asString(), args[1].asString(), items, mode);
	if (dialog.run()) {
		const Common::Array<bool> &sel = dialog.getSelection();
		Common::String picked;
		int count = 0;
		for (uint i = 0; i < sel.size(); i++) {
			if (sel[i]) {
				count++;
				picked += ",";
				picked += items[i];
			}
		}
		g_lingo->_theResult = Datum(Common::String::format("%d", count) + picked);
	} else {
		g_lingo->_theResult = Datum("0");
	}
}

} // End of namespace Director
