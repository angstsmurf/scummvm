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

#ifndef GRAPHICS_MACGUI_MACTEXT_H
#define GRAPHICS_MACGUI_MACTEXT_H

#include "graphics/macgui/mactext-canvas.h"

namespace Graphics {

struct SelectedText {
	int startX, startY;
	int endX, endY;
	int startRow, startCol;
	int endRow, endCol;

	SelectedText() {
		startX = startY = -1;
		endX = endY = -1;
		startRow = startCol = -1;
		endRow = endCol = -1;
	}

	bool needsRender() {
		return startX != endX || startY != endY;
	}
};

/** A link of a text, as listed by MacText::getLinks() */
struct MacTextLink {
	Common::U32String link;   ///< What the link leads to, as returned by MacText::getMouseLink()
	Common::U32String text;   ///< The text of the link, as shown
	Common::Rect bounds;      ///< The area of the text, in the coordinates of the whole text
};

class MacText : public MacWidget {
public:
	MacText(MacWidget *parent, int x, int y, int w, int h, MacWindowManager *wm, const Common::U32String &s, const MacFont *font, uint32 fgcolor, uint32 bgcolor, int maxWidth, TextAlign textAlignment = kTextAlignLeft, int interlinear = 0, uint16 border = 0, uint16 gutter = 0, uint16 boxShadow = 0, bool fixedDims = true, bool scrollBar = false);
	// 0 pixels between the lines by default

	MacText(const Common::U32String &s, MacWindowManager *wm, const MacFont *font, uint32 fgcolor, uint32 bgcolor, int maxWidth, TextAlign textAlignment, int interlinear = 0, bool fixedDims = true, bool scrollBar = false);

	MacText(const Common::U32String &s, MacWindowManager *wm, const Font *font, uint32 fgcolor, uint32 bgcolor, int maxWidth, TextAlign textAlignment, int interlinear = 0, bool fixedDims = true, bool scrollBar = false);

	virtual ~MacText();

	virtual void resize(int w, int h);
	bool processEvent(Common::Event &event) override;

	bool needsRedraw() override { return _contentIsDirty || _cursorDirty; }

	WindowClick isInScrollBar(int x, int y) const;
	void setScrollBar(bool enable);
	void resizeScrollBar(int w, int h);

	void setAutoSelect(bool enable) { _autoSelect = enable; }

	void render();
	void restartCursorTimer();
	void stopCursorTimer();
	void undrawCursor();
	/**
	 * Leave the insertion point out of the widget's own surface. The owner
	 * then inverts getVisibleCursorRect() wherever it draws the text, as Mac
	 * TextEdit and Windows do.
	 */
	void setCursorOnDestination(bool enable) { _cursorOnDestination = enable; }
	/**
	 * @param rect Where the insertion point is, relative to the widget
	 * @return false if it isn't to be seen now
	 */
	bool getVisibleCursorRect(Common::Rect &rect);
	void drawStep(ManagedSurface *g, ManagedSurface *src,  ManagedSurface *border, int x, int y, int w, int h, int xoff, int yoff, uint32 transcolor, uint32 btcolor);
	void draw(ManagedSurface *g, int x, int y, int w, int h, int xoff, int yoff);
	bool draw(ManagedSurface *g, bool forceRedraw = false) override;
	bool draw(bool forceRedraw = false) override;
	void drawToPoint(ManagedSurface *g, Common::Rect srcRect, Common::Point dstPoint);
	void drawToPoint(ManagedSurface *g, Common::Point dstPoint);

	ManagedSurface *getRawSurface() { return _canvas._surface; }
	// The masks are 0xff where the text draws, and kMaskFrame on the border,
	// the box shadow and the scroll bar
	enum { kMaskFrame = 0x80 };
	ManagedSurface *getGlyphMask() { return _glyphMaskSurface; }
	ManagedSurface *getCharBoxMask() { return _charBoxMaskSurface; }
	// The text colors of the boxes: a box with the value n in its mask has
	// number n - 1. Boxes with higher values have no color of their own
	const Common::Array<uint32> &getCharBoxColors() const { return _canvas._charBoxColors; }

	int getInterLinear() { return _canvas._interLinear; }
	void setInterLinear(int interLinear);
	/**
	 * Place every line this many pixels below the previous one, whatever
	 * its fonts, as a TextEdit record with a fixed lineHeight does. The
	 * glyphs keep their size, so lines may overlap. 0 turns it off.
	 */
	void setFixedLineHeight(int height);
	// Lay the text out like Windows: it starts at the very edge of the box,
	// and the character boxes are as high as the line
	void setWindowsLayout(bool windows);
	// Without it only a return ends a line, as in a TextEdit record with a
	// negative crOnly, and the box cuts off what does not fit
	void setWordWrap(bool wrap);
	// Also break lines after a hyphen inside a word, as Director's Text Xtra does
	void setWrapAfterHyphens(bool wrap);
	void setMaxWidth(int maxWidth);
	void setDefaultFormatting(uint16 fontId, byte textSlant, uint16 fontSize,
														uint16 palinfo1, uint16 palinfo2, uint16 palinfo3);
	const MacFontRun &getDefaultFormatting() { return _defaultFormatting; }

	void setAlignOffset(TextAlign align);
	TextAlign getAlign() { return _canvas._textAlignment; }
	virtual Common::Point calculateOffset();
	void setActive(bool active) override;
	void setEditable(bool editable);
	void setInputPadding(bool enable){ _addInputPadding = enable; }

	void setColors(uint32 fg, uint32 bg) override;
	// set fgcolor for line x
	void setTextColor(uint32 color, uint32 line);
	void setTextColor(uint32 color, uint32 start, uint32 end);
	// Look up the colours given as RGB in the text again, after the palette
	// has changed, and set the background to its new match. Returns true if
	// any of them changed.
	bool refreshTextColors(uint32 bgcolor);
	uint32 getBackgroundColor() const { return _canvas._tbgcolor; }

	void appendText(const Common::U32String &str, int fontId = kMacFontSystem, int fontSize = 12, int fontSlant = kMacFontRegular, bool skipAdd = false);
	void appendText(const Common::U32String &str, int fontId = kMacFontSystem, int fontSize = 12, int fontSlant = kMacFontRegular, uint16 r = 0, uint16 g = 0, uint16 b = 0, bool skipAdd = false);
	void appendText(const Common::U32String &str, const Font *font, uint16 r = 0, uint16 g = 0, uint16 b = 0, bool skipAdd = false);

	int getTextFont() { return _defaultFormatting.fontId; }
	void enforceTextFont(uint16 fontId);

	int getRowCount();

	// because currently, we are counting linespacing as font height
	int getTextSize() { return _defaultFormatting.fontSize; }
	void setTextSize(int textSize);

	int getTextSize(int start, int end);
	void setTextSize(int textSize, int start, int end);

	uint32 getTextColor() { return _defaultFormatting.fgcolor; }
	uint32 getTextColor(int start, int end);

	int getTextFont(int start, int end);
	void setTextFont(int fontId, int start, int end);

	int getTextSlant() { return _defaultFormatting.textSlant; }
	int getTextSlant(int start, int end);
	void setTextSlant(int textSlant, int start, int end);
	void enforceTextSlant(int textSlant);

	// director text related-functions
	int getMouseChar(int x, int y);
	// The character at a place in the text, from 1 on
	int getCharAt(int x, int y);
	int getMouseWord(int x, int y);
	int getMouseItem(int x, int y);
	int getMouseLine(int x, int y);
	Common::U32String getMouseLink(int x, int y);

	/** List the links of the text in reading order. Links in tables are not listed. */
	Common::Array<MacTextLink> getLinks();

	bool setImageArchive(const Common::Path &name) { return _canvas._imageArchive.setImageArchive(name); }

private:
	MacFontRun getTextChunks(int start, int end);
	void setTextChunks(int start, int end, int param, void (*callback)(MacFontRun &, int));

	void appendText_(const Common::U32String &strWithFont, uint oldLen);
	void deletePreviousCharInternal(int *row, int *col);
	void insertTextFromClipboard();
	MacFontRun getFgColor();

public:
	void appendTextDefault(const Common::U32String &str, bool skipAdd = false);
	void appendTextDefault(const Common::String &str, bool skipAdd = false);
	void clearText();
	void removeLastLine();
	int getLineCount() { return _canvas._text.size(); }
	int getLastLineWidth();
	int getTextHeight() { return _canvas._textMaxHeight; }
	/** The height with what the last line's outline and shadow need below it */
	int getInkHeight() { return _canvas.getInkHeight(); }
	int getLineHeight(int line);
	int getTextMaxWidth() { return _canvas._textMaxWidth; }

	void setText(const Common::U32String &str);

	void setFixDims(bool fixed) { _fixedDims = fixed; }
	bool getFixDims() { return _fixedDims; }

	void deleteSelection();
	void deletePreviousChar(int *row, int *col);
	void addNewLine(int *row, int *col);
	void insertChar(byte c, int *row, int *col);

	void getChunkPosFromIndex(int index, uint &lineNum, uint &chunkNum, uint &offset);
	/**
	 * @param nearest Pick the closest gap between two characters, as a click
	 *                does, rather than the left side of the character at x.
	 */
	void getRowCol(int x, int y, int *sx, int *sy, int *row, int *col, int *chunk_ = nullptr, bool nearest = false);
	/**
	 * Gives the position of a character: its left edge on the baseline of its
	 * line. index counts from 0 in the plain text, a paragraph end being one
	 * character; the text's length is the place after its last character.
	 *
	 * @param aligned add the line's alignment offset to x
	 * @returns false if index lies outside the text
	 */
	bool getCharPos(int index, Common::Point &pos, bool aligned = true);
	void getLineCharacter(int x, int y, int *sx, int *sy, int *line, int *character, int *chunk_ = nullptr);
	Common::U32String getTextChunk(int startRow, int startCol, int endRow, int endCol, bool formatted = false, bool newlines = true);

	Common::U32String getSelection(bool formatted = false, bool newlines = true);
	uint getSelectionIndex(bool start);

	bool isTrackingClick() const override { return _trackingClick; }
	// The selection as it was before the click that is being tracked
	const Common::U32String &getSelectionBeforeClick() const { return _selectionBeforeClick; }
	uint getSelectionIndexBeforeClick(bool start) const { return start ? _selStartBeforeClick : _selEndBeforeClick; }
	void clearSelection();
	Common::U32String cutSelection();
	const SelectedText *getSelectedText() { return &_selectedText; }
	bool hasSelection() { return _selectedText.endY != -1; }

	int getLineSpacing() { return _canvas._interLinear; }

	/**
	 * set the selection of mactext
	 * @param pos pos of selection, 0 represent first, -1 represent the end of text
	 * @param start selection start or selection end
	 */
	void setSelection(int pos, bool start);

	// The position of the insertion point in the text
	uint getCursorIndex();
	void setCursorIndex(uint pos);

	// The insertion point and the selection, to carry them over to a new
	// text or a new widget
	struct EditPosition {
		bool hasSelection = false;
		uint cursor = 0;
		uint selStart = 0;
		uint selEnd = 0;
	};
	EditPosition getEditPosition();
	// The click that activates the field also places the insertion point
	void setMarkOnActivate(bool enable) { _markOnActivate = enable; }
	void setEditPosition(const EditPosition &position);

	Common::U32String getEditedString();
	Common::U32String getText() { return _str; }
	Common::U32String getPlainText();

	void setSelRange(int selStart, int selEnd);

	void scroll(int delta);

	// The scroll bar works like in the Director 3-5 projectors
	bool isTrackingScrollBar() const override { return _scrollPart != kScrollPartNone; }
	/** Goes on scrolling while the mouse button is held down in the scroll bar */
	void stepScrollBar();
	/** Ends the click in the scroll bar where the mouse was last seen */
	void endScrolling() { stopScrolling(_scrollMouse); }
	/**
	 * Slows the repeated scrolling down at first (Director 4 and later).
	 * Without this, holding the button down in the track also stops once the
	 * thumb has reached the mouse (Director 3).
	 */
	void setPacedScrolling(bool enable) { _pacedScrolling = enable; }
	// The text height that the thumb of the scroll bar goes by, -1 for that of the text
	void setScrollBarTextHeight(int height) { _scrollBarTextHeight = height; }
	/** Shows the text from this many pixels below its top */
	void setScrollPos(int pos);
	int getScrollPos() const { return _scrollPos; }
	/** The area the text shows in, inside the border and the scroll bar */
	Common::Rect getViewRect() const;
	/** The top of a line, in pixels from the top of the text */
	int getLineTop(int line) const { return _canvas._text[line].y; }

	// Markdown
public:
	void setMarkdownText(const Common::U32String &str);

private:
	void init(uint32 fgcolor, uint32 bgcolor, int maxWidth, TextAlign textAlignment, int interlinear, bool macFontMode);
	bool isCutAllowed();

	enum ScrollPart {
		kScrollPartNone,
		kScrollPartLineUp,
		kScrollPartLineDown,
		kScrollPartPageUp,
		kScrollPartPageDown,
		kScrollPartThumb
	};

	// These are relative to the widget
	Common::Rect getScrollBarRect() const;
	Common::Rect getArrowRect(ScrollPart part) const;
	// Empty if there is nothing to scroll
	Common::Rect getThumbRect();
	int getThumbOffset() const;

	int getScrollLineCount();
	int getScrollTextHeight();
	int getLineAt(int pos);
	void scrollToLineAt(int pos);
	ScrollPart getScrollPart(const Common::Point &pos);
	void startScrolling(const Common::Point &mouse);
	void trackScrolling(const Common::Point &mouse);
	void stopScrolling(const Common::Point &mouse);
	void scrollOnce();
	void drawScrollBar(ManagedSurface *g);
	// The offset of the character at the mouse; false outside of the text
	bool toTextPos(int &x, int &y) const;

	void recalcDims();

	void drawSelection(int xoff, int yoff);
	void updateCursorPos();

	void startMarking(int x, int y);
	// Select the word at this position; false if there is none
	bool selectWord(int x, int y);
	void updateTextSelection(int x, int y);

	/**
	 * Clears the text of the last chunk.
	 */
	void clearChunkInput();

public:
	int _cursorX, _cursorY;
	bool _cursorState;
	int _cursorRow, _cursorCol;

	bool _cursorDirty;
	bool _cursorOnDestination = false;
	bool _markOnActivate = false;
	Common::Rect *_cursorRect;
	bool _cursorOff;
	bool _selectable;

	int _scrollPos;

	bool _fullRefresh;

protected:
	Common::U32String _str;
	const MacFont *_macFont;

	bool _fixedDims;
	bool _scrollBar;
	MacWindowBorder _scrollBorder;
	ManagedSurface _borderSurface;
	uint32 _borderSurfaceKey = 0; // the _colorGreen _borderSurface was built with
	ManagedSurface _borderMaskSurface;

	int _selEnd;
	int _selStart;

	MacTextCanvas _canvas;

	MacFontRun _defaultFormatting;
	MacFontRun _currentFormatting;

private:
	ManagedSurface *_cursorSurface;
	ManagedSurface *_cursorSurface2;

	ManagedSurface *_glyphMaskSurface;
	ManagedSurface *_charBoxMaskSurface;

	int _editableRow;

	bool _addInputPadding;

	bool _inTextSelection;
	uint32 _lastClickTime = 0;
	Common::Point _lastClickPos;
	bool _trackingClick = false;
	Common::U32String _selectionBeforeClick;
	uint _selStartBeforeClick = 0;
	uint _selEndBeforeClick = 0;
	SelectedText _selectedText;
	bool _selectionIsDirty;

	MacMenu *_menu;

	bool _autoSelect;

	ScrollPart _scrollPart = kScrollPartNone;
	bool _pacedScrolling = true;
	int _scrollBarTextHeight = -1;
	bool _scrollArrowPressed = false;
	Common::Point _scrollMouse;
	Common::Point _scrollMouseStart;
	uint32 _scrollWaitFor = 0;	// in ticks
	uint32 _scrollUntil = 0;
	int _scrollDelay = 0;
};

int getStringWidth(MacFontRun &format, const Common::U32String &str);

} // End of namespace Graphics

#endif
