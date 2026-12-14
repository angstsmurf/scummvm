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

// C interface of libruffle_scummvm, the Ruffle Flash player built for
// ScummVM (crate "ruffle_scummvm" in the scummvm branch of a Ruffle tree;
// see devtools/ruffle/README). Ruffle is MIT / Apache-2.0 licensed.

#ifndef DIRECTOR_LINGO_XTRAS_CAST_RUFFLE_H
#define DIRECTOR_LINGO_XTRAS_CAST_RUFFLE_H

#include <stddef.h>
#include <stdint.h>

extern "C" {

typedef struct RufflePlayer RufflePlayer;

RufflePlayer *ruffle_player_new(const uint8_t *data, size_t len, const char *url, uint32_t width, uint32_t height, uint32_t sampleRate);
void ruffle_player_free(RufflePlayer *p);

void ruffle_player_movie_info(RufflePlayer *p, uint32_t *width, uint32_t *height, double *frameRate);
void ruffle_player_set_size(RufflePlayer *p, uint32_t width, uint32_t height);
void ruffle_player_set_transparent(RufflePlayer *p, int32_t transparent);
void ruffle_player_set_running(RufflePlayer *p, int32_t running);

void ruffle_player_tick(RufflePlayer *p, double dtMs);
int32_t ruffle_player_needs_render(RufflePlayer *p);
// R, G, B, A bytes, straight alpha
int32_t ruffle_player_render(RufflePlayer *p, uint8_t *rgba, size_t pitch);

int32_t ruffle_player_mouse_move(RufflePlayer *p, double x, double y);
int32_t ruffle_player_mouse_button(RufflePlayer *p, double x, double y, int32_t down);
int32_t ruffle_player_mouse_leave(RufflePlayer *p);
int32_t ruffle_player_text_input(RufflePlayer *p, uint32_t codepoint);
// named: 1 left, 2 up, 3 right, 4 down, 5 enter, 6 escape, 7 backspace,
// 8 tab, 9 shift, 10 control, 11 alt, 12 delete, 13 home, 14 end,
// 15 page up, 16 page down; 0 = the character codepoint
int32_t ruffle_player_key(RufflePlayer *p, uint32_t named, uint32_t codepoint, int32_t down);

uint32_t ruffle_player_current_frame(RufflePlayer *p);
uint32_t ruffle_player_total_frames(RufflePlayer *p);
int32_t ruffle_player_is_playing(RufflePlayer *p);
void ruffle_player_play(RufflePlayer *p);
void ruffle_player_stop(RufflePlayer *p);
void ruffle_player_goto_frame(RufflePlayer *p, uint32_t frame);
uint32_t ruffle_player_frame_of_label(RufflePlayer *p, const char *label);

int32_t ruffle_player_set_variable(RufflePlayer *p, const char *path, const char *value);
char *ruffle_player_get_variable(RufflePlayer *p, const char *path);
void ruffle_string_free(char *s);

// Files the movies load (XML, variables, other SWFs) are read through this
// callback; it answers with ruffle_fetch_supply(ctx, ...) or not at all.
typedef void (*RuffleFetchCallback)(void *user, const char *url, void *ctx);
void ruffle_set_fetch_callback(RuffleFetchCallback cb, void *user);
void ruffle_fetch_supply(void *ctx, const uint8_t *data, size_t len);

// getURL requests (FSCommands come as "FSCommand:<cmd>" with the
// arguments as target); strings valid until the next call
int32_t ruffle_player_next_url(RufflePlayer *p, const char **url, const char **target);

// Stereo interleaved signed 16-bit; callable from the audio thread
void ruffle_player_mix_audio(const RufflePlayer *p, int16_t *out, size_t frames);

}

#endif
