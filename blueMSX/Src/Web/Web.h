/*****************************************************************************
**
** Interface between the parts of the web build.
** Copyright (C) 2026 Hesoten
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
**    this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
**    this list of conditions and the following disclaimer in the documentation
**    and/or other materials provided with the distribution.
**
** 3. Neither the name of the copyright holder nor the names of its
**    contributors may be used to endorse or promote products derived from
**    this software without specific prior written permission.
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
** CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
** SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
** INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
** CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
** ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
******************************************************************************
*/
#ifndef WEB_H
#define WEB_H

#ifdef __cplusplus
extern "C" {
#endif

/* Calls Module.event(name, a, b) of the page. */
void webEvent(const char* name, int a, int b);

/* Performs a start or stop requested by a theme button and reports the run state to the page. */
void webRunState(void);

/* webValuesLoad sets the settings given as "name=value" separated by spaces, before the machine
** is built. webValuesApply applies them to the machine after it is built. */
void webValuesLoad(const char* text);
void webValuesApply(void);

/* Loads the text of webSettings. webStart calls this before it sets up the mixer. */
void webToolLoadSettings(const char* text);

/* Rewind and frame steps (WebRewind.c). webRewindReset is called before each start and reads the
** settings. webRewindPeriod and webRewindSnapshots return parameters of boardRunBegin.
** webRewindSync returns the length of the next slice in ms, negative for a replay, 0 for the
** default length or WEB_NO_RUN when it must not run. */
#define WEB_NO_RUN (-99)
void webRewindReset(void);
int  webRewindPeriod(void);
int  webRewindSnapshots(void);
int  webRewindSync(int ahead);
int  webRewindHeld(void);
void webStepEnd(void);

/* Returns non-zero during a replay, which must not repeat writes to a tape or disk. */
int  webReplaying(void);

void webRewindFrame(int presented, int vintShows);
void webFrameDone(void);
void webAudioClear(void);

#ifdef __cplusplus
}
#endif

#endif
