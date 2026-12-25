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

#ifndef GRAPHICS_MACGUI_MACMENU_H
#define GRAPHICS_MACGUI_MACMENU_H

#include "common/str-array.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindow.h"
#include "graphics/font.h"

namespace Common {
class U32String;
class MacResManager;
class PEResources;
}

namespace Graphics {

struct MacMenuItem;
struct MacMenuSubMenu;
typedef Common::Array<MacMenuItem *> ItemArray;

struct MacMenuSubMenu {
	ItemArray items;
	Common::Rect bbox;
	int highlight;
	int visStart; // Visible start
	int visEnd; // Visible end
	int scroll;
	bool ownHeights; // Items without an icon are lower than the ones with an icon

	MacMenuSubMenu() : highlight(-1), visStart(0), visEnd(0), scroll(0), ownHeights(false) {}

	~MacMenuSubMenu();

	void enableAllItems();
};

struct MacMenuItem {
	Common::String text;
	Common::String delimiterText; // The source text of a delimiter, which has no text
	Common::U32String unicodeText;
	bool unicode;
	int action;
	int style;
	char shortcut;
	int shortcutPos;
	bool enabled;
	bool checked;
	int checkSymbol;
	ManagedSurface *icon; // owned; CLUT8 with nonzero pixels set, or a colour icon with alpha
	Common::Rect bbox;

	MacMenuSubMenu *submenu;

	MacMenuItem(const Common::String &t, int a = -1, int s = 0, char sh = 0, int sp = -1, bool e = true, bool c = false, int cs = 0) :
			text(t), unicode(false), action(a), style(s), shortcut(sh),
			shortcutPos(sp), enabled(e), checked(c), checkSymbol(cs), icon(nullptr), submenu(nullptr) {}
	MacMenuItem(const Common::U32String &t, int a = -1, int s = 0, char sh = 0, int sp = -1, bool e = true, bool c = false, int cs = 0) :
			unicodeText(t), unicode(true), action(a), style(s), shortcut(sh),
			shortcutPos(sp), enabled(e), checked(c), checkSymbol(cs), icon(nullptr), submenu(nullptr) {}

	~MacMenuItem();
};

struct MacMenuData {
	int menunum;
	const char *title;
	int action;
	byte shortcut;
	bool enabled;
};

class MacMenu : public BaseMacWindow {
public:
	MacMenu(int id, const Common::Rect &bounds, MacWindowManager *wm);
	~MacMenu();

	ManagedSurface *getBorderSurface() override { return nullptr; }
	const Common::Rect &getInnerDimensions() override { return _dims; }
	bool isDirty() override { return _contentIsDirty || _dimensionsDirty; }

	static Common::StringArray *readMenuFromResource(Common::SeekableReadStream *res);
	static MacMenu *createMenuFromPEexe(Common::PEResources *exe, MacWindowManager *wm);

	void setAlignment(Graphics::TextAlign align);

	void setCommandsCallback(void (*callback)(int, Common::String &, void *), void *data) { _ccallback = callback; _cdata = data; }
	void setCommandsCallback(void (*callback)(int, Common::U32String &, void *), void *data) { _unicodeccallback = callback; _cdata = data; }

	void addStaticMenus(const MacMenuData *data);
	void calcDimensions();
	void resize(int width, int height);

	int numberOfMenus();
	int numberOfMenuItems(MacMenuItem *menu);

	MacMenuItem *getMenuItem(int menuId);
	MacMenuItem *getMenuItem(const Common::String &menuId);
	MacMenuItem *getSubMenuItem(MacMenuItem *menu, int itemId);
	MacMenuItem *getSubMenuItem(MacMenuItem *menu, const Common::String &itemId);

	MacMenuSubMenu *addSubMenu(MacMenuSubMenu *submenu, int index = -1);
	int addMenuItem(MacMenuSubMenu *submenu, const Common::String &text, int action = -1, int style = 0, char shortcut = 0, bool enabled = true, bool checked = false);
	int addMenuItem(MacMenuSubMenu *submenu, const Common::U32String &text, int action = 0, int style = 0, char shortcut = 0, bool enabled = true, bool checked = false);
	void insertMenuItem(MacMenuSubMenu *submenu, const Common::String &text, uint pos, int action = -1, int style = 0, char shortcut = 0, bool enabled = true, bool checked = false);
	void insertMenuItem(MacMenuSubMenu *submenu, const Common::U32String &text, uint pos, int action = 0, int style = 0, char shortcut = 0, bool enabled = true, bool checked = false);
	void removeMenuItem(MacMenuSubMenu *submenu, uint pos);
	void loadMenuResource(Common::MacResManager *resFork, uint16 id);
	void loadMenuBarResource(Common::MacResManager *resFork, uint16 id);
	void createSubMenuFromString(int id, const char *string, int commandId);
	void appendMenu(MacMenuSubMenu *submenu, const Common::String &string, int defaultCommandId);
	void clearSubMenu(int id);

	MacMenuSubMenu *getSubmenu(MacMenuSubMenu *submenu, int index);

	bool draw(ManagedSurface *g, bool forceRedraw = false) override;
	void eventLoop();
	bool mouseClick(int x, int y);
	bool draw(bool forceRedraw = false) override { return false; }
	void blit(ManagedSurface *g, Common::Rect &dest) override {}

	bool processEvent(Common::Event &event) override;

	void enableCommand(int menunum, int action, bool state);
	void enableCommand(const char *menuitem, const char *menuaction, bool state);
	void enableCommand(const Common::U32String &menuitem, const Common::U32String &menuaction, bool state);
	void enableAllMenus();
	void disableAllMenus();

	bool isVisible() { return _isVisible; }
	void setVisible(bool visible, bool silent = false) override { _isVisible = visible; _contentIsDirty = true; }

	void setFont(uint16 fontID, uint16 fontSize);

	void printMenu(int level = 0, MacMenuSubMenu *submenu = nullptr);

	virtual void closeMenu();

	bool checkIntersects(Common::Rect &rect);

	// macmenuItem operations
	void setCheckMark(MacMenuItem *menuItem, bool checkMark);
	bool getCheckMark(MacMenuItem *menuItem);

	void setEnabled(MacMenuItem *menuItem, bool enabled);
	bool getEnabled(MacMenuItem *menuItem);

	// The encoding of the item texts that are not Unicode
	Common::CodePage getMenuEncoding() const;

	void setName(MacMenuItem *menuItem, const Common::String &name);
	Common::String getName(MacMenuItem *menuItem);

	void setAction(MacMenuItem *menuItem, int actionId);
	int getAction(MacMenuItem *menuItem);

	int getLastSelectedMenuItem() { return _lastActiveItem; };
	int getLastSelectedSubmenuItem() { return _lastActiveSubItem; };
	void clearLastSelectedSubmenuItem() { _lastActiveSubItem = -1; }
	void getMenuShortCut(uint16 key, int &menuItem, int &submenuItem);

	void renderSubmenu(MacMenuSubMenu *menu, bool recursive = true);

	// Place the submenus next to the items of their (maybe scrolled) parent
	void calcNestedMenuBounds(MacMenuSubMenu *submenu);

	int getScrollDirection() { return _scrollDirection; }

	int getDropdownItemHeight() { return _menuDropdownItemHeight; }
	int getItemHeight(const MacMenuSubMenu *submenu) const; // The highest item
	int getItemHeight(const MacMenuSubMenu *submenu, int item) const;
	int getItemTop(const MacMenuSubMenu *submenu, int item) const; // From the first visible item
	int getItemAt(const MacMenuSubMenu *submenu, int y) const; // Counted from the first visible item
	int getMaxVisibleItems(const MacMenuSubMenu *submenu) const;
	// Use the items' own heights in a menu that shows at y without scrolling.
	// One that scrolls gives all items the height of the highest one.
	void chooseItemHeights(MacMenuSubMenu *submenu, int y);
	// Show an icon left of the item text, taking ownership of it. The item
	// grows to the icon's height.
	void setItemIcon(MacMenuSubMenu *submenu, int item, ManagedSurface *icon);

	void setOverlayDirty(bool dirty) { _overlayDirty = dirty; _contentIsDirty |= dirty; }

	Common::Array<MacMenuSubMenu *> _menustack;

protected:
	Common::Rect _bbox;
	ItemArray _items;
	bool _isVisible;
	bool _dimensionsDirty;
	bool _overlayDirty;
	int _menuDropdownItemHeight;

	int _activeItem;
	int _activeSubItem;

	bool _isModal;

	// parentLeft is the left edge of the parent menu, or -1 for a top-level menu
	void calcSubMenuBounds(MacMenuSubMenu *menu, int x, int y, int parentLeft = -1);

private:
	ManagedSurface _tempSurface;
	TextAlign _align;
	int _menuLeftDropdownPadding;
	int _menuRightDropdownPadding;

private:
	bool checkCallback(bool unicode = false);
	const Font *getMenuFont(int slant = kMacFontRegular);
	bool isMultiByteText() const;
	int getTextWidth(const Font *font, const Common::String &text) const;
	void drawText(ManagedSurface *dst, const Font *font, const Common::String &text, int x, int y, int w, uint32 color) const;
	const Common::String getAcceleratorString(MacMenuItem *item, const char *prefix);
	void processTabs();
	void processSubmenuTabs(MacMenuSubMenu *submenu);

	int calcSubMenuWidth(MacMenuSubMenu *menu);

	bool keyEvent(Common::Event &event);
	bool mouseRelease(int x, int y);
	bool mouseMove(int x, int y);

	bool processMenuShortCut(uint16 ascii);

	void drawSubMenuArrow(ManagedSurface *dst, int x, int y, int color);
	bool contains(int x, int y);

	void drawScrollArrow(int arrowX, int arrowY, int direction);

	MacMenuItem *findMenuItem(const Common::String &menuId, const Common::String &itemId);
	MacMenuItem *findMenuItem(int menuId, int itemId);


	uint16 _fontID;
	uint16 _fontSize;
	const Font *_font;
	Font *_loadedFont;

	int _lastActiveItem;
	int _lastActiveSubItem;

	int _selectedItem;

	bool _scrollTimerActive;
	int _scrollDirection;

	void (*_ccallback)(int action, Common::String &text, void *data);
	void (*_unicodeccallback)(int action, Common::U32String &text, void *data);
	void *_cdata;
};

} // End of namespace Graphics

#endif
