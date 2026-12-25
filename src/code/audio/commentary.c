// commentary.c -- the commentators. The game reports events with Comm_EventNotify; they wait in a queue, the
// one with the lowest priority number first. Comm_Update takes one of them for each frame and offers it to
// all reactions. One that matches picks a phrase, whose sample is loaded and played.

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

static uint64 Comm_LoadASB(int inID, uint64 inOffset, char *inMemory);
static EventQueue gEventQueue;
static uint16 gComm_SampleBlockHeaderData[4992];
static char *gComm_MemFileStorage;
static char *gComm_MCMem;
static bool gComm_AudioActive;
static float gComm_AllianceScores[5];
static PhraseQueue gPhraseQueue;
static Reaction *gCurReaction;
static AllianceStruct *gCommCurWinner;
static int gCommDataLevel;
static int gCommRequiredDataLevel;
static int gCommMCCountdownSample;
static float gCommTimeUntilUpdate;
int gComm_FileHandleCount;
static tFILE gComm_AsyncFileHandles[32];
uint16 gComm_ASBList[30];
uint16 gComm_ASBCount;

// All that can be said. The members are the link of the queue, the number of the last time, the block of samples, the
// speaker, the sample and the text
Phrase gCommPhrases[] = {
    { { NULL }, 0, 0, eComm_Speaker_Colour, 35, "It's rainin’ money!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 34, "That plane is leaking cash like a sieve." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 33, "Ya gotta smash if you want the cash." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 37,
            "If they can't hit the cargo plane, they'll never get the cash inside." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 0, "Duck and Cover, everyone!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 1, "Tonight's forecast- heavy rain.  Of bombs, that is!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 2, "Look out be-loooowwww……" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 3, "That-sa spic-ey meata-ball!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 4, "That one’s got a nice trajectory." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 5, "Where do those bombs come from, anyway?" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 6, "Hardly seems fair, using bombs like that." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 7, "Mmm, nothing like the taste of bombs in the morning." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 18,
            "The trick to bombing effectively is to fly over the biggest line of targets you can find." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 38, "Now THAT's a bomb." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 39, "Remember folks, the object is to DESTROY the other planes." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 9, "That's gonna leave a mark!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 10, "Ooo, that stings!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 12, "They'll feel that in the morning!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 15, "Mmm, I like where this is going." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 8, "Wow, that's gotta hurt!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 74, "That's why they call it World Destruction League." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 13, "Whoo hoo, take that ya lousy ground targets!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 14, "Impressive, if you like that kind of thing." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 16, "Wow, that actually makes my eyes hurt." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 17, "Somebody's getting cranky up there." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 36,
            "See those ground enemies?  They’re worth some SERIOUS bombing points." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 11, "Woah! That’s what I’m talkin’about." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 96, "That went well." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 24, "Left, right, left, woah, yeah, go man go!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 26, "Those pilots are mad, I tell you." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 28, "It's a tight squeeze.  Not for the faint hearted." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 29, "Kids, don't try this at home." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 78, "This arena is like a death trap." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 80, "Our challenger has spirit, I'll give ‘em that." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 85, "They were so close, but just couldn't pull it off." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 88, "So, you think they made it?" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 89, "You think they survived that?" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 20, "Those pilots are crazy, man!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 27, "You HAVE to be a good pilot to  try THAT one." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 21, "That’s a pro right there." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 22, "Whoo!  You go, there, lil’ fella!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 23, "Now we’re talkin’ about some FLYING." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 25, "I've never seen anything like this." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 19, "I could do that.  No problem." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 84, "Oh yeah, they’ll be FINE- right." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 77, "Whuh oh!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 79, "The challenger is having some trouble…" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 81, "This match hardly seems fair." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 82, "This territory ain’t no picnic…" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 83, "I don't think they're gonna make it." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 76, "Uh oh, that don’t look too good." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 98, "I'd hate to be that pilot." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 87, "Is that smoke I see?" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 90, "Where can you go in an arena like this?  Nothing is safe." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 91, "Our challenger appears outmatched." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 92, "Well, if they survive, they’ll be doing well." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 93, "This match hardly even seems fair." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 94, "This territory is no picnic…" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 95, "Uh oh.  That can’t be good." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 97, "They were so close, but just couldn't pull it off." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 86, "Out of the frying pan, into the fire." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 42, "Hmmm, that might change the balance a bit." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 41, "I'd buy that for a dollar!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 40, "Our challenger is Packin’ heat!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 58, "With action like that it's gotta be the WDL!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 44, "What a battle!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 45, "What a fight!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 57, "That was some Hardcore WDL Action for ya." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 43, "Looks like this match is over, Kate." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 73, "Wow, they just pulled that one out." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 59, "That was close." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 46, "Now THAT was a close match." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 75, "The challenger is showing promise." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 48, "Alright!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 49, "That's more like it." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 50, "Yeah!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 60, "Congratulations!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 61, "Great work!  " },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 62, "Good Job!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 63, "Success!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 64, "Victory!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 47, "Nice one!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 72, "What a way to go." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 52, "Yeah right…" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 53, "Not even close." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 54, "Better luck next time!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 55, "Oops!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 56, "What a way to go." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 65, "I'm sorry…" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 66, "Aww." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 67, "Too bad." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 68, "Not quite." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 69, "Good try…" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 70, "Almost." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 71, "Well, they tried." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 51, "What a way to go." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 103, "Using a nuke hardly seems fair- I love it!" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 104, "Uh, oh, hope you all brought sun screen." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 101, "Time's running out." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 102, "Someone’s pulling ahead!  It may be over soon, folks!" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 99, "I was beginning to like that pilot." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 100, "If they can make it back to base, this match is over." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 105, "Here are your objectives." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 106, "Here are tips to beating your opponent." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 107, "Keep an eye out for these points." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 108, "Be sure to look for these critical targets." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 109, "Pay close attention to these targets." },
    { { NULL }, 0, 0, eComm_Speaker_Wingman, 117, "Uh, we're getting shot at here." },
    { { NULL }, 0, 0, eComm_Speaker_Wingman, 111, "Where's our escort?" },
    { { NULL }, 0, 0, eComm_Speaker_Wingman, 112, "Our path is blocked." },
    { { NULL }, 0, 0, eComm_Speaker_Wingman, 113, "We need you to clear a path for us, man." },
    { { NULL }, 0, 0, eComm_Speaker_Wingman, 114, "AAAAAAAAGH!" },
    { { NULL }, 0, 0, eComm_Speaker_Wingman, 115, "We're going down!" },
    { { NULL }, 0, 0, eComm_Speaker_Wingman, 116, "Thanks for the cover, man!" },
    { { NULL }, 0, 0, eComm_Speaker_Wingman, 110, "We'll take it from here, thanks." },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 0,
            "Congratulations, you are the new reigning champion!  Here's a special gift from the folks at WDL!" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 1,
            "You have taken your gang to the top of the league!  Be sure to grab this special code for additional "
            "mayhem." },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 2,
            "Yes, you have beaten the crap out of your opponents and reign supreme in the WDL!  So try this on for "
            "size…" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 5, "EB001" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 17, "ET001" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 7, "EF001" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 13, "ER001" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 11, "EO001" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 15, "ES001" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 3, "EA001" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 9, "EM001" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 19, "KJ006V00" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 6, "EB002" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 18, "ET002" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 8, "EF002" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 14, "ER002" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 12, "EO002" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 16, "ES002" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 4, "EA002" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 10, "EM002" },
    { { NULL }, 0, 1, eComm_Speaker_Colour, 20, "MK007V00" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 118,
            "If we're lucky, one of those poor saps will fly right into a lava jet - whoosh" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 119, "Jimmy, that was amazing." },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 120, "It all looks so nice - until the explosions start going off" },
    { { NULL }, 0, 0, eComm_Speaker_Straight, 121, "Uh oh, somebody's armed." },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 122, "IWI01" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 123, "IWI02" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 124, "IWI04" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 125, "IWI05" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 126, "IWI06" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 127, "IWI17" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 128, "IWI18" },
    { { NULL }, 0, 0, eComm_Speaker_Colour, 129, "IWI23" }
};

uint16 gComm_Interjections[18] = { 45, 45, 45, 45, 45, 45, 45, 45, 45, 45, 45, 45, 45, 45, 45, 45, 45, 45 };

// What is said about which event. The members are the priority, the threshold, the factor for an event's weight, what is
// lost with time, the chance in percent to start again from 0, a function that isn't used, the number of phrases and of
// events, the count so far, and three pointers. Until Comm_Init makes pointers of them they are places in the three tables
// below, and NULL is place 0. The names behind the lines are those of gCommDebugReactionNames
static Reaction gCommReactions[] = {
    { 10, 1, 1.0f, 0, 100, NULL, 4, 1, 0, NULL, NULL, NULL },    // HitCashPlane
    { 10, 5, 1.0f, 0, 100, NULL, 10, 1, 0, NULL, (uint16 *) 4, (enumCommEventType *) 1 },    // Bombing
    { 10, 1, 1.0f, 0, 100, NULL, 6, 1, 0, NULL, (uint16 *) 14, (enumCommEventType *) 2 },    // DestroyPlane
    { 10, 1, 1.0f, 0, 100, NULL, 8, 1, 0, NULL, (uint16 *) 20, (enumCommEventType *) 3 },    // DestroyGround
    { 10, 1, 1.0f, 0, 100, NULL, 11, 1, 0, NULL, (uint16 *) 28, (enumCommEventType *) 4 },    // HitGrndTarget
    { 10, 1, 1.0f, 0, 100, NULL, 7, 1, 0, NULL, (uint16 *) 39, (enumCommEventType *) 5 },    // Loop
    { 10, 1, 1.0f, 0, 100, NULL, 16, 1, 0, NULL, (uint16 *) 46, (enumCommEventType *) 6 },    // Damaged
    { 10, 1, 1.0f, 0, 100, NULL, 4, 1, 0, NULL, (uint16 *) 62, (enumCommEventType *) 7 },    // PowerUp
    { 10, 1, 1.0f, 0, 100, NULL, 5, 1, 0, NULL, (uint16 *) 66, (enumCommEventType *) 8 },    // MPWin
    { 10, 1, 1.0f, 0, 100, NULL, 3, 1, 0, NULL, (uint16 *) 71, (enumCommEventType *) 9 },    // CloseWin
    { 10, 1, 1.0f, 0, 100, NULL, 10, 1, 0, NULL, (uint16 *) 74, (enumCommEventType *) 10 },    // Win
    { 10, 1, 1.0f, 0, 100, NULL, 14, 1, 0, NULL, (uint16 *) 84, (enumCommEventType *) 11 },    // Lose
    { 10, 1, 1.0f, 0, 100, NULL, 2, 1, 0, NULL, (uint16 *) 98, (enumCommEventType *) 12 },    // Nuke
    { 10, 1, 1.0f, 0, 100, NULL, 2, 1, 0, NULL, (uint16 *) 100, (enumCommEventType *) 13 },    // Losing
    { 10, 1, 1.0f, 0, 100, NULL, 2, 1, 0, NULL, (uint16 *) 102, (enumCommEventType *) 14 },    // AllFlags
    { 10, 1, 1.0f, 0, 100, NULL, 5, 1, 0, NULL, (uint16 *) 104, (enumCommEventType *) 15 },    // FlyThru
    { 10, 10, 1.0f, 0, 100, NULL, 2, 1, 0, NULL, (uint16 *) 109, (enumCommEventType *) 16 },    // ConvoyHit
    { 10, 550, 1.0f, 0, 100, NULL, 2, 1, 0, NULL, (uint16 *) 111, (enumCommEventType *) 17 },    // ConvoyBlocked
    { 10, 1, 1.0f, 0, 100, NULL, 2, 1, 0, NULL, (uint16 *) 113, (enumCommEventType *) 18 },    // ConvoyDead
    { 10, 1, 1.0f, 0, 100, NULL, 2, 1, 0, NULL, (uint16 *) 115, (enumCommEventType *) 19 },    // ConvoySafe
    { 10, 1, 1.0f, 0, 100, NULL, 3, 1, 0, NULL, (uint16 *) 117, (enumCommEventType *) 20 },    // WinReward
    { 10, 1, 1.0f, 0, 100, NULL, 18, 1, 0, NULL, (uint16 *) 120, (enumCommEventType *) 21 },    // PlayTaunt
    { 10, 1, 1.0f, 0, 100, NULL, 1, 1, 0, NULL, (uint16 *) 138, (enumCommEventType *) 22 },    // NiceLoopCheck
    { 10, 1, 1.0f, 0, 100, NULL, 8, 1, 0, NULL, (uint16 *) 139, (enumCommEventType *) 23 },    // Welcome
    { 10, 1, 1.0f, 0, 100, NULL, 1, 1, 0, NULL, (uint16 *) 147, (enumCommEventType *) 24 }    // Smoking
};

// the phrases of all reactions one after the other, as places in gCommPhrases
static uint16 gCommResponseCodeSpace[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 138, 26, 27, 28,
    29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 137, 43, 44, 45, 46, 47, 48, 49, 50, 51, 53, 54, 55,
    56, 57, 58, 59, 60, 61, 62, 139, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81,
    82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 101, 100, 106, 103, 104, 105, 102, 107,
    108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 124, 118, 120, 125, 122, 121, 123, 119, 126, 133, 127, 129,
    134, 131, 130, 132, 128, 135, 38, 140, 141, 142, 143, 144, 145, 146, 147, 52
};

// guess: how likely each of them is. Nothing reads it
static uint16 gCommResponsePercentSpace[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static enumCommEventType gCommEventTypeSpace[] = {
    enumComm_Event_PlayerHitCashPlane, enumComm_Event_PlayerBombs, enumComm_Event_TankDestroyed,
    enumComm_Event_GrndTargetDestroyed, enumComm_Event_CrashWithGrndTarget, enumComm_Event_Loop,
    enumComm_Event_Damaged, enumComm_Event_GotPowerup, enumComm_Event_MPWinTally, enumComm_Event_CloseWinTally,
    enumComm_Event_WinTally, enumComm_Event_LoseTally, enumComm_Event_NukeDropped, enumComm_Event_PlayerLosing,
    enumComm_Event_HasAllFlags, enumComm_Event_FlyThruCam, enumComm_Event_ConvoyHit, enumComm_Event_ConvoyBlocked,
    enumComm_Event_ConvoyDead, enumComm_Event_ConvoySafe, enumComm_Event_WinReward, enumComm_Event_PlayTaunt,
    enumComm_Event_NiceLoopCheck, enumComm_Event_Welcome, enumComm_Event_Smoking
};

static char gCommDebugReactionNames[25][192] = {
    "HitCashPlane",
    "Bombing",
    "DestroyPlane",
    "DestroyGround",
    "HitGrndTarget",
    "Loop",
    "Damaged",
    "PowerUp",
    "MPWin",
    "CloseWin",
    "Win",
    "Lose",
    "Nuke",
    "Losing",
    "AllFlags",
    "FlyThru",
    "ConvoyHit",
    "ConvoyBlocked",
    "ConvoyDead",
    "ConvoySafe",
    "WinReward",
    "PlayTaunt",
    "NiceLoopCheck",
    "Welcome",
    "Smoking"
};

static int gComm_SampleBlockBaseID = -1;
static bool gComm_Enable = true;
static bool gComm_TrackPhrases = true;
bool gCommGameIsClose = false;
int gCommNumCloseTeams = 0;
static int gComm_ASBSampleCounts[] = { 130 };
uint64 gComm_ASBMemOffset = 0;

/*
================
Comm_Enable

Switches the commentators on or off.
================
*/
void Comm_Enable(bool inEnable)
{
    gComm_Enable = inEnable;
}

/*
================
Comm_Init_Debug

Does nothing in the release.
================
*/
static void Comm_Init_Debug(void)
{
}

/*
================
Comm_Init

Makes pointers of the places in gCommReactions, and starts without any data. Must run only once.
================
*/
void Comm_Init(void)
{
    int i;

    for (i = 0; i < 25; i++) {
        gCommReactions[i].responseProbs = &gCommResponsePercentSpace[(int) gCommReactions[i].responseProbs];

        gCommReactions[i].responseCodes = &gCommResponseCodeSpace[(int) gCommReactions[i].responseCodes];

        gCommReactions[i].eventTypes = &gCommEventTypeSpace[(int) gCommReactions[i].eventTypes];
    }

    gComm_UseSubtitles = false;
    gComm_AudioActive = true;
    gCommDataLevel = 0;
    gComm_MCMem = NULL;
    gComm_FileHandleCount = 0;

    gComm_TrackPhrases = false;

    Comm_Init_Debug();
}

/*
================
Comm_PhraseQueue_Init

Forgets all phrases that wait.
================
*/
static void Comm_PhraseQueue_Init(void)
{
    LobAnchor_Init(&gPhraseQueue.phraseList);
    gPhraseQueue.curPhraseSampleID = -1;
    gPhraseQueue.curPhrase = NULL;
}

/*
================
Comm_EventQueue_Init

Forgets all events, and makes the 32 of them free.
================
*/
static void Comm_EventQueue_Init(void)
{
    int i;    // set but never used

    LobAnchor_Init(&gEventQueue.head);
    LobAnchor_Init(&gEventQueue.free);
    bzero(gEventQueue.events, sizeof(gEventQueue.events));
    i = LobAnchor_AddBuffer(&gEventQueue.free, gEventQueue.events, sizeof(gEventQueue.events), sizeof(Event), NULL, NULL);
}

/*
================
Comm_FileRead_Callback

Called when a block of samples is read: starts with the next one, until all are there. Nothing calls it,
because Comm_LoadASB waits for its file.
================
*/
void Comm_FileRead_Callback(tFILE *pFile, void *pBuffer, int length, bool32 ok)
{
    gCommDataLevel++;
    tFile_Close(pFile);

    if (gCommDataLevel == gCommRequiredDataLevel) {
        if (gCommRequiredDataLevel > 2) {
            gComm_FileHandleCount = 0;
        }

        return;
    }

    gComm_ASBMemOffset += length;
    Comm_LoadASB(gComm_ASBList[gCommDataLevel], gComm_ASBMemOffset, gComm_MemFileStorage);
}

/*
================
Comm_LoadASB

Loads a block of samples in the current language, and gives it to the file system as MEM:inID.ASB. Returns the
place behind it, or 0 when the commentators are off. inMemory isn't used.
================
*/
static uint64 Comm_LoadASB(int inID, uint64 inOffset, char *inMemory)
{
    char munged[128];
    int fileSize = 0;
    bool fileOK = false;    // set but never used
    tFILE *file = NULL;    // set but never used
    void *pAsbFileData;

    if (!gComm_Enable) {
        return 0;
    }

    gLoadManual = true;

    switch (languageNum) {
    case 0:
        sprintf(munged, "assets/audio/comm/%d.ASB", inID);
        break;
    case 1:
        sprintf(munged, "assets/audio/comm/fre/%d.ASB", inID);
        break;
    case 2:
        sprintf(munged, "assets/audio/comm/ger/%d.ASB", inID);
        break;
    case 3:
        sprintf(munged, "assets/audio/comm/ita/%d.ASB", inID);
        break;
    case 4:
        sprintf(munged, "assets/audio/comm/spa/%d.ASB", inID);
        break;
    default:
        sprintf(munged, "assets/audio/comm/%d.ASB", inID);
    }
    fileSize = tFile_GetSizeFromPath(munged);

    pAsbFileData = Loaders_LoadFile(munged, false, NULL);

    sprintf(munged, "%d.ASB", inID);
    if (!tMemFile_SetData(munged, pAsbFileData, fileSize, NULL)) {
        // nothing under this test in the release
    }

    gCommDataLevel++;

    return inOffset + fileSize;
}

/*
================
Comm_LoadSample

Loads one sample out of such a block to the sound memory, in place of the one before.
================
*/
static void Comm_LoadSample(int inID, int inBlockID)
{
    int i;
    char munged[128];
    int sampleList[] = { 0, -1 };

    if (!gComm_Enable) {
        return;
    }

    sprintf(munged, "mem:%d.ASB", inBlockID);
    sampleList[0] = inID;

    if (gComm_SampleBlockBaseID != -1) {
        tAudio_UnloadSampleBlock(gComm_SampleBlockBaseID, 0);
    }

    // the result isn't used, and the table has no number for block 1
    i = tAudio_GetSampleBlockBufferSize(gComm_ASBSampleCounts[inBlockID], 4);

    gComm_SampleBlockBaseID = tAudio_LoadSamples(munged, gComm_SampleBlockHeaderData, 4992, &i, sampleList);
}

/*
================
Comm_LevelInit_BuildASBList

Chooses the block of samples: 0 for the game, 1 for the menus.
================
*/
static void Comm_LevelInit_BuildASBList(void)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int add;    // unused as well

    if (gGameSubState != SUBSTATE_MENUS) {
        gComm_ASBList[0] = 0;
    } else {
        gComm_ASBList[0] = 1;
    }
    gComm_ASBCount = 1;
}

/*
================
Comm_LevelPreLoad

Empties the queues and chooses the block of samples for a level.
================
*/
void Comm_LevelPreLoad(void)
{
    Comm_PhraseQueue_Init();
    Comm_EventQueue_Init();

    Comm_LevelInit_BuildASBList();
    gComm_ASBMemOffset = 0;
    gCommDataLevel = 0;
    gCommRequiredDataLevel = gComm_ASBCount;
}

/*
================
Comm_LevelLoad

Loads this block.
================
*/
void Comm_LevelLoad(void)
{
    Comm_LoadASB(gComm_ASBList[0], 0, NULL);
}

/*
================
Comm_LevelProcess

Forgets what was said in the level before.
================
*/
void Comm_LevelProcess(void)
{
    int i;

    gCurReaction = NULL;
    gCommCurWinner = NULL;
    memset(gComm_AllianceScores, 0, sizeof(gComm_AllianceScores));
    gCommTimeUntilUpdate = 1.0f;

    for (i = 0; i < 148; i++) {
        gCommPhrases[i].serialNumber = 0;
    }
    gComm_NextSerialNumber = 1;

    gPlayedCashComment = false;

    gCommGameIsClose = false;
    gCommNumCloseTeams = 0;
}

/*
================
Comm_LevelShutdown

Gives the sample in the sound memory up.
================
*/
void Comm_LevelShutdown(void)
{
    if (gComm_SampleBlockBaseID != -1) {
        tAudio_UnloadSampleBlock(gComm_SampleBlockBaseID, 0);
    }
    gCommDataLevel = 0;
}

/*
================
Comm_EventValidate_AboutToWin

Tells whether an alliance is close to winning, by the rules of the current game.
================
*/
static bool Comm_EventValidate_AboutToWin(AllianceStruct *inAlliance)
{
    switch (gGame.eGameType) {
    case GAME_TYPE_ACE:
    case GAME_TYPE_DEATHMATCH_FAMILYACE:
        if (gGame.victoryCount - inAlliance->numKills == 1 && gGame.victoryCount > 1) {
            return true;
        }
        break;
    case GAME_TYPE_AIRLORD:
    case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
        if (numAirlordFlags - inAlliance->numFlags == 1 && numAirlordFlags > 2) {
            return true;
        }
        break;
    case GAME_TYPE_BOMBFEST:
        {
            int victoryCount;

            if (inAlliance->playerAllianceFlag) {
                victoryCount = gGame.victoryCount;
            } else {
                victoryCount = gGame.aiVictoryCount;
            }

            if (victoryCount - Game_GetAllianceLevelScore(inAlliance->allianceNum) < 300) {
                return true;
            }
        }
        break;
    case GAME_TYPE_FRENZY:
    case GAME_TYPE_CAMPAIGN_FRENZY:
        {
            int victoryCount;

            if (inAlliance->playerAllianceFlag) {
                victoryCount = gGame.victoryCount;
            } else {
                victoryCount = gGame.aiVictoryCount;
            }

            if (victoryCount - Game_GetAllianceLevelBucks(inAlliance->allianceNum) < 10) {
                return true;
            }
        }
        break;
    case GAME_TYPE_BOMBBALL:
    default:
        break;
    }

    return false;
}

/*
================
Comm_EventValidate_AboutToWinOrLose

Counts the alliances that are close to winning; with two of them the game is a close one. Leaves things as
they are in one of ten calls.
================
*/
static void Comm_EventValidate_AboutToWinOrLose(void)
{
    TeamStruct *team;
    bool checked[5];
    int curTeam;

    if (tRandom_Range(0, 99) < 10) {
        return;
    }
    bzero(checked, sizeof(checked));

    gCommNumCloseTeams = 0;
    for (curTeam = 0; gGame.numTeams > curTeam; curTeam++) {
        team = Team_GetTeam(curTeam);

        if (!checked[team->pAlliance->allianceNum]) {
            checked[team->pAlliance->allianceNum] = true;
            if (Comm_EventValidate_AboutToWin(team->pAlliance)) {
                gCommNumCloseTeams++;
            }
        }
    }

    if (gCommNumCloseTeams > 1) {
        gCommGameIsClose = true;
    } else {
        gCommGameIsClose = false;
    }
}

/*
================
Comm_EventValidate_TeamScore

Always 0.
================
*/
static float Comm_EventValidate_TeamScore(TeamStruct *inTeam)
{
    return 0.0f;
}

/*
================
Comm_EventValidate_AllianceScore

Always 0.
================
*/
static float Comm_EventValidate_AllianceScore(AllianceStruct *inAlliance)
{
    return 0.0f;
}

/*
================
Comm_EventValidate_Winning

Always NULL.
================
*/
static AllianceStruct *Comm_EventValidate_Winning(void)
{
    return NULL;
}

/*
================
Comm_EventValidate_NewLeader

Does nothing in the release.
================
*/
static void Comm_EventValidate_NewLeader(void)
{
}

/*
================
Comm_Event_GetTag

Meant to write an event's name to ioString. Writes nothing and returns 0.
================
*/
static int Comm_Event_GetTag(Event *inEvent, char *ioString, int inBufferLen)
{
    return 0;
}

/*
================
Comm_Event_Update

Tells whether an event still counts, see expiryTime in Comm_EventNotify.
================
*/
static bool Comm_Event_Update(Event *inEvent, float inElapsedTime)
{
    if (inEvent->expiryTime <= gCurNormalizedGameTime) {
        return false;
    }
    return true;
}

/*
================
Comm_EventQueue_GetTag

Writes the names of all events that wait to ioString.
================
*/
void Comm_EventQueue_GetTag(char *ioString, int inBufferLen)
{
    LobIter eventItr;
    Event *event;
    char *s = ioString;
    int len, lenLeft = inBufferLen;

    *ioString = '\0';

    for (event = (Event *) LobIter_Init(&eventItr, &gEventQueue.head); event;
            event = (Event *) LobIter_IncThenGet(&eventItr)) {
        len = Comm_Event_GetTag(event, s, lenLeft);
        lenLeft -= len;
        s += len;
    }
}

/*
================
Comm_EventQueue_Length

Returns how many events wait.
================
*/
static int Comm_EventQueue_Length(void)
{
    LobIter eventItr;
    Event *event;
    int len = 0;

    for (event = (Event *) LobIter_Init(&eventItr, &gEventQueue.head); event;
            event = (Event *) LobIter_IncThenGet(&eventItr)) {
        len++;
    }
    return len;
}

/*
================
Comm_EventQueue_Display

Gets the names of the events when their number has changed. The release doesn't show them.
================
*/
static void Comm_EventQueue_Display(void)
{
    static int oldEvents = 0;
    int events;
    char buffer[128];

    events = Comm_EventQueue_Length();
    if (oldEvents != events) {
        Comm_EventQueue_GetTag(buffer, 64);

        oldEvents = events;
    }
}

/*
================
Comm_EventQueue_CompareEvent_Callback

Compares two events by their priority for LobAnchor_InsertSorted.
================
*/
static int Comm_EventQueue_CompareEvent_Callback(Lob *pLobA, Lob *pLobB)
{
    Event *eventA;
    Event *eventB;

    eventA = (Event *) pLobA;
    eventB = (Event *) pLobB;

    if (eventA->priority < eventB->priority) {
        return -1;
    }
    if (0) {    // guess: a comparison with an unsigned number that can't be true. So 1 is never returned
        return 1;
    }

    return 0;
}

/*
================
Comm_EventQueue_Add

Puts an event into the queue, sorted by priority.
================
*/
static void Comm_EventQueue_Add(Event *inEvent)
{
    LobAnchor_InsertSorted(&gEventQueue.head, (Lob *) inEvent, Comm_EventQueue_CompareEvent_Callback);
}

/*
================
Comm_EventQueue_Get

Takes the first event out of the queue. Returns NULL when there is none.
================
*/
static Event *Comm_EventQueue_Get(void)
{
    Event *event = (Event *) LobAnchor_RemoveOneAtHead(&gEventQueue.head);

    return event;
}

/*
================
Comm_EventQueue_GetSlot

Returns a free event, or NULL when all are in use.
================
*/
static Event *Comm_EventQueue_GetSlot(void)
{
    Event *emptyEvent;

    emptyEvent = (Event *) LobAnchor_RemoveOneAtHead(&gEventQueue.free);

    return emptyEvent;
}

/*
================
Comm_EventNotify_TankDestroyed

Reads the further arguments of an event about a tank. Nothing calls it.
================
*/
static void Comm_EventNotify_TankDestroyed(Event *ioEvent, va_list inArgs)
{
    ioEvent->alt.tankDestroyed.role = va_arg(inArgs, uint16);

    ioEvent->alt.tankDestroyed.focalTank = va_arg(inArgs, TankStruct *);
}

/*
================
Comm_EventNotify_KillMade

Reads the further argument of an event about a kill. Nothing calls it.
================
*/
static void Comm_EventNotify_KillMade(Event *ioEvent, va_list inArgs)
{
    ioEvent->alt.killMade.focalTank = va_arg(inArgs, TankStruct *);
}

/*
================
Comm_EventNotify_PlayTaunt

Reads the further arguments of enumComm_Event_PlayTaunt: which of the two groups of taunts, and which gang.
================
*/
static void Comm_EventNotify_PlayTaunt(Event *ioEvent, va_list inArgs)
{
    ioEvent->alt.playTaunt.whichGroup = va_arg(inArgs, uint16);
    ioEvent->alt.playTaunt.whichGang = va_arg(inArgs, uint16);
}

/*
================
Comm_EventNotify_PlayerBombs

Reads the further argument of enumComm_Event_PlayerBombs: the distance.
================
*/
static void Comm_EventNotify_PlayerBombs(Event *ioEvent, va_list inArgs)
{
    ioEvent->alt.playerBombs.distance = va_arg(inArgs, int);
}

/*
================
Comm_EventNotify_LoopTeam

Reads the further argument of enumComm_Event_NiceLoopCheck: the team.
================
*/
static void Comm_EventNotify_LoopTeam(Event *ioEvent, va_list inArgs)
{
    ioEvent->alt.loopTeam.teamNum = va_arg(inArgs, int);
}

/*
================
Comm_EventNotify_EndLoopInfo

Reads the further arguments of enumComm_Event_Loop: the team, and whether the looping ended well.
================
*/
static void Comm_EventNotify_EndLoopInfo(Event *ioEvent, va_list inArgs)
{
    ioEvent->alt.endLoopInfo.teamNum = va_arg(inArgs, int);
    ioEvent->alt.endLoopInfo.loopEndedWell = va_arg(inArgs, int);
}

/*
================
Comm_FlushQueues

Forgets all phrases and events that wait.
================
*/
void Comm_FlushQueues(void)
{
    Comm_PhraseQueue_Init();
    Comm_EventQueue_Init();
}

/*
================
Comm_EventNotify

Reports an event to the commentators. inProbability is the chance in percent that they take note, inWeight how
much it counts for a reaction. Some types have further arguments, see the functions above. A win in a close
game becomes an enumComm_Event_CloseWinTally.
================
*/
void Comm_EventNotify(uint32 inPriority, int32 inWeight, uint32 inProbability, enumCommEventType inEventType, ...)
{
    va_list args;
    Event *newEvent;

    if (tRandom_Range(0, 99) > inProbability) {
        return;
    }
    if (inEventType == enumComm_Event_WinTally || inEventType == enumComm_Event_MPWinTally) {
        if (gCommGameIsClose) {
            Comm_EventNotify(10, 1, 100, enumComm_Event_CloseWinTally);
            return;
        }
    }

    va_start(args, inEventType);
    newEvent = Comm_EventQueue_GetSlot();
    if (!newEvent) {
        return;
    }

    newEvent->type = inEventType;
    newEvent->weight = inWeight;
    newEvent->prob = inProbability;
    newEvent->priority = inPriority;
    newEvent->expiryTime = gCurNormalizedGameTime + 360.0f;    // 6 seconds

    switch (inEventType) {
    case enumComm_Event_PlayTaunt:
        Comm_EventNotify_PlayTaunt(newEvent, args);
        break;
    case enumComm_Event_PlayerBombs:
        Comm_EventNotify_PlayerBombs(newEvent, args);
        break;
    case enumComm_Event_NiceLoopCheck:
        Comm_EventNotify_LoopTeam(newEvent, args);
        break;
    case enumComm_Event_Loop:
        Comm_EventNotify_EndLoopInfo(newEvent, args);
        break;
    default:
        break;
    }

    Comm_EventQueue_Add(newEvent);
}

/*
================
Comm_Phrase_Play

Puts a phrase into the queue.
================
*/
static void Comm_Phrase_Play(Phrase *inPhrase)
{
    LobAnchor_InsertAtTail(&gPhraseQueue.phraseList, (Lob *) inPhrase);

    inPhrase->serialNumber = gComm_NextSerialNumber;
    gComm_NextSerialNumber++;
}

/*
================
Comm_Phrase_ConfigureSample

Sets the volume for a phrase, which depends on the speaker, and its pitch.
================
*/
static void Comm_Phrase_ConfigureSample(Phrase *inPhrase, Reaction *inReaction,
        tAudio_PlaySampleArgsStruct *ioSampleArgs)
{
    int16 volume;

    bzero(ioSampleArgs, sizeof(*ioSampleArgs));

    if (gComm_AudioActive) {
        volume = gXaVolume * 2.53;
    } else {
        volume = -0x3FFF;
    }
    switch (inPhrase->speaker) {
    case eComm_Speaker_Straight:
        ioSampleArgs->leftVolume = ioSampleArgs->rightVolume = volume * 0.9;
        break;
    case eComm_Speaker_Colour:
        ioSampleArgs->rightVolume = ioSampleArgs->leftVolume = volume;
        break;
    case eComm_Speaker_Wingman:
        ioSampleArgs->rightVolume = ioSampleArgs->leftVolume = volume * 0.7;
        break;
    default:
        break;
    }
    ioSampleArgs->pitch = 0x1000;
    ioSampleArgs->coreRequest = 0;
    ioSampleArgs->priority = 127;
}

/*
================
Comm_Phrase_Update

When nothing is being said, plays the next phrase of the queue. When there is none, the reaction is over.
================
*/
static void Comm_Phrase_Update(void)
{
    bool phrasePlaying = false;
    tAudio_PlaySampleArgsStruct sampleArgs;
    int audioStatus = 0;    // set but never used

    if (!gComm_Enable) {
        return;
    }

    phrasePlaying = tAudio_IsIdValid(gPhraseQueue.curPhraseSampleID);

    if (!phrasePlaying) {
        gPhraseQueue.curPhraseSampleID = -1;
        gPhraseQueue.curPhrase = (Phrase *) LobAnchor_RemoveOneAtHead(&gPhraseQueue.phraseList);
        if (gPhraseQueue.curPhrase) {
            Comm_Phrase_ConfigureSample(gPhraseQueue.curPhrase, gCurReaction, &sampleArgs);

            Comm_LoadSample(gPhraseQueue.curPhrase->audioSampleID, gPhraseQueue.curPhrase->sampleBlockIndex);

            if (gComm_SampleBlockBaseID == -1) {
                gCurReaction = NULL;
            } else {
                gPhraseQueue.curPhraseSampleID = tAudio_PlaySample(gComm_SampleBlockBaseID,
                        gPhraseQueue.curPhrase->audioSampleID, &sampleArgs);

                if (gPhraseQueue.curPhraseSampleID == -1) {
                    gPhraseQueue.curPhraseSampleID = tAudio_PlaySample(gComm_SampleBlockBaseID,
                            gPhraseQueue.curPhrase->audioSampleID, &sampleArgs);
                }
            }

            return;
        }

        gCurReaction = NULL;
    }
}

/*
================
Comm_Phrase_Interrupt

Breaks the current phrase off with an interjection.
================
*/
static void Comm_Phrase_Interrupt(void)
{
    uint16 rnd;
    Phrase *interject;
    int count = 0;

    do {
        count++;
        if (count == 100) {
            tAudio_KillSample(gPhraseQueue.curPhraseSampleID);
            return;
        }

        rnd = tRandom_Range(0, 17);

        interject = &gCommPhrases[gComm_Interjections[rnd]];
    } while (!Comm_Reaction_Trigger_ValidPhrase(interject, NULL));

    tAudio_KillSample(gPhraseQueue.curPhraseSampleID);
    Comm_Phrase_Play(interject);
}

/*
================
Comm_Reaction_Trigger

Says one of a reaction's phrases, picked at random among those that are allowed. Looping is only worth a word
when it ended well and brought at least 7 powerups. A taunt breaks the current phrase off, another reaction
only one with a lower priority.
================
*/
static void Comm_Reaction_Trigger(Reaction *ioReaction, Event *inEvent)
{
    uint32 rnd;
    Phrase *check;
    Phrase *validChoices[52];
    int i;
    int numValidChoices;

    numValidChoices = 0;
    for (i = 0; ioReaction->numResponses > i; i++) {
        check = &gCommPhrases[ioReaction->responseCodes[i]];

        if (Comm_Reaction_Trigger_ValidPhrase(check, inEvent)) {
            validChoices[numValidChoices] = check;
            numValidChoices++;
        }
    }

    if (inEvent->type == enumComm_Event_Loop) {
        if (gCurLoopingTeam == inEvent->alt.endLoopInfo.teamNum) {
            if (!inEvent->alt.endLoopInfo.loopEndedWell || gCurLoopPowerUpCount < 7) {
                numValidChoices = 0;
            }

            gCurLoopingTeam = -1;
            gCurLoopPowerUpCount = 0;
        } else {
            numValidChoices = 0;
        }
    }

    if (numValidChoices == 0) {
        return;
    }

    if (gCurReaction) {
        if (inEvent->type == enumComm_Event_PlayTaunt) {
            tAudio_KillSample(gPhraseQueue.curPhraseSampleID);
        } else {
            if (gCurReaction->priority >= ioReaction->priority) {
                return;
            } else {
                Comm_Phrase_Interrupt();
            }
        }
    }

    rnd = tRandom_Range(0, numValidChoices - 1);

    gCurReaction = ioReaction;
    Comm_Phrase_Play(validChoices[rnd]);
}

/*
================
Comm_Reaction_Reset

Lets a reaction start again from 0, by the chance in its resetProb.
================
*/
static void Comm_Reaction_Reset(Reaction *ioReaction)
{
    if (tRandom_Range(0, 99) <= ioReaction->resetProb) {
        ioReaction->excitation = 0;
    }
}

/*
================
Comm_Reaction_ApplyEvent

Offers an event to a reaction, and triggers it when enough has happened. Returns whether the reaction is for
this type of event.
================
*/
static bool Comm_Reaction_ApplyEvent(Event *inEvent, Reaction *ioReaction)
{
    int i;
    bool eventMatched = false;

    for (i = 0; ioReaction->numEventTypes > i; i++) {
        if (ioReaction->eventTypes[i] == inEvent->type) {
            if (ioReaction->matchCallback) {
                eventMatched = ioReaction->matchCallback(inEvent, ioReaction);
            } else {
                eventMatched = true;
            }
            if (eventMatched) {
                ioReaction->excitation += (uint32) (inEvent->weight * ioReaction->multiplier);
                if (ioReaction->excitation >= ioReaction->triggerThreshold) {
                    Comm_Reaction_Trigger(ioReaction, inEvent);
                    Comm_Reaction_Reset(ioReaction);
                }
            }
        }
    }

    return eventMatched;
}

/*
================
Comm_Reaction_GetTag

Meant to write a reaction's name to ioString. Writes nothing and returns 0.
================
*/
static int Comm_Reaction_GetTag(Reaction *inReaction, char *ioString, int inBufferLen)
{
    return 0;
}

/*
================
Comm_Reaction_GetAllTags

Writes the names of all reactions to ioString.
================
*/
void Comm_Reaction_GetAllTags(char *ioString, int inBufferLen)
{
    int i, len, lenLeft = inBufferLen;
    char *s = ioString;

    *ioString = '\0';
    for (i = 0; i < 25; i++) {
        len = Comm_Reaction_GetTag(&gCommReactions[i], s, lenLeft);
        lenLeft -= len;
        s += len;
    }
}

/*
================
Comm_Reaction_Update

Lets a reaction forget with time. All of them have 0 for that, so nothing changes.
================
*/
static void Comm_Reaction_Update(Reaction *ioReaction, float inElapsedTime)
{
    ioReaction->excitation -= (int32) (ioReaction->decayPerTick * inElapsedTime);
    if (ioReaction->excitation < 0) {
        ioReaction->excitation = 0;
    }
}

/*
================
Comm_Display_Subtitle

Shows the text of a phrase and the name of its reaction.
================
*/
static void Comm_Display_Subtitle(Phrase *inPhrase)
{
    tViewport *saveViewport;    // unused in the original as well: the debug info and the stack frame have it
    const tMatrix44FAlign128 *saveCameraMatrix;    // unused as well
    char buffer[192];
    Rgba col;

    col.red = 100;
    col.green = 150;
    col.blue = 100;

    col.alpha = 255;

    sprintf(buffer, "%s {%s}\n", inPhrase->subtitle,
            gCommDebugReactionNames[gCurReaction - gCommReactions]);

    Text_DisplayStringJustify(buffer, 0, 20, 20, 1.1 * 0x1000, 1.1 * 0x1000, 400, 0, -1, &col);
}

/*
================
Comm_Display

Shows the current phrase, if gComm_UseSubtitles is set.
================
*/
void Comm_Display(void)
{
    if (!gComm_Enable) {
        return;
    }

    if (gCommDataLevel < gCommRequiredDataLevel) {
        return;
    }
    if (gComm_UseSubtitles) {
        if (gCurReaction) {
            if (gPhraseQueue.curPhrase) {
                Comm_Display_Subtitle(gPhraseQueue.curPhrase);
            }
        }
    }
}

/*
================
Comm_Update

Called for each frame: goes on with the phrases, and offers the next event to all reactions.
================
*/
void Comm_Update(void)
{
    Event *event;
    bool eventMatched;
    bool eventDies;
    int i;
    float elapsedTime;

    if (!gComm_Enable) {
        return;
    }

    if (gCommDataLevel < gCommRequiredDataLevel) {
        return;
    }
    Comm_Phrase_Update();

    gCommTimeUntilUpdate -= gGameTimeNormalizationFactor / 4096.0f;
    if (gCommTimeUntilUpdate <= 0.0f) {
        gCommTimeUntilUpdate = 1.0f;
    }

    elapsedTime = gGameTimeNormalizationFactor / 4096.0f;

    eventDies = false;
    event = Comm_EventQueue_Get();
    if (event) {
        if (Comm_Event_Update(event, elapsedTime)) {
            eventMatched = false;
            for (i = 0; i < 25; i++) {
                if (Comm_Reaction_ApplyEvent(event, &gCommReactions[i])) {
                    eventMatched = true;
                }
            }
            if (!eventMatched) {
                Comm_EventQueue_Add(event);
            } else {
                eventDies = true;
            }
        } else {
            eventDies = true;
        }
        if (eventDies) {
            LobAnchor_InsertAtHead(&gEventQueue.free, (Lob *) event);
        }
    } else {
        // nothing under this test in the release
    }

    for (i = 0; i < 25; i++) {
        Comm_Reaction_Update(&gCommReactions[i], elapsedTime);
    }

    Comm_EventValidate_NewLeader();
    Comm_EventValidate_AboutToWinOrLose();
}

/*
================
Comm_KillCurrentPhrase

Breaks the current phrase off.
================
*/
void Comm_KillCurrentPhrase(void)
{
    tAudio_KillSample(gPhraseQueue.curPhraseSampleID);
}

/*
================
Comm_MC_Intro_Done

Tells whether the announcer has finished. The release has none, so this is always true.
================
*/
bool Comm_MC_Intro_Done(void)
{
    if (!gComm_Enable) {
        return true;
    }

    return !tAudio_IsIdValid(gCommMCCountdownSample) || !gCommMCCountdownSample;
}

/*
================
Comm_MC_ChooseSampleBlock

Always 0.
================
*/
static int Comm_MC_ChooseSampleBlock(enumCommMCType inStage, TankStruct *inTank)
{
    return 0;
}

/*
================
Comm_MC_ChooseSample

Always 0.
================
*/
static int Comm_MC_ChooseSample(enumCommMCType inStage, TankStruct *inTank)
{
    return 0;
}

/*
================
Comm_MC_Intro

Does nothing in the release.
================
*/
void Comm_MC_Intro(enumCommMCType inStage, TankStruct *inTank)
{
}

/*
================
Comm_GetPhraseList

Returns the table of all phrases.
================
*/
Phrase *Comm_GetPhraseList(void)
{
    return gCommPhrases;
}

uint32 gComm_NextSerialNumber;

int gComm_GenericASBIndex;

bool gComm_UseSubtitles;
