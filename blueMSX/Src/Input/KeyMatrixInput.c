/*****************************************************************************
**
** Key presses fed to the MSX keyboard matrix from outside the emulator.
** Copyright (C) 2026 madscient
**
** Modified 2026 by Hesoten for blueMSX+ fork.
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** This program is free software; you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation; either version 2 of the License, or
** (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
**
******************************************************************************
*/
#include "KeyMatrixInput.h"
#include "InputEvent.h"
#include "MsxPPI.h"
#include "Board.h"
#include "VDP.h"
#include "ArchEvent.h"
#include <stdlib.h>
#include <string.h>

#define MATRIX_ROWS     12
#define QUEUE_SIZE      16384
#define MAX_WAIT_MS     60000
#define IDLE_POLL_MS    10

typedef enum {
    CMD_DOWN, CMD_UP, CMD_WAIT,
    /* row is unused; value holds an event code, or a count of frames. */
    CMD_CODE_DOWN, CMD_CODE_UP, CMD_WAIT_FRAMES,
    /* Ends a rewind replay where it has got to, dropping the input recorded past it. */
    CMD_TAKE_OVER
} CommandType;

typedef struct {
    UInt8  type;
    UInt8  row;
    UInt16 value;       /* the mask, the wait, or an event code */
    UInt32 seq;         /* when an event-code command was queued; 0 for the others */
} Command;

#define CODES_MAX 256

/* Keys are held in the injected events rather than set like the host
** keyboard's: the keyboard layer resets its events on every poll while the
** window has no focus, which would let a held key go within milliseconds. */
#define X(r,k7,k6,k5,k4,k3,k2,k1,k0) { k7, k6, k5, k4, k3, k2, k1, k0 },
static const int matrix[MATRIX_ROWS][8] = {
    MSX_KEY_MATRIX(X)
};
#undef X

/* The queue is filled by whoever receives a request and emptied on the
** emulation thread, so both sides take the lock. */
static void*       lock;
static Command     queue[QUEUE_SIZE];
static int         head;
static int         count;
static int         waiting;
static UInt32      waitEnd;
static volatile int heldBack;
static UInt8       held[MATRIX_ROWS];
static UInt8       heldCode[CODES_MAX];
static BoardTimer* timer;
/* Each run of the board has its own epoch; a request bound to an epoch that ended is refused,
** so its keys cannot reach a later run. droppedEvents: event-code commands still queued when
** the last run ended. */
static int         boardOn;
static UInt32      runEpoch = 1;
static int         droppedEvents;
/* Key events dropped by the most recent run that ended with any queued, and its epoch; both 0
** if none did. */
static int         droppedKeys;
static UInt32      droppedKeysEpoch;
static UInt32      submitSeq;       /* of the event-code command queued last */

/* The commands done over the rewind window, by the 64-bit board time each left
** the queue (a wait when it ended), so a take over can queue again those done
** after the moment it takes over at. base* hold the keys down as of the oldest. */
typedef struct {
    UInt64  time;
    UInt64  start;      /* a wait's start; time for the others */
    UInt32  end;        /* a wait's end */
    Command command;
} Done;

static Done        done[QUEUE_SIZE];
static int         doneHead;
static int         doneCount;
static UInt64      waitStart;
static UInt8       baseHeld[MATRIX_ROWS];
static UInt8       baseHeldCode[CODES_MAX];
/* The newest done folded into base*: a take over before it cannot be worked out. */
static UInt64      doneCoveredFrom;

/* The keys the requests dropped for a CMD_TAKE_OVER would have let go, and what it did;
** the count tells a take over done from one queued since. */
static UInt8       takeOverRelease[CODES_MAX];
static int         tookOver;
static UInt32      tookOverMs;
static UInt32      takeOverSeq;

static void takeLock(void)
{
    if (lock != NULL) {
        archSemaphoreWait(lock, -1);
    }
}

static void dropLock(void)
{
    if (lock != NULL) {
        archSemaphoreSignal(lock);
    }
}

void keyMatrixInputInit(void)
{
    if (lock == NULL) {
        lock = archSemaphoreCreate(1);
    }
}

static int isSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

/* Decimal, or hexadecimal after 0x. Anything else, a sign included, fails. */
static const char* parseNumber(const char* p, UInt32* value)
{
    UInt32 v = 0;
    int digits = 0;

    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        for (p += 2; ; p++, digits++) {
            int d;
            if      (*p >= '0' && *p <= '9') d = *p - '0';
            else if (*p >= 'a' && *p <= 'f') d = *p - 'a' + 10;
            else if (*p >= 'A' && *p <= 'F') d = *p - 'A' + 10;
            else break;
            if (v > 0x0fffffff) return NULL;
            v = v * 16 + d;
        }
    }
    else {
        for (; *p >= '0' && *p <= '9'; p++, digits++) {
            if (v > 429496728) return NULL;
            v = v * 10 + (*p - '0');
        }
    }
    if (digits == 0 || !(*p == 0 || isSpace(*p))) {
        return NULL;
    }
    *value = v;
    return p;
}

static const char* skipSpace(const char* p)
{
    while (isSpace(*p)) p++;
    return p;
}

static int maskHasOnlyKeys(int row, UInt32 mask)
{
    int bit;

    if (mask == 0 || mask > 0xff) {
        return 0;
    }
    for (bit = 0; bit < 8; bit++) {
        if ((mask & (1 << bit)) && matrix[row][7 - bit] == EC_NONE) {
            return 0;
        }
    }
    return 1;
}

/* Fills out[] from text; returns the number of commands, or -1. */
static int parse(const char* text, Command* out, int room)
{
    const char* p = skipSpace(text);
    int n = 0;

    while (*p) {
        char op = *p++;
        UInt32 a, b;

        if (!isSpace(*p) || n == room) {
            return -1;
        }
        p = skipSpace(p);

        switch (op) {
        case 'd':
        case 'u':
            if ((p = parseNumber(p, &a)) == NULL) return -1;
            p = skipSpace(p);
            if ((p = parseNumber(p, &b)) == NULL) return -1;
            if (a >= MATRIX_ROWS || !maskHasOnlyKeys((int)a, b)) return -1;
            out[n].type  = op == 'd' ? CMD_DOWN : CMD_UP;
            out[n].row   = (UInt8)a;
            out[n].value = (UInt16)b;
            break;
        case 'w':
            if ((p = parseNumber(p, &a)) == NULL) return -1;
            if (a > MAX_WAIT_MS) return -1;
            out[n].type  = CMD_WAIT;
            out[n].row   = 0;
            out[n].value = (UInt16)a;
            break;
        default:
            return -1;
        }
        out[n].seq = 0;
        n++;
        p = skipSpace(p);
    }
    return n;
}

int keyMatrixInputSubmit(const char* text)
{
    static Command parsed[QUEUE_SIZE];
    int n;
    int i;
    int ok;

    if (text == NULL || boardGetType() != BOARD_MSX) {
        return 0;
    }

    takeLock();
    n = parse(text, parsed, QUEUE_SIZE - count);
    ok = n > 0;
    for (i = 0; ok && i < n; i++) {
        queue[(head + count) % QUEUE_SIZE] = parsed[i];
        count++;
    }
    dropLock();

    return ok;
}

int keyMatrixInputRemaining(void)
{
    int n;

    takeLock();
    n = count;
    dropLock();

    return n;
}

/* Commands that only control requests queue, unlike text commands. A take over is excluded: a
** state load also ends the replay that it would end. */
static int isEventCommand(UInt8 type)
{
    return type == CMD_CODE_DOWN || type == CMD_CODE_UP || type == CMD_WAIT_FRAMES;
}

/* Of those the key events: a key going down or up, not a wait. */
static int isKeyCommand(UInt8 type)
{
    return type == CMD_CODE_DOWN || type == CMD_CODE_UP;
}

/* Under the lock: how many queued commands are of the kind asked about. */
static int queuedOf(int (*isKind)(UInt8 type))
{
    int n = 0;
    int i;

    for (i = 0; i < count; i++) {
        n += isKind(queue[(head + i) % QUEUE_SIZE].type);
    }
    return n;
}

int keyMatrixInputRemainingEvents(void)
{
    int n;

    takeLock();
    n = queuedOf(isEventCommand);
    dropLock();

    return n;
}

int keyMatrixInputRemainingKeys(void)
{
    int n;

    takeLock();
    n = queuedOf(isKeyCommand);
    dropLock();

    return n;
}

int keyMatrixInputQueuedDown(int code)
{
    int down;
    int i;

    takeLock();
    down = takeOverRelease[code] ? 0 : -1;
    for (i = 0; i < count; i++) {
        const Command* c = &queue[(head + i) % QUEUE_SIZE];
        if (isKeyCommand(c->type) && c->value == code) {
            down = c->type == CMD_CODE_DOWN;
        }
    }
    dropLock();
    return down;
}

int keyMatrixInputHeldBack(void)
{
    return heldBack && keyMatrixInputRemaining() > 0;
}

/* All or none: half a key press delivered is a key left down. */
static int eventsValid(const KeyMatrixEvent* events, int eventCount)
{
    int i;

    if (events == NULL || eventCount <= 0) {
        return 0;
    }
    for (i = 0; i < eventCount; i++) {
        if (events[i].kind == KM_WAIT_FRAMES) {
            continue;
        }
        if ((events[i].kind != KM_DOWN && events[i].kind != KM_UP) ||
            events[i].code == 0 || events[i].code >= CODES_MAX)
        {
            return 0;
        }
    }
    return 1;
}

/* Under the lock. */
static void eventCommand(const KeyMatrixEvent* event, Command* command)
{
    command->type  = (UInt8)(event->kind == KM_DOWN ? CMD_CODE_DOWN :
                             event->kind == KM_UP   ? CMD_CODE_UP
                                                    : CMD_WAIT_FRAMES);
    command->row   = 0;
    command->value = event->code;
    command->seq   = ++submitSeq;
}

UInt32 keyMatrixInputEpoch(void)
{
    UInt32 epoch;

    takeLock();
    epoch = runEpoch;
    dropLock();
    return epoch;
}

int keyMatrixInputRunEnded(UInt32 epoch, int* dropped)
{
    int ended;

    takeLock();
    ended = runEpoch != epoch;
    *dropped = droppedEvents;
    dropLock();
    return ended;
}

int keyMatrixInputDroppedAtStop(UInt32* epoch)
{
    int left;

    takeLock();
    left = droppedKeys;
    *epoch = droppedKeysEpoch;
    dropLock();
    return left;
}

/* Under the lock. */
static int runIsOver(UInt32 epoch)
{
    return !boardOn || runEpoch != epoch;
}

int keyMatrixInputSubmitEvents(UInt32 epoch, const KeyMatrixEvent* events, int eventCount)
{
    int i;

    if (!eventsValid(events, eventCount)) {
        return 0;
    }

    takeLock();
    if (runIsOver(epoch)) {
        dropLock();
        return -1;
    }
    if (count + eventCount > QUEUE_SIZE) {
        dropLock();
        return 0;
    }

    for (i = 0; i < eventCount; i++) {
        eventCommand(&events[i], &queue[(head + count) % QUEUE_SIZE]);
        count++;
    }
    dropLock();

    return 1;
}

/* Under the lock: the text commands queued, in order and without a wait under way, and
** in release the event codes a queued command lets go. Returns the event-code key
** events queued, which a cancel or a take over drops. */
static int queuedText(Command* text, int* textCount, UInt8* release)
{
    int events = 0;
    int i;

    *textCount = 0;
    for (i = 0; i < count; i++) {
        const Command* c = &queue[(head + i) % QUEUE_SIZE];
        if (c->type == CMD_CODE_UP) {
            release[c->value] = 1;
        }
        if (isKeyCommand(c->type)) {
            events++;
        }
        else if ((c->type == CMD_DOWN || c->type == CMD_UP || c->type == CMD_WAIT) &&
                 !(i == 0 && waiting)) {
            text[(*textCount)++] = *c;
        }
    }
    return events;
}

int keyMatrixInputSubmitTakeOver(UInt32 epoch, const KeyMatrixEvent* events, int eventCount)
{
    static Command kept[QUEUE_SIZE];
    static Command text[QUEUE_SIZE];
    UInt8 release[CODES_MAX];
    int textCount;
    int dropped;
    int n = 0;
    int i;

    if (!eventsValid(events, eventCount)) {
        return -1;
    }

    takeLock();
    if (runIsOver(epoch)) {
        dropLock();
        return -2;
    }
    /* The text commands stay, after these keys; a wait under way is given up. */
    memset(release, 0, sizeof(release));
    dropped = queuedText(text, &textCount, release);
    if (1 + eventCount + textCount > QUEUE_SIZE) {
        dropLock();
        return -1;
    }
    for (i = 1; i < CODES_MAX; i++) {
        takeOverRelease[i] |= release[i];
    }
    kept[n].type    = CMD_TAKE_OVER;
    kept[n].row     = 0;
    kept[n].seq     = 0;
    kept[n++].value = 0;
    for (i = 0; i < eventCount; i++) {
        eventCommand(&events[i], &kept[n++]);
    }
    memcpy(kept + n, text, textCount * sizeof(Command));
    n += textCount;
    memcpy(queue, kept, n * sizeof(Command));
    head = 0;
    count = n;
    waiting = 0;
    tookOver = 0;
    takeOverSeq++;
    dropLock();

    return dropped;
}

int keyMatrixInputReleaseQueued(int code)
{
    int queued;
    int i;

    takeLock();
    queued = code > 0 && code < CODES_MAX && takeOverRelease[code];
    for (i = 0; i < count && !queued; i++) {
        const Command* c = &queue[(head + i) % QUEUE_SIZE];
        queued = c->type == CMD_CODE_UP && c->value == code;
    }
    dropLock();
    return queued;
}

int keyMatrixInputTookOver(UInt32* droppedMs)
{
    int finished;

    takeLock();
    finished = tookOver;
    *droppedMs = tookOverMs;
    dropLock();
    return finished;
}

/* Only event-code commands are dropped; the text commands of keyMatrixInputSubmit stay.
** The releases are queued, so the emulation thread still does every key change. */
void keyMatrixInputCancel(void)
{
    static Command kept[QUEUE_SIZE];
    static Command text[QUEUE_SIZE];
    UInt8 release[CODES_MAX];
    int   textCount;
    int   i;
    int   n = 0;

    takeLock();
    /* A key is let go only if a dropped command would have let it go, so a how=press hold
    ** stays; so is one that a dropped take over was to let go. */
    memcpy(release, takeOverRelease, sizeof(release));
    memset(takeOverRelease, 0, sizeof(takeOverRelease));
    queuedText(text, &textCount, release);
    /* A text wait under way stays first, as onTimer ends the wait at the head. */
    if (waiting && queue[head].type == CMD_WAIT) {
        kept[n++] = queue[head];
    }
    else {
        waiting = 0;
    }
    for (i = 1; i < CODES_MAX; i++) {
        if (release[i] && heldCode[i]) {
            kept[n].type    = CMD_CODE_UP;
            kept[n].row     = 0;
            kept[n].seq     = ++submitSeq;
            kept[n++].value = (UInt16)i;
        }
    }
    memcpy(kept + n, text, textCount * sizeof(Command));
    n += textCount;
    memcpy(queue, kept, n * sizeof(Command));
    head = 0;
    count = n;
    dropLock();
}

static void press(int row, int mask, int down)
{
    int bit;

    for (bit = 0; bit < 8; bit++) {
        if (mask & (1 << bit)) {
            inputEventInject(matrix[row][7 - bit], down);
        }
    }
    held[row] = (UInt8)(down ? (held[row] | mask) : (held[row] & ~mask));
}

static void applyHeld(const Command* c, UInt8* rows, UInt8* codes)
{
    switch (c->type) {
    case CMD_DOWN:      rows[c->row] |= (UInt8)c->value;    break;
    case CMD_UP:        rows[c->row] &= (UInt8)~c->value;   break;
    case CMD_CODE_DOWN: codes[c->value] = 1;                break;
    case CMD_CODE_UP:   codes[c->value] = 0;                break;
    }
}

static void foldOldestDone(void)
{
    doneCoveredFrom = done[doneHead].time;
    applyHeld(&done[doneHead].command, baseHeld, baseHeldCode);
    doneHead = (doneHead + 1) % QUEUE_SIZE;
    doneCount--;
}

static void noteDone(UInt64 now, const Command* command)
{
    Done* d;

    if (doneCount == QUEUE_SIZE) {
        foldOldestDone();
    }
    d = &done[(doneHead + doneCount++) % QUEUE_SIZE];
    d->time    = now;
    d->start   = waiting ? waitStart : now;
    d->end     = waitEnd;
    d->command = *command;
}

/* A key let go or pressed outside the queue is noted as done, so the keys held come
** out right when a later take over works them out again. */
static void noteKey(UInt64 now, int type, int row, int value)
{
    Command c;

    c.type  = (UInt8)type;
    c.row   = (UInt8)row;
    c.value = (UInt16)value;
    c.seq   = 0;
    noteDone(now, &c);
}

/* Under the lock: the command at the head leaves the queue. */
static void takeHead(UInt64 now)
{
    noteDone(now, &queue[head]);
    head = (head + 1) % QUEUE_SIZE;
    count--;
    waiting = 0;
}

static void forgetDone(void)
{
    doneCount = 0;
    doneCoveredFrom = 0;
    memcpy(baseHeld, held, sizeof(baseHeld));
    memcpy(baseHeldCode, heldCode, sizeof(baseHeldCode));
}

void keyMatrixInputTrimDone(UInt64 before)
{
    takeLock();
    while (doneCount > 0 && done[doneHead].time <= before) {
        foldOldestDone();
    }
    dropLock();
}

UInt64 keyMatrixInputDoneCoveredFrom(void)
{
    UInt64 from;

    takeLock();
    from = doneCoveredFrom;
    dropLock();
    return from;
}

void keyMatrixInputForgetDone(void)
{
    takeLock();
    forgetDone();
    dropLock();
}

/* The keys held and the commands queued at a board time that a rewind may have gone back to. */
typedef struct {
    UInt8   rows[MATRIX_ROWS];
    UInt8   codes[CODES_MAX];
    int     kept;           /* the commands in done that were done by then */
    int     waiting;
    UInt64  waitStart;
    UInt32  waitEnd;
    int     count;
    Command commands[QUEUE_SIZE];
} InputState;

/* Under the lock: the keys down at now, and the queue then, with what was done after now at
** its front. Without requeue that is left out, and the keys it would have let go are up. */
static const InputState* keysAt(UInt64 now, int requeue)
{
    static InputState m;
    int i;

    /* A take over asked by the agent is next: what it gives up is not queued again. */
    if (count > 0 && queue[head].type == CMD_TAKE_OVER) {
        requeue = 0;
    }
    m.kept = 0;
    m.count = 0;
    memcpy(m.rows, baseHeld, sizeof(m.rows));
    memcpy(m.codes, baseHeldCode, sizeof(m.codes));
    while (m.kept < doneCount && done[(doneHead + m.kept) % QUEUE_SIZE].time <= now) {
        applyHeld(&done[(doneHead + m.kept) % QUEUE_SIZE].command, m.rows, m.codes);
        m.kept++;
    }
    /* Never at the cost of what is still queued, which may hold a key's release. */
    if (requeue && doneCount - m.kept + count > QUEUE_SIZE) {
        requeue = 0;
    }
    /* A wait under way now is under way again, to the end it had; one begun
    ** after now starts again when it is reached. */
    m.waiting = waiting && waitStart <= now;
    m.waitStart = waitStart;
    m.waitEnd = waitEnd;
    /* Not queued again, the keys it would have let go are let go now. */
    for (i = m.kept; !requeue && i < doneCount; i++) {
        const Command* c = &done[(doneHead + i) % QUEUE_SIZE].command;
        if (c->type == CMD_CODE_UP) {
            m.codes[c->value] = 0;
        }
        if (c->type == CMD_UP) {
            m.rows[c->row] &= (UInt8)~c->value;
        }
    }
    for (i = m.kept; requeue && i < doneCount; i++) {
        const Done* d = &done[(doneHead + i) % QUEUE_SIZE];
        if (i == m.kept && d->start <= now &&
            (d->command.type == CMD_WAIT || d->command.type == CMD_WAIT_FRAMES)) {
            m.waiting = 1;
            m.waitStart = d->start;
            m.waitEnd = d->end;
        }
        m.commands[m.count++] = d->command;
    }
    for (i = 0; i < count; i++) {
        m.commands[m.count++] = queue[(head + i) % QUEUE_SIZE];
    }
    return &m;
}

void keyMatrixInputTakeOver(UInt64 now, int requeue)
{
    const InputState* m;
    int i;

    takeLock();
    m = keysAt(now, requeue);
    memcpy(queue, m->commands, m->count * sizeof(Command));
    head = 0;
    count = m->count;
    waiting = m->waiting;
    waitStart = m->waitStart;
    waitEnd = m->waitEnd;
    doneCount = m->kept;

    for (i = 0; i < MATRIX_ROWS; i++) {
        if (held[i] & ~m->rows[i]) {
            noteKey(now, CMD_UP, i, held[i] & ~m->rows[i]);
            press(i, held[i] & ~m->rows[i], 0);
        }
        if (m->rows[i] & ~held[i]) {
            noteKey(now, CMD_DOWN, i, m->rows[i] & ~held[i]);
            press(i, m->rows[i] & ~held[i], 1);
        }
    }
    for (i = 1; i < CODES_MAX; i++) {
        if (heldCode[i] != m->codes[i]) {
            noteKey(now, m->codes[i] ? CMD_CODE_DOWN : CMD_CODE_UP, 0, i);
            inputEventInject(i, m->codes[i]);
            heldCode[i] = m->codes[i];
        }
    }
    dropLock();
}

struct KeyMatrixSnapshot {
    UInt8   codes[CODES_MAX];
    int     waiting;        /* the first command is a wait under way */
    UInt64  waitStart;
    UInt32  waitEnd;
    UInt32  seq;            /* submitSeq then: a later command was queued since */
    int     count;
    Command commands[1];
};

KeyMatrixSnapshot* keyMatrixInputSave(UInt64 now)
{
    KeyMatrixSnapshot* saved;
    const InputState* m;
    int i;

    takeLock();
    m = keysAt(now, 1);
    saved = malloc(sizeof(KeyMatrixSnapshot) + m->count * sizeof(Command));
    if (saved != NULL) {
        memcpy(saved->codes, m->codes, sizeof(saved->codes));
        /* A take over still to come is not saved, so its keys are let go already. */
        for (i = 1; i < CODES_MAX; i++) {
            saved->codes[i] = saved->codes[i] && !takeOverRelease[i];
        }
        saved->waiting   = m->waiting && m->count > 0 && m->commands[0].type == CMD_WAIT_FRAMES;
        saved->waitStart = m->waitStart;
        saved->waitEnd   = m->waitEnd;
        saved->seq       = submitSeq;
        saved->count     = 0;
        for (i = 0; i < m->count; i++) {
            if (isEventCommand(m->commands[i].type)) {
                saved->commands[saved->count++] = m->commands[i];
            }
        }
    }
    dropLock();
    return saved;
}

void keyMatrixInputFreeSnapshot(KeyMatrixSnapshot* saved)
{
    free(saved);
}

/* Under the lock: a text command holds the key of the event code down. */
static int heldInRow(int code)
{
    int row;
    int bit;

    for (row = 0; row < MATRIX_ROWS; row++) {
        for (bit = 0; bit < 8; bit++) {
            if ((held[row] & (1 << bit)) && matrix[row][7 - bit] == code) {
                return 1;
            }
        }
    }
    return 0;
}

/* Under the lock: the event-code command queued as seq is still in the queue. */
static int seqQueued(UInt32 seq)
{
    int i;

    for (i = 0; i < count; i++) {
        if (queue[(head + i) % QUEUE_SIZE].seq == seq) {
            return 1;
        }
    }
    return 0;
}

int keyMatrixInputRestore(const KeyMatrixSnapshot* saved, int* requeued)
{
    static Command text[QUEUE_SIZE];
    UInt8 release[CODES_MAX];
    int   wasWaiting;
    int   textCount;
    int   dropped = 0;
    int   i;

    takeLock();
    /* A text wait under way stays with the text commands, and starts again. */
    wasWaiting = waiting;
    waiting = 0;
    queuedText(text, &textCount, release);
    if (saved->count + textCount > QUEUE_SIZE) {
        waiting = wasWaiting;
        dropLock();
        return -1;
    }
    for (i = 0; i < count; i++) {
        const Command* c = &queue[(head + i) % QUEUE_SIZE];
        dropped += isKeyCommand(c->type) && (Int32)(c->seq - saved->seq) > 0;
    }
    *requeued = 0;
    for (i = 0; i < saved->count; i++) {
        *requeued += isKeyCommand(saved->commands[i].type) && !seqQueued(saved->commands[i].seq);
    }
    memset(takeOverRelease, 0, sizeof(takeOverRelease));
    memcpy(queue, saved->commands, saved->count * sizeof(Command));
    memcpy(queue + saved->count, text, textCount * sizeof(Command));
    head      = 0;
    count     = saved->count + textCount;
    waiting   = saved->waiting;
    waitStart = saved->waitStart;
    waitEnd   = saved->waitEnd;
    for (i = 1; i < CODES_MAX; i++) {
        if (heldCode[i] != saved->codes[i]) {
            inputEventInject(i, saved->codes[i] || heldInRow(i));
            heldCode[i] = saved->codes[i];
        }
    }
    dropLock();
    return dropped;
}

void keyMatrixInputRunTakeOver(void)
{
    UInt8  release[CODES_MAX];
    UInt32 seq;
    UInt32 ms;
    UInt64 now;
    int    code;

    /* Unlocked for the board, which puts the keys as they were at the moment taken over at;
    ** what this take over lets go is taken out first, apart from one queued meanwhile. */
    takeLock();
    if (count == 0 || queue[head].type != CMD_TAKE_OVER) {
        dropLock();
        return;
    }
    head = (head + 1) % QUEUE_SIZE;
    count--;
    seq = takeOverSeq;
    memcpy(release, takeOverRelease, sizeof(release));
    memset(takeOverRelease, 0, sizeof(takeOverRelease));
    dropLock();

    ms = boardRewindTakeOver(0);
    now = boardSystemTime64();

    takeLock();
    for (code = 1; code < CODES_MAX; code++) {
        if (release[code] && heldCode[code]) {
            noteKey(now, CMD_CODE_UP, 0, code);
            inputEventInject(code, 0);
            heldCode[code] = 0;
        }
    }
    if (seq == takeOverSeq) {
        tookOverMs = ms;
        tookOver = 1;
    }
    dropLock();
    /* The keys behind it go in now, not at the next look at the queue. */
    keyMatrixInputBoardRearm();
}

/* Carries out commands until a wait or the end of the queue, and sleeps until
** the wait is over; with nothing queued it looks again every few
** milliseconds. */
static void onTimer(void* ref, UInt32 time)
{
    UInt32 next = time + boardFrequency() / 1000 * IDLE_POLL_MS;
    UInt64 now64 = boardSystemTime64();
    UInt32 now;

    takeLock();

    /* Held back, nothing is taken: what was taken before the rewind is read back
    ** from the rewind input log, and the rest follows from where the rewind began. */
    heldBack = boardRewindReplaying();
    /* A state load re-arms the timer at once, which would cut the wait short. */
    if (!heldBack && waiting && (Int32)(waitEnd - time) > 0) {
        next = waitEnd;
    }
    else if (!heldBack && waiting) {
        takeHead(now64);
    }

    while (count > 0 && !waiting && !heldBack) {
        Command* c = &queue[head];

        /* Carried out at a sync, where no rewind is under way. */
        if (c->type == CMD_TAKE_OVER) {
            break;
        }
        if (c->type == CMD_WAIT) {
            waiting = 1;
            waitStart = now64;
            next = time + boardFrequency() / 1000 * c->value;
            waitEnd = next;
            break;
        }
        if (c->type == CMD_WAIT_FRAMES) {
            int refresh = vdpGetRefreshRate();
            if (refresh <= 0) {
                refresh = 60;
            }
            waiting = 1;
            waitStart = now64;
            /* Converted here, not when queued, so a 50/60 Hz switch mid string is honoured. */
            next = time + boardFrequency() / (UInt32)refresh * c->value;
            waitEnd = next;
            break;
        }
        if (c->type == CMD_CODE_DOWN || c->type == CMD_CODE_UP) {
            int down = c->type == CMD_CODE_DOWN;
            inputEventInject(c->value, down);
            heldCode[c->value] = (UInt8)down;
        }
        else {
            press(c->row, c->value, c->type == CMD_DOWN);
        }
        takeHead(now64);
    }

    dropLock();

    /* boardTimerAdd drops a timer whose time has passed, and the time handed
    ** to a callback is its own timeout, which the clock may already be past.
    ** A zero wait would otherwise stop the queue for good. */
    now = boardSystemTime();
    if (next - time <= now - time) {
        next = now + 1;
    }
    boardTimerAdd(timer, next);
}

/* Under the lock: whatever was still queued belonged to the run that ended. Keys pressed
** here are let go, so none stays down into the next run. */
static void endRun(void)
{
    int row;

    droppedEvents = queuedOf(isEventCommand);
    /* If this run drops none, keep the numbers of the last one that did, for status to report. */
    if (queuedOf(isKeyCommand) > 0) {
        droppedKeys = queuedOf(isKeyCommand);
        droppedKeysEpoch = runEpoch;
    }
    runEpoch++;
    boardOn = 0;
    for (row = 0; row < MATRIX_ROWS; row++) {
        if (held[row]) {
            press(row, held[row], 0);
        }
    }
    for (row = 0; row < CODES_MAX; row++) {
        if (heldCode[row]) {
            inputEventInject(row, 0);
            heldCode[row] = 0;
        }
    }
    head = 0;
    count = 0;
    waiting = 0;
    heldBack = 0;
    memset(takeOverRelease, 0, sizeof(takeOverRelease));
    tookOver = 0;
    forgetDone();
}

void keyMatrixInputBoardStart(void)
{
    takeLock();
    /* The last run has not called keyMatrixInputBoardStop: the wait for its thread timed out. */
    if (boardOn) {
        endRun();
    }
    boardOn = 1;
    dropLock();
    timer = boardTimerCreate(onTimer, NULL);
    boardTimerAdd(timer, boardSystemTime() + 1);
}

/* The timer is not part of a state, so a load leaves it unarmed and the queue stuck. */
void keyMatrixInputBoardRearm(void)
{
    if (timer != NULL) {
        boardTimerAdd(timer, boardSystemTime() + 1);
    }
}

void keyMatrixInputBoardStop(void)
{
    if (timer != NULL) {
        boardTimerDestroy(timer);
        timer = NULL;
    }

    takeLock();
    endRun();
    dropLock();
}
