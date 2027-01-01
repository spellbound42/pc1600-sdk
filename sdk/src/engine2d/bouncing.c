/*-------------------------------------------------------------------------
;  engine2d layer, building block: balls that bounce off each other and off the edges of an area
;  (c) spellbound
;
;  A frame is up to 8 steps, and a step looks at all pairs. So the places of the objects and their ways of
;  one step are kept in tables for the time of the frame, and the two loops over them are short.
--------------------------------------------------------------------------*/

#include "PC1600.h"
#include "engine2d/bouncing.h"


#ifdef L_sdkMoveBouncing
#define MOVERS  16                          // objects of the group

static Object   *movers[MOVERS];            // the objects that exist
static USHORT8  count;
static SHORT16  places[2 * MOVERS];         // first all x, then all y
static SHORT16  ways[2 * MOVERS];           // of one step
static BOOL     holds[MOVERS];              // it stands at the edge for the rest of the frame

typedef struct {
    UCHAR   low;                            // first dot
    UCHAR   room;                           // dots from there that a place can take
} Axis;

static const Bouncing *area;
static Axis     axes[2];                    // of the area: x, y
static BOOL     leaves;                     // an object has left the area
static UCHAR    size;                       // of the objects
static USHORT16 near;                       // the size in 1/16 dots
static USHORT16 nearSquare;
static USHORT8  shift;                      // a step is 1/2^shift of the speed

#define DOT(aPlace)     (((UCHAR *)(aPlace))[1])

static struct {
    UCHAR   distance;                       // two are close if they are less than this apart, in whole dots
    UCHAR   width;                          // 2 * distance + 1
} close;
static USHORT8  behind;                     // objects after the first one of a pair
static BOOL     searching;                  // a close pair is all that is asked for

// --- One object ---

static void readPlace(USHORT8 aIndex) {
    places[aIndex] = movers[aIndex]->x;
    places[aIndex + MOVERS] = movers[aIndex]->y;
}

static void writePlace(USHORT8 aIndex) {
    movers[aIndex]->x = places[aIndex];
    movers[aIndex]->y = places[aIndex + MOVERS];
}

static void setWay(USHORT8 aIndex) {
    const Object *object = movers[aIndex];
    SHORT16 dx = object->dx, dy = object->dy;
    USHORT8 n;

    if (holds[aIndex]) {
        dx = dy = 0;
    }
    for (n = shift; n; n--) {
        dx >>= 1;
        dy >>= 1;
    }
    ways[aIndex] = dx;
    ways[aIndex + MOVERS] = dy;
}

static BOOL isOutside(USHORT8 aIndex) {
    const SHORT16 *place = &places[aIndex];
    UCHAR   dots = DOT(place) - axes[0].low;

    if (dots >= axes[0].room) {
        return TRUE;
    }
    dots = DOT(place + MOVERS) - axes[1].low;
    return dots >= axes[1].room;
}

// One axis: outside it goes back to the edge and turns, TRUE. The dots wrap at 256, so a little less than 0 is a lot.
// The room ends with the last 1/256 of the last dot, else a dot stays empty at the right and at the bottom.
static BOOL bounceAxis(SHORT16 *aPlace, SHORT16 *aSpeed, const Axis *aAxis) {
    UCHAR   dots = DOT(aPlace) - aAxis->low;
    SHORT16 speed = *aSpeed;

    if (dots < aAxis->room) {
        return FALSE;
    }
    if (dots > 0xF0) {                      // up to 15 dots before the low edge
        *aPlace = (USHORT16)aAxis->low << 8;
        if (speed >= 0) {                   // on its way back already
            return FALSE;
        }
    } else {
        *aPlace = ((USHORT16)(UCHAR)(aAxis->low + aAxis->room) << 8) - 1;
        if (speed <= 0) {
            return FALSE;
        }
    }
    speed = -speed;
    if (area->loss) {
        speed -= speed / (1 << area->loss);
    }
    *aSpeed = speed;
    return TRUE;
}

static void moveBy(USHORT8 aIndex, SHORT16 aX, SHORT16 aY) {
    places[aIndex] += aX;
    places[aIndex + MOVERS] += aY;
}

// The object has crossed the edge in one large step: back to where it did, to 1/8 of the step, but still outside.
static void findCrossing(USHORT8 aIndex) {
    SHORT16 dx = ways[aIndex], dy = ways[aIndex + MOVERS];
    SHORT16 x = places[aIndex], y = places[aIndex + MOVERS];
    USHORT8 n;

    for (n = 4; n; n--) {
        dx >>= 1;
        dy >>= 1;
        if (isOutside(aIndex)) {
            x = places[aIndex];
            y = places[aIndex + MOVERS];
            moveBy(aIndex, -dx, -dy);
        } else {
            moveBy(aIndex, dx, dy);
        }
    }
    if (!isOutside(aIndex)) {
        places[aIndex] = x;
        places[aIndex + MOVERS] = y;
    }
}

static void bounceOffEdge(USHORT8 aIndex) {
    Object  *object = movers[aIndex];
    BOOL    turns;

    if (!shift) {
        findCrossing(aIndex);
    }
    turns = bounceAxis(&places[aIndex], &object->dx, &axes[0]);
    if (bounceAxis(&places[aIndex + MOVERS], &object->dy, &axes[1])) {
        turns = TRUE;
    }
    holds[aIndex] = TRUE;
    setWay(aIndex);
    if (turns && area->hit) {
        writePlace(aIndex);
        area->hit(object, NULL);
        readPlace(aIndex);
    }
}

// --- Two objects ---

static BOOL isFree(const Object *aObject) {             // it touches nothing
    return !aObject->type || aObject->type->flags & OBJECT_SAFE;
}

static void stepBack(USHORT8 aIndex) {
    moveBy(aIndex, -ways[aIndex], -ways[aIndex + MOVERS]);
}

static SHORT16  gapX, gapY;                 // from the first to the second one of a pair, in 1/16 dots, less than 256
static SHORT16  stepX, stepY;               // how the gap has changed in the last step
static SHORT16  speedX, speedY;             // of the second one, seen from the first one
static USHORT16 square;                     // of the distance
static UCHAR    push[3];                    // speed * gap
static USHORT16 share;                      // of the gap that they exchange, in 1/256

// Assembler: the products have 24 bits, C takes 32 and ten times as long.

// Sets square. TRUE: they overlap
static BOOL overlap(void) __naked {
    __asm
        ld      hl, (_gapX)
        call    squareOf
        push    hl
        ld      hl, (_gapY)
        call    squareOf
        pop     de
        add     hl, de
        ld      (_square), hl
        ld      de, (_nearSquare)
        or      a, a
        sbc     hl, de
        ld      a, #0
        rla
        ret
    squareOf:                                   ; HL = HL * HL
        call    absolute
        ld      c, l
        ex      de, hl
        ; falls through
    multiply:                                   ; A:HL = DE * C
        ld      hl, #0
        xor     a, a
        ld      b, #8
    bitOfC:
        add     hl, hl
        rla
        rlc     c
        jr      nc, noAdd
        add     hl, de
        adc     a, #0
    noAdd:
        djnz    bitOfC
        ret
    absolute:                                   ; HL = |HL|, M: it was negative
        bit     7, h
        ret     z
    negate:
        xor     a, a
        sub     a, l
        ld      l, a
        sbc     a, a
        sub     a, h
        ld      h, a
        ret
    __endasm;
}

// Sets push. TRUE: they come closer
static BOOL comeCloser(void) __naked {
    __asm
        ld      hl, (_speedX)
        ld      de, (_gapX)
        call    signedProduct
        push    af
        push    hl
        ld      hl, (_speedY)
        ld      de, (_gapY)
        call    signedProduct
        pop     de
        add     hl, de
        pop     de                              ; D = highest byte
        adc     a, d
        ld      c, a
        xor     a, a                            ; -(C:HL), carry if it was not 0
        sub     a, l
        ld      (_push), a
        ld      a, #0
        sbc     a, h
        ld      (_push + 1), a
        ld      a, #0
        sbc     a, c
        ld      (_push + 2), a
        ld      a, c                            ; negative: closer
        rlca
        and     a, #1
        ret
    signedProduct:                              ; A:HL = HL * DE, DE less than 256
        ld      a, h
        xor     a, d
        push    af
        call    absolute
        ex      de, hl
        call    absolute
        ld      c, l
        call    multiply
        ld      c, a
        pop     af
        rlca
        ld      a, c
        ret     nc
        xor     a, a
        sub     a, l
        ld      l, a
        ld      a, #0
        sbc     a, h
        ld      h, a
        ld      a, #0
        sbc     a, c
        ret
    __endasm;
}

// share = push * 256 / square
static void findShare(void) __naked {
    __asm
        ld      hl, (_push + 1)
        ld      de, (_square)
        ld      a, (_push)
        ld      c, #0
        ld      b, #16
    bitOfShare:
        sla     c
        rla
        adc     hl, hl
        jr      c, more
        sbc     hl, de
        jr      nc, fits
        add     hl, de
        djnz    bitOfShare
        jr      ready
    more:
        or      a, a
        sbc     hl, de
    fits:
        inc     c
        djnz    bitOfShare
    ready:
        ld      b, a
        ld      (_share), bc
        ret
    __endasm;
}

// share / 256 * aGap
static SHORT16 takeShare(SHORT16 aGap) __naked {
    aGap;
    __asm
        push    hl
        call    absolute
        ld      c, l
        ld      de, (_share)
        call    multiply
        ld      de, #128
        add     hl, de
        adc     a, #0
        ld      l, h
        ld      h, a
        pop     af                              ; A = high byte of the gap
        rlca
        call    c, negate
        ex      de, hl
        ret
    __endasm;
}

static BOOL isShort(SHORT16 aGap) {
    return (USHORT16)(aGap + near) < 2 * near;
}

// They overlap by up to a step. The gap where they touched, to 1/8 of the step: the direction from the overlap would be too
// thin, by 3 degrees on average and up to 10.
static void findTouch(void) {
    USHORT8 n;
    BOOL    back = TRUE;

    for (n = 3; n; n--) {
        stepX >>= 1;
        stepY >>= 1;
        if (back) {
            gapX -= stepX;
            gapY -= stepY;
        } else {
            gapX += stepX;
            gapY += stepY;
        }
        back = overlap() && isShort(gapX) && isShort(gapY);     // after a wide step the square may be too large
    }
}

// Elastic, equal weights: they exchange their speeds along the line between the centres.
static void bounceOffEachOther(USHORT8 aIndex1, USHORT8 aIndex2) {
    const SHORT16 *of1 = &places[aIndex1];
    const SHORT16 *of2 = &places[aIndex2];
    Object  *one, *two;
    SHORT16 part;

    gapX = (*of2 - *of1) >> 4;
    gapY = (of2[MOVERS] - of1[MOVERS]) >> 4;
    if ((USHORT16)(gapX < 0 ? -gapX : gapX) + (gapY < 0 ? -gapY : gapY) >= near + near / 2) {
        return;                             // most of those that only pass, without a multiplication
    }
    one = movers[aIndex1];
    two = movers[aIndex2];
    speedX = two->dx - one->dx;
    speedY = two->dy - one->dy;
    if (((speedX ^ gapX) | (speedY ^ gapY)) >= 0) {     // they part on both axes, seen by the signs alone
        return;
    }
    if (!overlap() || !square || !comeCloser()) {
        return;
    }
    of1 = &ways[aIndex1];
    of2 = &ways[aIndex2];
    stepX = (*of2 - *of1) >> 4;
    stepY = (of2[MOVERS] - of1[MOVERS]) >> 4;
    stepBack(aIndex1);
    stepBack(aIndex2);
    findTouch();
    comeCloser();
    findShare();
    part = takeShare(gapX);
    one->dx -= part;
    two->dx += part;
    part = takeShare(gapY);
    one->dy -= part;
    two->dy += part;
    if (area->hit) {
        writePlace(aIndex1);
        writePlace(aIndex2);
        area->hit(one, two);
        readPlace(aIndex1);
        readPlace(aIndex2);
    }
    setWay(aIndex1);
    setWay(aIndex2);
}

// --- All objects ---

// Finds the movers of the group. Result: its highest bit is that of the highest speed in whole dots.
static UCHAR findMovers(const Group *aGroup) {
    Object  *each = aGroup->list;
    UCHAR   bits = 0, dots;
    USHORT8 n;

    count = 0;
    for (n = aGroup->count; n && count < MOVERS; n--, each++) {
        if (each->type) {
            dots = each->dx >> 8;
            bits |= dots & 0x80 ? ~dots : dots;
            dots = each->dy >> 8;
            bits |= dots & 0x80 ? ~dots : dots;
            movers[count] = each;
            readPlace(count++);
        }
    }
    return bits;
}

// Called for each close pair, with the number of objects after the first one, and from the second one on.
// TRUE ends the search.
static BOOL touch(USHORT8 aBehind1, USHORT8 aBehind2) {
    USHORT8 index1 = count - 1 - aBehind1, index2 = count - aBehind2;
    const Object *one = movers[index1];
    const Object *two = movers[index2];

    if (!(one->dx | one->dy | two->dx | two->dy) || isFree(one) || isFree(two)) {   // often two that lie side by side
        return FALSE;
    }
    if (!searching) {
        bounceOffEachOther(index1, index2);
    }
    return searching;
}

// --- The two loops over all objects, called in every step ---
// Assembler: the speed, they take a quarter of the time of C, and C needs half of a long frame for them.

// All objects go one step. Sets leaves if one has left the area.
static void moveAll(void) __naked {
    __asm
        ld      iy, #_axes
        ld      hl, #_places
        ld      de, #_ways
        call    axis
        inc     iy
        inc     iy
        ld      hl, #_places + 2 * MOVERS
        ld      de, #_ways + 2 * MOVERS
    axis:
        ld      a, (_count)
        ld      b, a
        ld      c, 0 (iy)                       ; low
    move:
        ld      a, (de)
        add     a, (hl)
        ld      (hl), a
        inc     hl
        inc     de
        ld      a, (de)
        adc     a, (hl)
        ld      (hl), a
        inc     hl
        inc     de
        sub     a, c
        cp      a, 1 (iy)                       ; room
        jr      c, inside
        ld      a, #1
        ld      (_leaves), a
    inside:
        djnz    move
        ret
    __endasm;
}

// Calls touch() for each pair that is close on both axes. TRUE: touch() has ended the search.
static BOOL findPairs(void) __naked {
    __asm
        push    ix
        ld      ix, #_places + 1                ; IX = whole dots of the first one
        ld      a, (_count)
    first:
        dec     a
        jr      z, done                         ; nothing after it, A = FALSE
        ld      (_behind), a
        ld      b, a
        ld      hl, #_close
        ld      a, 0 (ix)
        sub     a, (hl)
        ld      c, a                            ; C, D = lowest x, y that is close
        ld      a, 2 * MOVERS (ix)
        sub     a, (hl)
        ld      d, a
        inc     hl
        ld      e, (hl)                         ; E = width
        push    ix
        pop     hl
    second:
        inc     hl
        inc     hl
        ld      a, (hl)
        sub     a, c
        cp      a, e
        jr      c, closeX
    next:
        djnz    second
        inc     ix
        inc     ix
        ld      a, (_behind)
        jr      first
    closeX:
        push    hl
        ld      a, l
        add     a, #2 * MOVERS
        ld      l, a
        jr      nc, samePage
        inc     h
    samePage:
        ld      a, (hl)
        pop     hl
        sub     a, d
        cp      a, e
        jr      nc, next
        push    hl
        push    de
        push    bc
        ld      a, (_behind)
        ld      l, b
        call    _touch
        pop     bc
        pop     de
        pop     hl
        or      a, a
        jr      z, next
    done:
        pop     ix
        ret
    __endasm;
}

static BOOL touchAll(UCHAR aDistance) {
    close.distance = aDistance;
    close.width = 2 * aDistance + 1;
    return findPairs();
}

void sdkMoveBouncing(UCHAR aGroup, const Bouncing *aBouncing) {
    UCHAR   speed = findMovers(&gameGroups[aGroup]);
    USHORT8 most = aBouncing->steps;        // locals: SDCC 4.2.0 loses aBouncing in a loop that counts shift
    USHORT8 steps = 1, halves = 0, n;
    BOOL    meet = TRUE;

    if (!count) {
        return;
    }
    area = aBouncing;
    size = movers[0]->type->width;
    near = (USHORT16)size << 4;
    nearSquare = near * near;
    axes[0].low = area->left;
    axes[0].room = area->right + 2 - size - area->left;
    axes[1].low = area->top;
    axes[1].room = area->bottom + 2 - size - area->top;
    if (speed) {
        searching = TRUE;
        meet = touchAll(size + 2 * speed + 2);  // else nobody can reach another in this frame
        while (meet && speed && steps < most) {
            speed >>= 1;
            steps <<= 1;
            halves++;
        }
    }
    searching = FALSE;
    shift = halves;
    for (n = 0; n < count; n++) {
        holds[n] = FALSE;
        setWay(n);
    }
    for (; steps; steps--) {
        leaves = FALSE;
        moveAll();
        if (meet) {
            touchAll(size);
        }
        if (leaves) {
            for (n = 0; n < count; n++) {
                if (isOutside(n)) {
                    bounceOffEdge(n);
                }
            }
        }
    }
    for (n = 0; n < count; n++) {
        writePlace(n);
    }
}
#endif
