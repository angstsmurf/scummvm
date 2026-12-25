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

#include "common/events.h"
#include "common/system.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/managed_surface.h"
#include "video/video_decoder.h"

#include "director/director.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/videocontroller.h"
#include "director/window.h"
#include "director/castmember/digitalvideo.h"

namespace Director {

// The art below has one character per pixel. The Windows bar uses
//   . black   + white   o light grey   * grey
// and the Mac one . for black and a to m for its greys, from dark to light.
static const byte macGreys[] = { 0x54, 0x66, 0x77, 0x87, 0x96, 0xa5, 0xb3, 0xc0, 0xcd, 0xda, 0xe7, 0xf3, 0xff };

// Sizes measured in QuickTime for Windows 2 (Director 4.0.4) and on pictures
// of QuickTime for Mac
enum {
	kWinBarHeight = 18,
	kMacBarHeight = 16,
	kWinButtonWidth = 17,	// with one of its borders
	kWinTrackLeft = 40,
	kWinTrackRight = 41,	// from the right edge of the bar
	kWinThumbWidth = 11,
	kMacThumbWidth = 12,
	kMacThumbLeft = 32,
	kMacThumbRight = 44,	// from the right edge of the bar
	kMacCapWidth = 38,
	kMacButtonWidth = 15,
	kMacButtonsLeft = 31,	// end of the two left buttons
	kMacButtonsRight = 31,	// start of the two right ones, from the right
	kMinBarWidth = 2 * kMacCapWidth + kMacThumbWidth,

	kPopupWidth = 20,
	kPopupHeight = 90,
	kPopupKnobTop = 8,	// knob offset in the popup at full volume
	kPopupKnobRange = 66,	// added to it when silent
	kPopupBarOffset = 6,	// how far a popup at full volume starts above the bar

	kStepDelay = 500,	// before a held step button repeats
	kStepInterval = 100
};

// Icons are 12 pixels wide, drawn at 3, 4 in the button cells
static const char *const winSpeaker[4][10] = {
	{
		"****.*******",
		"***..*******",
		"**...*******",
		".....*******",
		".....*******",
		".....*******",
		".....*******",
		"**...*******",
		"***..*******",
		"****.*******"
	}, {
		"****.*******",
		"***..*******",
		"**...**.****",
		".....***.***",
		".....***.***",
		".....***.***",
		".....***.***",
		"**...**.****",
		"***..*******",
		"****.*******"
	}, {
		"****.*******",
		"***..**.****",
		"**...***.***",
		".....****.**",
		".....*.**.**",
		".....*.**.**",
		".....****.**",
		"**...***.***",
		"***..**.****",
		"****.*******"
	}, {
		"****.***.***",
		"***..****.**",
		"**...*.**.**",
		".....**.**.*",
		".....**.**.*",
		".....**.**.*",
		".....**.**.*",
		"**...*.**.**",
		"***..****.**",
		"****.***.***"
	}
};

static const char *const winPlay[] = {
	"****.*******",
	"****..******",
	"****...*****",
	"****....****",
	"****.....***",
	"****....****",
	"****...*****",
	"****..******",
	"****.*******"
};

static const char *const winPause[] = {
	"***..**..***",
	"***..**..***",
	"***..**..***",
	"***..**..***",
	"***..**..***",
	"***..**..***",
	"***..**..***",
	"***..**..***"
};

static const char *const winStepBack[] = {
	"*****.**..**",
	"****..**..**",
	"***...**..**",
	"**....**..**",
	"*.....**..**",
	"**....**..**",
	"***...**..**",
	"****..**..**",
	"*****.**..**"
};

static const char *const winStepForward[] = {
	"*..**.******",
	"*..**..*****",
	"*..**...****",
	"*..**....***",
	"*..**.....**",
	"*..**....***",
	"*..**...****",
	"*..**..*****",
	"*..**.******"
};

static const char *const macLeft[] = {
	"......................................",
	".jjjkkkkjjiijjjjjjjkkkkjjiijjjjjjjjjjj",
	".iiklkkjiihggiiiiiklkkjiihggiiiiiiiiii",
	".hklkjjfhhhgffhhhklkjjihhhgffhhhhhhhhh",
	".illkjfbihbgfeghillkbbibbggfeghhhhhhhh",
	".klkkfbbjhgbfeehklkkbbjbbigfeehhhhhecb",
	".kkbbbbbjbgbhedhkkjjbbjbbigfedhhhhebcd",
	".kkbbbbbjbibhechkkjjbbjbbigfechhhhccef",
	".kjbbbbbjbibhechkjiibbjbbiffechhhhcdfg",
	".jjijfbbigibhddhjjiibbjbbifeddhhhhfdfg",
	".iihhhebigbfgdehiihhbbibbhfedehhhhhfff",
	".hhhgggeiffhdcfhhhhggiighhedcfhhhhhhhh",
	".hgggggfgfedcehhhgggggfffedcehhhhhhhhh",
	".hhgfeeeedddehhhhhgfeeeedddehhhhhhhhhh",
	".gggfeddddefgggggggfeddddefggggggggggg",
	"......................................"
};

static const char *const macRight[] = {
	"......................................",
	"jjjjjjjjjjjkkkkjjiijjjjjjjkkkkjjiijjj.",
	"iiiiiiiiiiklkkjiihggiiiiiklkkjiihggii.",
	"hhhhhhhhhklkjjihhhgffhhhklkjjihhhgffh.",
	"hhhhhhhhillkjfbibbgfeghillbbjbdhggfeg.",
	"bdfhhhhhklkkfbbjbbifeehklkbbkbbdggfee.",
	"eedghhhhkkjfbbbjbbifedhkkjbbkbbbdgfed.",
	"ffffhhhhkkfbbbbjbbifechkkjbbkbbbbdfec.",
	"gggfhhhhkjifbbbjbbhfechkjibbjbbbdhgec.",
	"ggghhhhhjjiifbbibbheddhjjibbjbbdihedd.",
	"fghhhhhhiihhhebibbhedehiihbbibdihfede.",
	"hhhhhhhhhhhggghifhhdcfhhhhgiigihfedcf.",
	"hhhhhhhhhgggggfffedcehhhgggggfffedceh.",
	"hhhhhhhhhhgfeeeedddehhhhhgfeeeedddehh.",
	"gggggggggggfeddddefgggggggfeddddefggg.",
	"......................................"
};

static const char *const macThumb[] = {
	"............",
	"jjigffeegijj",
	"ihghiihgfdhi",
	"gfijiiihgedg",
	"fhkjjiihgfce",
	"ejkjjekhggdc",
	"ejjjjekhggea",
	"ejjjiekhggea",
	"ejjiiekhgfea",
	"eiiihekggfda",
	"dghhhekgffcb",
	"fdgggggffdae",
	"gddfgffedbcg",
	"hgdcdedcacfh",
	"ggfdcaabdfgg",
	"............"
};

// Drawn over the pause sign, at 19, 4
static const char *const macPlay[] = {
	"jbdjjjj",
	"jbbdjjj",
	"jbbbdjj",
	"jbbbbdj",
	"ibbbdii",
	"ibbdiii",
	"hbdhhhh"
};

static const char *const popupTop[] = {
	"....................",
	".+++++++++++++++++o.",
	".+***************oo.",
	".+***************oo.",
	".+***************oo.",
	".+***************oo.",
	".+***************oo.",
	".+*****.....*****oo.",
	".+****..ooo..****oo."
};

static const char *const popupGroove[] = {
	".+****.ooooo.****oo."
};

static const char *const popupBottom[] = {
	".+****..ooo..****oo.",
	".+*****.....*****oo.",
	".+***************oo.",
	".+***************oo.",
	".+***************oo.",
	".+***************oo.",
	".+ooooooooooooooooo.",
	".oooooooooooooooooo.",
	"...................."
};

static const char *const popupKnob[] = {
	"**...........**",
	"*.+++++++++++.*",
	"*.............*",
	".*************.",
	".*************.",
	".*************.",
	".*************.",
	"*.............*",
	"*.ooooooooooo.*",
	"**...........**"
};

static uint32 artColor(char c) {
	Graphics::MacWindowManager *wm = g_director->_wm;
	switch (c) {
	case '.':
		return wm->_colorBlack;
	case '+':
		return wm->_colorWhite;
	case 'o':
		return wm->findBestColor(0xcc, 0xcc, 0xcc);
	case '*':
		return wm->findBestColor(0xaa, 0xaa, 0xaa);
	default:
		byte grey = macGreys[c - 'a'];
		return wm->findBestColor(grey, grey, grey);
	}
}

static void drawArt(Graphics::ManagedSurface *target, int x, int y, const char *const *art, int rows) {
	// Looking up a color is slow, and the art has only a few of them
	char lastChar = 0;
	uint32 color = 0;
	for (int row = 0; row < rows; row++) {
		for (int col = 0; art[row][col]; col++) {
			if (art[row][col] != lastChar) {
				lastChar = art[row][col];
				color = artColor(lastChar);
			}
			if (target->getBounds().contains(x + col, y + row))
				target->setPixel(x + col, y + row, color);
		}
	}
}

static void fill(Graphics::ManagedSurface *target, int left, int top, int right, int bottom, char color) {
	Common::Rect r(left, top, right, bottom);
	r.clip(target->getBounds());
	if (!r.isEmpty())
		target->fillRect(r, artColor(color));
}

// The video of a sprite that has a control bar
DigitalVideoCastMember *VideoControllers::getVideo(Channel *channel) {
	if (g_director->getVersion() < 300 || !channel->_visible || channel->_hideFromStage || !channel->isActiveVideo())
		return nullptr;

	DigitalVideoCastMember *video = (DigitalVideoCastMember *)channel->_sprite->_cast;
	if (!video->_showControls || !channel->isVideoDirectToStage() || video->_channel != channel ||
			video->_videoType != kDVQuickTime || !video->_video || !video->_video->isVideoLoaded())
		return nullptr;
	return video;
}

// QuickTime 3 has the same look on both platforms
bool VideoControllers::windowsLook() {
	return g_director->getPlatform() == Common::kPlatformWindows && g_director->getVersion() < 600;
}

// A movie without sound has no speaker button, and the rest of the left side
// moves to its place. Checked with QuickTime 2.1 for Mac, not for Windows.
int VideoControllers::getMissingSpeakerWidth(DigitalVideoCastMember *video) {
	return !windowsLook() && !video->_video->getAudioTrackCount() ? kMacButtonWidth : 0;
}

// The bar comes below the picture. A movie with only sound has no picture,
// so there it starts at the top of the sprite.
Common::Rect VideoControllers::getBarRect(Channel *channel) {
	Common::Rect bbox = channel->getBbox();
	DigitalVideoCastMember *video = (DigitalVideoCastMember *)channel->_sprite->_cast;
	int top = video->_video->getHeight() ? bbox.bottom : bbox.top;
	int height = windowsLook() ? kWinBarHeight : kMacBarHeight;
	return Common::Rect(bbox.left, top, MAX<int>(bbox.right, bbox.left + kMinBarWidth), top + height);
}

VideoControllers::Part VideoControllers::getPart(Channel *channel, const Common::Point &pos) {
	Common::Rect bar = getBarRect(channel);
	if (!bar.contains(pos))
		return kPartNone;

	int button = windowsLook() ? kWinButtonWidth : kMacButtonWidth;
	int missingSpeaker = getMissingSpeakerWidth((DigitalVideoCastMember *)channel->_sprite->_cast);
	int x = pos.x - bar.left + missingSpeaker;
	int right = bar.right - 1 - pos.x;
	if (x <= button && !missingSpeaker)
		return kPartSpeaker;
	if (x <= 2 * button)
		return kPartPlay;
	if (right <= button)
		return kPartStepForward;
	if (right <= 2 * button)
		return kPartStepBack;
	return kPartSlider;
}

// The first and last position of the thumb's left edge
static void getThumbRange(bool windows, int width, int missingSpeaker, int &first, int &last) {
	if (windows) {
		first = kWinTrackLeft - 1 - kWinThumbWidth / 2;
		last = width - kWinTrackRight + 1 - kWinThumbWidth / 2;
	} else {
		first = kMacThumbLeft - missingSpeaker;
		last = width - kMacThumbRight;
	}
}

VideoControllers::Bar VideoControllers::getBar(uint channelId) {
	Channel *channel = _window->getCurrentMovie()->getScore()->_channels[channelId];
	DigitalVideoCastMember *video = (DigitalVideoCastMember *)channel->_sprite->_cast;

	Bar bar;
	bar.rect = getBarRect(channel);
	bar.volume = video->getVolume();
	bar.playing = channel->_movieRate != 0.0;
	bar.pressed = _pressedChannel == channelId ? _pressedPart : kPartNone;

	int first, last;
	bar.missingSpeaker = getMissingSpeakerWidth(video);
	getThumbRange(windowsLook(), bar.rect.width(), bar.missingSpeaker, first, last);
	uint duration = video->getMovieTotalTimeMillis();
	uint time = MIN<uint>(video->_video->getTime(), duration);
	bar.thumb = duration ? first + (int)((uint64)time * (last - first) / duration) : first;

	if (bar.pressed == kPartSpeaker) {
		int left = MAX(0, bar.rect.left - kPopupWidth);
		bar.popup = Common::Rect(left, _popupTop, left + kPopupWidth, _popupTop + kPopupHeight);
	}
	return bar;
}

void VideoControllers::render(Graphics::ManagedSurface *target, bool force) {
	Score *score = _window->getCurrentMovie()->getScore();

	if (_pressedPart != kPartNone) {
		DigitalVideoCastMember *video = _pressedChannel < score->_channels.size() ? getVideo(score->_channels[_pressedChannel]) : nullptr;
		if (!video) {
			_pressedPart = kPartNone;
		} else if ((_pressedPart == kPartStepBack || _pressedPart == kPartStepForward) &&
				(int32)(g_system->getMillis() - _nextStep) >= 0) {
			step(video, _pressedPart == kPartStepBack ? -1 : 1);
			_nextStep = g_system->getMillis() + kStepInterval;
		}
	}

	Common::Array<Bar> bars;
	for (uint i = 0; i < score->_channels.size(); i++) {
		if (getVideo(score->_channels[i]))
			bars.push_back(getBar(i));
	}

	// Another surface, e.g. the next picture of a transition
	if (target != _window->getSurface()) {
		for (auto &bar : bars)
			draw(target, bar);
		return;
	}

	if (!force) {
		for (auto &old : _drawn) {
			bool keepsBar = false, keepsPopup = false;
			for (auto &bar : bars) {
				keepsBar |= bar.rect == old.rect;
				keepsPopup |= bar.popup == old.popup;
			}
			if (!keepsBar)
				_window->renderRect(old.rect, target, nullptr, nullptr);
			if (!keepsPopup)
				_window->renderRect(old.popup, target, nullptr, nullptr);
		}
	}

	for (auto &bar : bars) {
		bool redraw = force;
		for (auto &dirty : _window->getMacWindow()->getDirtyRectList())
			redraw |= dirty.intersects(bar.rect) || dirty.intersects(bar.popup);

		bool unchanged = false;
		for (auto &old : _drawn)
			unchanged |= old == bar;

		if (redraw || !unchanged) {
			draw(target, bar);
			_window->addDirtyRect(bar.rect);
			if (!bar.popup.isEmpty())
				_window->addDirtyRect(bar.popup);
		}
	}
	_drawn = bars;
}

void VideoControllers::draw(Graphics::ManagedSurface *target, const Bar &bar) {
	if (windowsLook())
		drawWindowsBar(target, bar);
	else
		drawMacBar(target, bar);
	if (!bar.popup.isEmpty())
		drawPopup(target, bar);
}

static void drawWindowsButton(Graphics::ManagedSurface *target, int x, int y, const char *const *icon, int rows, bool pressed) {
	// 16 x 16 pixels
	if (pressed) {
		fill(target, x, y, x + 16, y + 16, 'o');
		fill(target, x + 1, y + 1, x + 16, y + 16, '*');
		drawArt(target, x + 3, y + 4, icon, rows);
	} else {
		fill(target, x, y, x + 16, y + 16, 'o');
		fill(target, x, y, x + 15, y + 1, '+');
		fill(target, x, y, x + 1, y + 15, '+');
		fill(target, x + 1, y + 1, x + 14, y + 14, '*');
		drawArt(target, x + 2, y + 3, icon, rows);
	}
}

// The speaker shows how loud the video is
static int getSpeakerLevel(byte volume) {
	if (volume == 0)
		return 0;
	return volume <= 64 ? 1 : volume <= 192 ? 2 : 3;
}

void VideoControllers::drawWindowsBar(Graphics::ManagedSurface *target, const Bar &bar) {
	const Common::Rect &r = bar.rect;
	fill(target, r.left, r.top, r.right, r.bottom, '.');

	int top = r.top + 1;
	drawWindowsButton(target, r.left + 1, top, winSpeaker[getSpeakerLevel(bar.volume)], ARRAYSIZE(winSpeaker[0]), bar.pressed == kPartSpeaker);
	if (bar.playing)
		drawWindowsButton(target, r.left + 1 + kWinButtonWidth, top, winPause, ARRAYSIZE(winPause), bar.pressed == kPartPlay);
	else
		drawWindowsButton(target, r.left + 1 + kWinButtonWidth, top, winPlay, ARRAYSIZE(winPlay), bar.pressed == kPartPlay);
	drawWindowsButton(target, r.right - 2 * kWinButtonWidth, top, winStepBack, ARRAYSIZE(winStepBack), bar.pressed == kPartStepBack);
	drawWindowsButton(target, r.right - kWinButtonWidth, top, winStepForward, ARRAYSIZE(winStepForward), bar.pressed == kPartStepForward);

	int left = r.left + 1 + 2 * kWinButtonWidth;
	int right = r.right - 1 - 2 * kWinButtonWidth;
	fill(target, left, top, right, top + 16, '*');
	fill(target, left, top, right - 1, top + 1, '+');
	fill(target, left, top, left + 1, top + 16, '+');
	fill(target, right - 1, top + 1, right, top + 16, 'o');
	fill(target, left + 1, top + 15, right, top + 16, 'o');
	fill(target, r.left + kWinTrackLeft, top + 4, r.right - kWinTrackRight + 1, top + 12, '.');
	fill(target, r.left + kWinTrackLeft + 1, top + 5, r.right - kWinTrackRight, top + 11, 'o');

	// Three nested frames; the track shows through in the middle
	int thumb = r.left + bar.thumb;
	for (int i = 0; i < 3; i++) {
		char color = (i == 1 && bar.pressed != kPartSlider) ? '+' : '.';
		int l = thumb + i, t = top - 1 + i, rr = thumb + kWinThumbWidth - i, b = top + 17 - i;
		fill(target, l, t, rr, t + 1, color);
		fill(target, l, b - 1, rr, b, color);
		fill(target, l, t, l + 1, b, color);
		fill(target, rr - 1, t, rr, b, color);
	}
}

void VideoControllers::drawMacBar(Graphics::ManagedSurface *target, const Bar &bar) {
	const Common::Rect &r = bar.rect;
	for (int row = 0; row < kMacBarHeight; row++)
		fill(target, r.left + kMacCapWidth - bar.missingSpeaker, r.top + row, r.right - kMacCapWidth, r.top + row + 1, macLeft[row][kMacCapWidth - 1]);
	const char *left[ARRAYSIZE(macLeft)];
	for (int row = 0; row < ARRAYSIZE(macLeft); row++)
		left[row] = macLeft[row] + bar.missingSpeaker;
	drawArt(target, r.left, r.top, left, ARRAYSIZE(left));
	fill(target, r.left, r.top, r.left + 1, r.bottom, '.');
	drawArt(target, r.right - kMacCapWidth, r.top, macRight, ARRAYSIZE(macRight));
	if (!bar.playing)
		drawArt(target, r.left + 19 - bar.missingSpeaker, r.top + 4, macPlay, ARRAYSIZE(macPlay));
	drawArt(target, r.left + bar.thumb, r.top, macThumb, ARRAYSIZE(macThumb));
}

void VideoControllers::drawPopup(Graphics::ManagedSurface *target, const Bar &bar) {
	const Common::Rect &r = bar.popup;
	drawArt(target, r.left, r.top, popupTop, ARRAYSIZE(popupTop));
	for (int y = ARRAYSIZE(popupTop); y < kPopupHeight - ARRAYSIZE(popupBottom); y++)
		drawArt(target, r.left, r.top + y, popupGroove, 1);
	drawArt(target, r.left, r.bottom - ARRAYSIZE(popupBottom), popupBottom, ARRAYSIZE(popupBottom));
	drawArt(target, r.left + 2, r.top + kPopupKnobTop - 1 + (255 - bar.volume) * kPopupKnobRange / 255, popupKnob, ARRAYSIZE(popupKnob));
}

void VideoControllers::step(DigitalVideoCastMember *video, int direction) {
	uint duration = video->getMovieTotalTimeMillis();
	int frames = video->_video->getFrameCount();
	if (!duration || frames <= 0)
		return;

	int frame = (int)((uint64)video->_video->getTime() * frames / duration) + direction;
	frame = CLIP(frame, 0, frames - 1);
	// Round up, or the frame before it shows
	video->seekToMillis(frame ? (uint)((uint64)frame * duration / frames) + 1 : 0);
}

void VideoControllers::press(uint channelId, Part part, const Common::Point &pos) {
	Channel *channel = _window->getCurrentMovie()->getScore()->_channels[channelId];
	DigitalVideoCastMember *video = getVideo(channel);

	_pressedChannel = channelId;
	_pressedPart = part;
	_oldRate = channel->_movieRate;
	_oldTime = video->_video->getTime();
	_oldVolume = video->getVolume();

	switch (part) {
	case kPartSpeaker:
		// The knob starts beside the speaker
		_popupTop = getBarRect(channel).top - kPopupBarOffset - (255 - _oldVolume) * kPopupKnobRange / 255;
		break;
	case kPartSlider:
		video->setMovieRate(0.0);
		drag(pos);
		break;
	case kPartStepBack:
	case kPartStepForward:
		video->setMovieRate(0.0);
		step(video, part == kPartStepBack ? -1 : 1);
		_nextStep = g_system->getMillis() + kStepDelay;
		break;
	default:
		break;
	}
}

void VideoControllers::drag(const Common::Point &pos) {
	Channel *channel = _window->getCurrentMovie()->getScore()->_channels[_pressedChannel];
	DigitalVideoCastMember *video = getVideo(channel);
	Common::Rect bar = getBarRect(channel);

	if (_pressedPart == kPartSlider) {
		// Leaving the bar puts the thumb back
		if (pos.y < bar.top || pos.y >= bar.bottom) {
			video->seekToMillis(_oldTime);
			return;
		}
		int first, last;
		getThumbRange(windowsLook(), bar.width(), getMissingSpeakerWidth(video), first, last);
		int thumb = pos.x - bar.left - 2 - (windowsLook() ? kWinThumbWidth : kMacThumbWidth) / 2;
		thumb = CLIP(thumb, first, last);
		video->seekToMillis((uint)((uint64)video->getMovieTotalTimeMillis() * (thumb - first) / (last - first)));
	} else if (_pressedPart == kPartSpeaker) {
		// So does going far from the volume slider
		if (pos.y <= _popupTop + 3 || pos.y >= _popupTop + kPopupHeight + 23) {
			video->setVolume(_oldVolume);
			return;
		}
		int knob = CLIP(pos.y - 7 - _popupTop - kPopupKnobTop, 0, (int)kPopupKnobRange);
		video->setVolume(255 - knob * 255 / kPopupKnobRange);
	}
}

void VideoControllers::release(const Common::Point &pos) {
	Channel *channel = _window->getCurrentMovie()->getScore()->_channels[_pressedChannel];
	DigitalVideoCastMember *video = getVideo(channel);
	Part part = _pressedPart;

	_pressedPart = kPartNone;
	if (part == kPartPlay && getPart(channel, pos) == kPartPlay) {
		// The play button starts a movie that has ended from the beginning. From
		// D4 on so does the movieRate, but not in D3: checked in D3 for Mac.
		if (_oldRate == 0.0 && g_director->getVersion() < 400 && video->endOfVideo())
			video->seekToMillis(0);
		video->setMovieRate(_oldRate == 0.0 ? 1.0 : 0.0);
	} else if (part == kPartSlider && _oldRate != 0.0)
		video->setMovieRate(_oldRate);
}

bool VideoControllers::processEvent(const Common::Event &event) {
	Score *score = _window->getCurrentMovie()->getScore();

	if (_pressedPart != kPartNone && (_pressedChannel >= score->_channels.size() || !getVideo(score->_channels[_pressedChannel]))) {
		// The video went away while the mouse was down
		_pressedPart = kPartNone;
	}

	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
		for (int i = (int)score->_channels.size() - 1; i > 0; i--) {
			if (!getVideo(score->_channels[i]))
				continue;
			Part part = getPart(score->_channels[i], event.mouse);
			if (part == kPartNone)
				continue;
			press(i, part, event.mouse);
			return true;
		}
		return false;

	case Common::EVENT_MOUSEMOVE:
		if (_pressedPart == kPartNone)
			return false;
		drag(event.mouse);
		return true;

	case Common::EVENT_LBUTTONUP:
		if (_pressedPart == kPartNone)
			return false;
		release(event.mouse);
		return true;

	default:
		return false;
	}
}

} // End of namespace Director
