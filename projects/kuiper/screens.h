/*-------------------------------------------------------------------------
;  KUIPER BELT: the screens that wait for a key
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __screens_included
#define __screens_included

#include "PC1600.h"
#include "pictures.h"

#define IS_SOUND_OFF    (PEEK8(MODEF) & 0x01)       // BEEP OFF, of BASIC or of the game

UCHAR waitInPause(void);                    // for any key or button. KEY_BREAK = back

// The two texts of a page, to set before showPage. They are kept in the screen buffer until the next frame.
#define TEXT1   ((CHAR *)screen[2])
#define TEXT2   ((CHAR *)screen[3])
CHAR *setText(CHAR *aDest, const CHAR *aText);                          // returns the end of the text
void setStageText(CHAR *aDest, const CHAR *aBefore, UCHAR aStage);      // "Neptune 30 AU" behind aBefore
void setBestText(CHAR *aDest, USHORT16 aBest);                          // "Score  2840   Best 12340"
void setShipsText(CHAR *aDest, UCHAR aShips, UCHAR aNew);               // "Score  2840   Ships 3+1", 0 new ones: "Ships 3"

void playFanfare(void);                     // to the end, unless the sound is off

// The pages return the key. KEY_BREAK = back. showPage waits for ENTER or BREAK, or a button for them.
UCHAR showPage(const CHAR *aHeading);
// The start page shows the title picture first, once after loading: the page draws over it.
UCHAR showStartPage(UCHAR aStage, USHORT16 aBest, BOOL aGodMode);

#endif
