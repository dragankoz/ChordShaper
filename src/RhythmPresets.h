// The ready-made rhythms and arps, by genre. No JUCE. The names match theory::genres(), in the same order.
// They are general knowledge of each style, not copied from tracks. In a row of steps, x starts a note, - keeps it going and
// . is silence. The chord row comes first, then the bass, then how loud each step is, from 1 to 9 (empty for all the same).
// 12 steps in a bar are triplets. Two bars are written as one long row. Tweak them or add your own.
#pragma once
#include "Rhythm.h"

namespace theory
{
enum Beat { fourBeat, halfBeat, brokenBeat };       // the practice drums: a kick on every beat, half time, or two-step
struct RhythmPreset { const char *name, *chord, *bass, *loud; int steps, swing, gate; bool arp = false; int direction = arpUp, octaves = 1; };
struct RhythmGenre { const char* name; Beat beat; std::vector<RhythmPreset> chords, arps; };

inline const std::vector<RhythmGenre>& rhythmGenres()
{
    static const std::vector<RhythmGenre> g {
        { "Any genre", fourBeat, {
            { "Four on the floor", "xxxx", "x---", "8787", 4, 0, 70 },
            { "Syncopated", "x-.x-.x-..x-.x-.", "x---------x-----", "8558558555755755", 16, 0, 90 },
            { "Offbeats", ".x.x.x.x", "x-x-x-x-", "", 8, 0, 80 },
            { "Charleston", "x--x----", "x-------", "85575555", 8, 0, 90 },
            { "Tied across", "x-xx--xx--x-x---", "x-------x-------", "8576557655756555", 16, 0, 90 },
            { "Steady eighths", "xxxxxxxx", "x-------", "86756675", 8, 0, 70 },
            { "Tresillo", "x--x--x-x--x--x-", "x-------x-------", "8557557585575575", 16, 0, 80 },
            { "Two and four", ".x.x", "x---", "", 4, 0, 60 },
            { "Half notes", "xx", "xx", "", 2, 0, 95 },
            { "Call and gap", "x-x-..x-........x-x-..x-..x-x-..", "x---------------x---------------", "", 16, 0, 80 } }, {
            { "Simple up", "xxxxxxxx", "x-------", "", 8, 0, 80, true, arpUp, 1 },
            { "Simple down", "xxxxxxxx", "x-------", "", 8, 0, 80, true, arpDown, 1 },
            { "Up and down", "xxxxxxxxxxxxxxxx", "x---------------", "", 16, 0, 80, true, arpUpDown, 1 },
            { "Two-octave climb", "xxxxxxxxxxxxxxxx", "x---------------", "", 16, 0, 80, true, arpUp, 2 },
            { "Broken up", "x.xx.xx.x.xx.xx.", "x---------------", "", 16, 0, 80, true, arpUpDown, 1 },
            { "Tied steps", "x-xx-xx-x-xx-xx-", "x---------------", "", 16, 0, 95, true, arpUp, 2 },
            { "Scattered", "xxxxxxxxxxxxxxxx", "x---------------", "", 16, 0, 80, true, arpRandom, 2 },
            { "Dotted steps", "x--x--x--x--x---", "x---------------", "", 16, 0, 85, true, arpUpDown, 1 },
            { "Slow steps", "xxxx", "x---", "", 4, 0, 95, true, arpUp, 1 } } },
        { "Progressive house", fourBeat, {
            { "Gated pad", "xx.xxx.xxx.xxx.x", "x---------------", "8657656765676567", 16, 0, 85 },
            { "Anthem pulse", "x-.x-.x-.x-.x-x-", "x-.x-.x-.x-.x-x-", "9557557557557565", 16, 0, 90 },
            { "Offbeat pluck", "..x...x...x...x.", "x---x---x---x---", "", 16, 0, 90 },
            { "Dotted stabs", "x..x..x..x..x.x.", "x-------x-------", "9556556556556565", 16, 0, 75 },
            { "Driving eighths", "x.x.x.x.x.x.x.x.", "x-x-x-x-x-x-x-x-", "6595659565956595", 16, 0, 75 },
            { "Long lift", "x-----------x---x-----x-----x-x-", "x---------------x---------------", "55555555555566666666667777778899", 16, 0, 90 },
            { "Deep pulse", "x---..x---..x-..", "..x-..x-..x-..x-", "7555556555556555", 16, 0, 85 },
            { "Night drive", "x--x....x--x..x.", "..xx..xx..xx..xx", "8556555575565565", 16, 0, 70 },
            { "Slow breath", "x-------------..x---------x---..", "x---------------x---------------", "65555555555555557555555555655555", 16, 0, 95 },
            { "Late echo", "x.....x...x.....x.....x...x..x..", "..x-..x-..x-..x-..x-..x-..x-..x-", "95555575556555559555557555655655", 16, 0, 60 },
            { "Three over four", "x--x--x--x--x--x--x--x--x--x--x-", "x---------------x---------------", "85565575565575585565575565575565", 16, 0, 80 },
            { "Rolling chop", "x.xx.xx.x.xx.xx.", "..xx..xx..xx..xx", "8567565675675657", 16, 0, 55 },
            { "Hold then stab", "x---------x..x..", "..x-..x-..x-..x-", "7555555555855755", 16, 0, 90 },
            { "Ghost stabs", "x..x.x..x..x.x.x", "x---------------", "9554535585545354", 16, 0, 50 } }, {
            { "Rolling sixteenths", "xxxxxxxxxxxxxxxx", "x---------------", "8565756585657565", 16, 0, 80, true, arpUpDown, 2 },
            { "Dotted climb", "x--x--x--x--x-x-", "x---------------", "", 16, 0, 85, true, arpUp, 2 },
            { "Rolling fall", "xxxxxxxxxxxxxxxx", "x---------------", "8565756585657565", 16, 0, 80, true, arpDown, 2 },
            { "Syncopated roll", "x.xx.xx.xx.xx.xx", "x---------------", "", 16, 0, 80, true, arpUpDown, 2 },
            { "Outside in", "x.x.x.x.x.x.x.x.", "x---------------", "", 16, 0, 80, true, arpOutsideIn, 2 },
            { "Slow rise", "xxxxxxxx", "x-------", "", 8, 0, 95, true, arpUp, 2 },
            { "Long climb", "x-x-x-x-x-x-x-x-x-x-x-x-x-x-x-x-", "x---------------x---------------", "44445555555566666666777777778899", 16, 0, 80, true, arpUp, 3 },
            { "Hypnotic three", "x--x--x--x--x--x--x--x--x--x--x-", "..x-..x-..x-..x-..x-..x-..x-..x-", "85565575565575585565575565575565", 16, 0, 70, true, arpUpDown, 1 },
            { "Deep sequence", "x.xx..x.x.xx..x.", "..xx..xx..xx..xx", "8567556585675565", 16, 0, 60, true, arpUp, 1 },
            { "Drifting bells", "x.....x...x.....x..x......x.....", "x---------------x---------------", "85555565557555557556555555655555", 16, 0, 95, true, arpRandom, 2 },
            { "Late night pluck", "..x..x..x.x..x..", "..x-..x-..x-..x-", "5585575585755755", 16, 0, 65, true, arpDownUp, 2 },
            { "Sixteenth drift", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "x---------------x---------------", "54545454565656566767676787878787", 16, 0, 70, true, arpUpDown, 3 },
            { "Held and rolling", "x---xxxxx---xxxx", "x---------------", "8555565675555656", 16, 0, 85, true, arpUp, 2 },
            { "Two-bar answer", "x.x.xx.x.x.x....x.x.xx.x.xx.x.x.", "x---------------x---------------", "", 16, 0, 65, true, arpUpDown, 2 } } },
        { "EDM progressive", fourBeat, {
            { "Big room chords", "x--x--x-..x-x-x-", "x--x--x-..x-x-x-", "9558558555857585", 16, 0, 90 },
            { "Festival eighths", "x-x-x-x-x-x-x-x-", "x-x-x-x-x-x-x-x-", "9575857595758575", 16, 0, 85 },
            { "Lead rhythm", "x--x--x--x--x-x-", "x---------------", "9558558558558575", 16, 0, 85 },
            { "Pluck verse", "x.x..x.x..x.x.x.", "x-------x-------", "8565575565657565", 16, 0, 60 },
            { "Pumped pad", ".x--.x--.x--.x--", "x---x---x---x---", "", 16, 0, 95 },
            { "Push the bar", "x---x--x---x--x-", "x---x--x---x--x-", "9555855855585585", 16, 0, 90 },
            { "Drop build", "x---x---x---x---x-x-x-x-xxxxxxxx", "", "44444444555555556666777788888999", 16, 0, 70 } }, {
            { "Main stage up", "xxxxxxxxxxxxxxxx", "x---------------", "8565756585657565", 16, 0, 75, true, arpUp, 2 },
            { "Pluck lead", "x..x..x..x..x.x.", "x---------------", "", 16, 0, 70, true, arpUpDown, 2 },
            { "Bright fall", "x-x-x-x-x-x-x-x-", "x---------------", "", 16, 0, 80, true, arpDown, 2 },
            { "Skipping lead", "x.xx.x.xx.xx.x.x", "x---------------", "", 16, 0, 70, true, arpUp, 2 },
            { "Rising sixteenths", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "x---------------x---------------", "44444444555555556666666677778899", 16, 0, 75, true, arpUp, 3 },
            { "Bounce", "x.x.xx.xx.x.xx.x", "x---------------", "", 16, 0, 65, true, arpDownUp, 1 } } },
        { "Tech house", fourBeat, {
            { "Offbeat stab", "..x...x...x...x.", "x---------------", "", 16, 20, 60 },
            { "Rolling stab", "x..x..x...x..x..", "..x-..x-..x-..x-", "9557556555755655", 16, 25, 55 },
            { "Skippy stab", "...x..x....x..x.", "x.....x...x.....", "7776777777767779", 16, 35, 50 },
            { "Bass answers", "x.....x.........", "..xx...x..xx..x.", "", 16, 25, 70 },
            { "Two-bar call", "x..x......x.........x..x........", "..x...x...x...x...x...x...x..xx.", "95575555557555555555855755555555", 16, 25, 55 },
            { "Late push", "......x-......x-", "x..x....x..x....", "", 16, 20, 70 },
            { "One hit", "...x............", "..x..xx...x..xx.", "", 16, 25, 45 },
            { "Double tap", "..xx......xx....", "x..x..x.x..x..x.", "5586555555865555", 16, 25, 45 },
            { "Rave chop", "x.xx..x.x..x..x.", "..x-..x-..x-..x-", "9568557585585575", 16, 20, 45 },
            { "End of the bar", "............x.xx", "x.x...x.x.x.....", "5555555555558567", 16, 25, 50 },
            { "Off the grid", ".x....x..x....x.", "x...x...x...x..x", "5755557557555575", 16, 30, 45 },
            { "Held stab", "..x-----..x..x..", "..xx..xx..xx..xx", "5585555555855755", 16, 20, 85 },
            { "Ghosted", "x..x.x..x..x.x..", "x.....x.x.....x.", "9553535595535355", 16, 30, 40 },
            { "Long wait", "x..x..x.........................", "..x..xx...x..xx...x..xx...x.xxx.", "95575575555555555555555555555555", 16, 25, 50 } }, {
            { "Skippy up", "x..x..x...x.x...", "x---------------", "", 16, 25, 50, true, arpUp, 1 },
            { "Offbeat down", "..x...x...x...x.", "x---------------", "", 16, 20, 60, true, arpDown, 1 },
            { "Bouncing", "x.xx..x.x.xx..x.", "x---------------", "", 16, 30, 50, true, arpUpDown, 1 },
            { "Short bursts", "xxx.....xxx...x.", "x---------------", "", 16, 20, 45, true, arpUp, 2 },
            { "Two-note swap", "x.x.x.x.x.x.x.x.", "x---------------", "", 16, 20, 50, true, arpOutsideIn, 1 },
            { "Random groove", "x..x.xx...xx.x..", "x---------------", "", 16, 30, 50, true, arpRandom, 1 },
            { "Late climb", "........x.xx.xxx", "x---------------", "", 16, 20, 60, true, arpUp, 2 },
            { "Acid line", "xx.xx.xxx.xx.xx.", "x---x---x---x---", "8659578568695786", 16, 15, 55, true, arpRandom, 2 },
            { "Percussive", ".xx..xx..xx..xx.", "..x-..x-..x-..x-", "5865586558655865", 16, 25, 40, true, arpDownUp, 1 },
            { "Answer back", "x..x..x.........x..x..x..xx.x.x.", "x---------------x---------------", "", 16, 25, 50, true, arpUpDown, 2 },
            { "Three-step", "x..x..x..x..x..x", "..x-..x-..x-..x-", "9557557557557557", 16, 20, 45, true, arpDown, 1 },
            { "Warehouse", "xxxxxxxxxxxxxxxx", "x---------------", "9464546494645464", 16, 15, 40, true, arpOutsideIn, 2 } } },
        { "Dubstep", halfBeat, {
            { "Half-time hit", "x-----......x-..", "x-------x-----..", "9555555555556555", 16, 0, 90 },
            { "Triplet chops", "x.xx.x..x.xx", "x-----x-----", "957757557577", 12, 0, 65 },
            { "Dub skank", "....x.......x...", "x--x--x---......", "", 16, 15, 60 },
            { "Drop gaps", "x--x--....x-x-..x--x--......xxxx", "x--x--....x-x-..x--x--......x---", "95575555556565559557555555556789", 16, 0, 80 },
            { "Build-up", "x...x...x...x...x.x.x.x.xxxxxxxx", "", "44444444555555556666666677778899", 16, 0, 65 },
            { "Long swell", "x-----------------------x---x---", "x---------------x---------------", "55555555555555555555555577778888", 16, 0, 90 },
            { "Offbeat skank", "..x...x...x...x.", "x--x------x-....", "5585557555855575", 16, 15, 45 },
            { "Triplet drop", "x--x-x---x-x", "x--x-x---x-x", "955757555757", 12, 0, 75 },
            { "Snare answer", "x-..........x.x.", "x-----x-......x-", "9555555555557565", 16, 0, 75 },
            { "Deep and slow", "x---------------......x---------", "x-----x---......x-----x---......", "85555555555555555555556555555555", 16, 0, 90 },
            { "Tearout stutter", "x-x-xxx-....x-x-", "x-x-xxx-....x-x-", "9575678555558575", 16, 0, 60 },
            { "Echo stab", "x..x..x.........", "x-------......x-", "9557555555555555", 16, 10, 55 },
            { "Triplet roll", "x.xxxxx.xx.xx.xxxxx.x...", "x-----x-----x-----x-----", "957677957756957677957555", 12, 0, 60 },
            { "One big drop", "x-------....x---x-----x-....xxxx", "x-------....x---x-----x-....x---", "95555555555575559555557555556789", 16, 0, 85 } }, {
            { "Triplet up", "xxxxxxxxxxxx", "x-----------", "", 12, 0, 80, true, arpUp, 2 },
            { "Triplet fall", "xxxxxxxxxxxx", "x-----------", "", 12, 0, 80, true, arpDown, 2 },
            { "Half-time climb", "x---x---x-x-x-x-", "x---------------", "", 16, 0, 90, true, arpUp, 2 },
            { "Stutter", "xxxx....xxxx..xx", "x---------------", "", 16, 0, 60, true, arpUpDown, 2 },
            { "Wide jumps", "x..x..x.x..x..x.", "x---------------", "", 16, 0, 80, true, arpOutsideIn, 3 },
            { "Glitch", "xx.xxxx..xx.xxxx", "x---------------", "", 16, 0, 50, true, arpRandom, 3 },
            { "Arp build", "x.x.x.x.x.x.x.x.xxxxxxxxxxxxxxxx", "x---------------x---------------", "44444444555555556666666677778899", 16, 0, 80, true, arpUp, 3 },
            { "Triplet gallop", "x.xx.xx.xx.x", "x-----------", "958858857857", 12, 0, 65, true, arpUpDown, 2 },
            { "Dark steps", "x-----x---x-....", "x---------------", "8555557555655555", 16, 0, 85, true, arpDown, 1 },
            { "Skipping triplets", "xx.xx.xx.xxx", "x-----------", "", 12, 0, 60, true, arpDownUp, 2 },
            { "Computer talk", "x.xxx.x...xx.x.x", "x---------------", "8567856555785657", 16, 0, 45, true, arpRandom, 2 },
            { "Snare gap", "xxxxxx......xxxx", "x---------------", "8565755555556789", 16, 0, 65, true, arpUp, 2 } } },
        { "Melodic dubstep", halfBeat, {
            { "Wide and slow", "x-----------x---", "x---------------", "8555555555557555", 16, 0, 95 },
            { "Supersaw pulse", "x-x-x-x-x-x-x-x-", "x-------x-------", "9565756585657565", 16, 0, 80 },
            { "Chop and lift", "x--x--x---x-x-x-", "x--x--x---x-x-x-", "9557557555757575", 16, 0, 85 },
            { "Triplet lift", "x--x--x-xx-x", "x-----x-----", "855755857757", 12, 0, 85 },
            { "Piano verse", "x-------x-----x-", "x---------------", "", 16, 0, 95 },
            { "Vocal gaps", "x-----x-........x-----x-..x-x---", "x---------------x---------------", "", 16, 0, 85 },
            { "Final build", "x---x---x---x---x-x-x-x-xxxxxxxx", "", "44444444555555556666666677778899", 16, 0, 75 } }, {
            { "Glass rise", "x-x-x-x-x-x-x-x-", "x---------------", "", 16, 0, 95, true, arpUp, 2 },
            { "Triplet shimmer", "xxxxxxxxxxxx", "x-----------", "755655755655", 12, 0, 85, true, arpUpDown, 2 },
            { "Falling sixteenths", "xxxxxxxxxxxxxxxx", "x---------------", "8565756585657565", 16, 0, 85, true, arpDown, 3 },
            { "Music box", "x-..x-x-..x-x-..", "x---------------", "", 16, 0, 95, true, arpRandom, 2 },
            { "Emotive climb", "x---x-x-x---x-x-", "x---------------", "", 16, 0, 95, true, arpUp, 2 },
            { "Long shimmer", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "x---------------x---------------", "44445555444455555555666666667777", 16, 0, 85, true, arpUpDown, 3 } } },
        { "House", fourBeat, {
            { "Classic offbeat", "..x...x...x...x.", "x-------x-------", "", 16, 15, 70 },
            { "Piano house", "x..x..x..x..x.x.", "x..x..x..x..x.x.", "9557556555755575", 16, 10, 80 },
            { "Organ bounce", "x..x.x..x..x.x..", "..x-..x-..x-..x-", "9556575585565755", 16, 20, 55 },
            { "Garage piano", "x--x--x-..x-..x-", "x-------x-------", "9557556555755565", 16, 15, 80 },
            { "Disco push", "x-x..x.xx-x..x.x", "x-x-x-x-x-x-x-x-", "8565565785655657", 16, 15, 65 },
            { "Stab and hold", "x.x-----..x-----", "x---..x-x---..x-", "8575555555755555", 16, 10, 90 },
            { "Two-bar piano", "x..x..x..x..x.x.x..x..x...x-x-x-", "x---------------x---------------", "", 16, 10, 80 } }, {
            { "Disco climb", "x.x.x.x.x.x.x.x.", "x---------------", "8575857585758575", 16, 15, 65, true, arpUp, 2 },
            { "Roller", "xxxxxxxxxxxxxxxx", "x---------------", "8565756585657565", 16, 15, 65, true, arpUpDown, 1 },
            { "Skip and swing", "x.xx.xx.x.xx.x..", "x---------------", "", 16, 25, 60, true, arpUp, 1 },
            { "Offbeat jump", "..x...x...x...x.", "x---------------", "", 16, 15, 70, true, arpOutsideIn, 2 },
            { "Piano run", "x-x-xx-xx-x-x-x-", "x---------------", "", 16, 10, 85, true, arpDownUp, 1 },
            { "Loose keys", "x..x.x.x..x.x..x", "x---------------", "", 16, 25, 65, true, arpRandom, 1 } } },
        { "Deep house", fourBeat, {
            { "Lazy stab", "...x......x.....", "x-------x-------", "", 16, 30, 75 },
            { "Warm offbeats", "..x-..x-..x-..x-", "x-....x-..x-....", "", 16, 20, 75 },
            { "Rhodes hold", "x-----x---------", "x-.x....x-.x....", "7555556555555555", 16, 20, 95 },
            { "Smoky chop", "x..x....x..x..x.", "x.....x...x.....", "8556555575565565", 16, 30, 55 },
            { "After hours", "x.........x--...............x-..", "x---------------x---------------", "", 16, 25, 85 },
            { "Soft pulse", "x---..x-..x---..", "x---x---x---x---", "6555556555655555", 16, 20, 90 },
            { "Swung answer", "..x..x....x....x", "x..x....x..x....", "", 16, 35, 55 } }, {
            { "Gentle roll", "x-x-x-x-x-x-x-x-", "x---------------", "7565656575656565", 16, 20, 90, true, arpUpDown, 1 },
            { "Late keys", "..x..x..x..x..x.", "x---------------", "", 16, 30, 75, true, arpDown, 1 },
            { "Rhodes walk", "x--x--x-x--x--x-", "x---------------", "", 16, 20, 90, true, arpDownUp, 1 },
            { "Swung steps", "x.xx.x.xx.xx.x.x", "x---------------", "8567565785675657", 16, 35, 65, true, arpUp, 1 },
            { "Stray notes", "x....x....x...x.", "x---------------", "", 16, 30, 95, true, arpRandom, 2 },
            { "Wide and warm", "x---x-x-x---x-x-", "x---------------", "", 16, 20, 90, true, arpOutsideIn, 1 } } },
        { "Melodic techno", fourBeat, {
            { "Pulse of three", "x--x--x--x--x--x--x--x--x--x--x-", "x---------------x---------------", "85565575565575585565575565575565", 16, 0, 75 },
            { "Breathing pad", "x-----------..x-", "..x-..x-..x-..x-", "7555555555555565", 16, 0, 95 },
            { "Tense eighths", "x.x.x.x.x.x.x.x.", ".xxx.xxx.xxx.xxx", "8575657585756575", 16, 0, 60 },
            { "Lead gate", "xx.xx.xx.xx.x.x.", "x---------------", "8675675675675675", 16, 0, 75 },
            { "Dark hit", "x...........x...", "..xx..xx..xx..xx", "9555555555557555", 16, 0, 80 },
            { "Slow swell", "x---------------x-------x---x-x-", "x---------------x---------------", "45555555555555556666666677778899", 16, 0, 95 },
            { "Off the kick", ".xx..xx..xx..xx.", "x---x---x---x---", "", 16, 0, 60 } }, {
            { "Afterlife line", "xxxxxxxxxxxxxxxx", ".xxx.xxx.xxx.xxx", "8465746584657465", 16, 0, 65, true, arpUpDown, 2 },
            { "Three against four", "x--x--x--x--x--x--x--x--x--x--x-", "x---------------x---------------", "", 16, 0, 80, true, arpUp, 2 },
            { "Falling lead", "x-xx-xx-x-xx-xx-", "x---------------", "", 16, 0, 85, true, arpDown, 2 },
            { "Tense climb", "x.x.x.x.x.x.x.x.", "..x-..x-..x-..x-", "", 16, 0, 70, true, arpUp, 3 },
            { "Machine bells", "x..x....x.x..x..", "..xx..xx..xx..xx", "", 16, 0, 80, true, arpRandom, 2 },
            { "Slow turn", "x---x---x---x---", "x---------------", "", 16, 0, 95, true, arpOutsideIn, 2 } } },
        { "Techno", fourBeat, {
            { "Single stab", "x...............", ".xxx.xxx.xxx.xxx", "", 16, 0, 40 },
            { "Offbeat drive", "..x...x...x...x.", "..xx..xx..xx..xx", "", 16, 0, 45 },
            { "Loop of three", "x..x..x..x..x..x..x..x..x..x..x.", "x---x---x---x---x---x---x---x---", "95565575565575585565575565575565", 16, 0, 40 },
            { "Hammer", "x.x.x.x.x.x.x.x.", "x---x---x---x---", "9464946494649464", 16, 0, 40 },
            { "Rave signal", "x.xx.x..x.xx.x..", "x---x---x---x---", "9567575595675755", 16, 0, 50 },
            { "Empty room", "......x.........", ".xxx.xxx.xxx.xxx", "", 16, 0, 60 },
            { "Warning", "xxx.xxx.xxx.xxx.", "x---x---x---x---", "9759975997599759", 16, 0, 45 } }, {
            { "Machine loop", "xxxxxxxxxxxxxxxx", ".xxx.xxx.xxx.xxx", "9464746494647464", 16, 0, 40, true, arpUpDown, 1 },
            { "Five-step loop", "x.xx.x.xx.x.xx.x", "x---x---x---x---", "", 16, 0, 45, true, arpDown, 1 },
            { "Signal", "x..x..x..x..x..x", "..xx..xx..xx..xx", "", 16, 0, 45, true, arpOutsideIn, 2 },
            { "Broken machine", "xx.x..xx.x.xx..x", "x---x---x---x---", "", 16, 0, 40, true, arpRandom, 2 },
            { "Peak time", "xxxxxxxxxxxxxxxx", "..x-..x-..x-..x-", "8486848684868486", 16, 0, 50, true, arpUp, 2 } } },
        { "Dub techno", fourBeat, {
            { "Echo chord", "...x............", "..x-..x-..x-..x-", "", 16, 0, 70 },
            { "Deep offbeat", "..x.......x.....", "x---------------", "5575555555655555", 16, 0, 65 },
            { "Dub delay", "x..x..x..x......", "..xx..xx..xx..xx", "9557556555455555", 16, 0, 55 },
            { "Drifting chord", "......x-------..............x...", "x---------------x---------------", "", 16, 0, 90 },
            { "Submerged", "x-----..........", "x...x...x...x...", "6555555555555555", 16, 0, 95 },
            { "Skank", "..x...x...x...x.", "x-....x-..x-....", "5545557555455565", 16, 10, 50 } }, {
            { "Echo steps", "x..x..x..x......", "x---------------", "9557556555455555", 16, 0, 65, true, arpDown, 1 },
            { "Slow drift", "x-----x-----x---", "x---------------", "", 16, 0, 95, true, arpUpDown, 1 },
            { "Faint bells", "......x.....x...", "x---------------", "", 16, 0, 95, true, arpRandom, 2 },
            { "Undertow", "x...x.x...x.x...", "..x-..x-..x-..x-", "", 16, 0, 75, true, arpDownUp, 1 },
            { "Fading fall", "x.x.x.x.x.......", "x---------------", "9585756555455555", 16, 0, 65, true, arpDown, 2 } } },
        { "Trance", fourBeat, {
            { "Classic gate", "x.xxx.xxx.xxx.xx", "x---------------", "8567856785678567", 16, 0, 65 },
            { "Straight gate", "x.x.x.x.x.x.x.x.", "x---------------", "9575857595758575", 16, 0, 75 },
            { "Rolling gate", "xx.xx.xxxx.xx.xx", ".xxx.xxx.xxx.xxx", "8658658776586587", 16, 0, 60 },
            { "Anthem stab", "x--x--x-x--x--x-", ".xxx.xxx.xxx.xxx", "9558557595585575", 16, 0, 85 },
            { "Uplifting pad", "x---------------x-----------x---", "x---------------x---------------", "65555555555555556555555555557555", 16, 0, 100 },
            { "Offbeat lift", "..x-..x-..x-..x-", "x---x---x---x---", "", 16, 0, 85 },
            { "Gate build", "x...x...x...x...x.x.x.x.xxxxxxxx", "", "44444444555555556666666677778899", 16, 0, 65 } }, {
            { "Classic trance", "xxxxxxxxxxxxxxxx", ".xxx.xxx.xxx.xxx", "8565756585657565", 16, 0, 75, true, arpUp, 2 },
            { "Uplifting", "xxxxxxxxxxxxxxxx", ".xxx.xxx.xxx.xxx", "8565756585657565", 16, 0, 75, true, arpUpDown, 3 },
            { "Pluck gate", "x.xx.xx.x.xx.xx.", "..x-..x-..x-..x-", "", 16, 0, 60, true, arpUp, 2 },
            { "Trance fall", "xxxxxxxxxxxxxxxx", ".xxx.xxx.xxx.xxx", "8565756585657565", 16, 0, 75, true, arpDown, 2 },
            { "Breakdown", "x-x-x-x-x-x-x-x-", "x---------------", "", 16, 0, 95, true, arpUpDown, 2 },
            { "Dream line", "x--x--x-x--x--x-", "x---------------", "", 16, 0, 85, true, arpDownUp, 2 } } },
        { "Psytrance", fourBeat, {
            { "Offbeat blip", "..x...x...x...x.", ".xxx.xxx.xxx.xxx", "", 16, 0, 40 },
            { "Goa gate", "x.xxx.xxx.xxx.xx", ".xxx.xxx.xxx.xxx", "", 16, 0, 50 },
            { "Full-on stab", "x..x..x.....x.x.", ".xxx.xxx.xxx.xxx", "9557555555557565", 16, 0, 45 },
            { "Triplet twist", "x.xx.xx.xx.x", ".xx.xx.xx.xx", "857857857857", 12, 0, 50 },
            { "Sky pad", "x---------------x---------------", ".xxx.xxx.xxx.xxx.xxx.xxx.xxx.xxx", "", 16, 0, 100 },
            { "Fast chop", "xx..xx..xx..xx..", ".xxx.xxx.xxx.xxx", "", 16, 0, 45 } }, {
            { "Goa line", "xxxxxxxxxxxxxxxx", ".xxx.xxx.xxx.xxx", "9575857595758575", 16, 0, 55, true, arpUpDown, 2 },
            { "Triplet spiral", "xxxxxxxxxxxx", ".xx.xx.xx.xx", "", 12, 0, 55, true, arpUp, 3 },
            { "Acid spiral", "xx.xxxx.xx.xxxx.", ".xxx.xxx.xxx.xxx", "", 16, 0, 45, true, arpRandom, 2 },
            { "Twisted", "x.xxx.xxx.xxx.xx", ".xxx.xxx.xxx.xxx", "", 16, 0, 45, true, arpOutsideIn, 3 },
            { "Tunnel", "xxxxxxxxxxxxxxxx", ".xxx.xxx.xxx.xxx", "8464846484648464", 16, 0, 45, true, arpDown, 2 } } },
        { "Hardstyle", fourBeat, {
            { "Lead rhythm", "x--x--x-x-x-x---", "x--x--x-x-x-x---", "9558557585757555", 16, 0, 85 },
            { "Reverse bass", "x-------x-------", "..xx..xx..xx..xx", "", 16, 0, 90 },
            { "Euphoric", "x-----x-x-----x-", "x---x---x---x---", "9555557585555575", 16, 0, 95 },
            { "Gallop", "x.xxx.xxx.xxx.xx", "x---x---x---x---", "9567956795679567", 16, 0, 55 },
            { "Triplet kick", "x--x--x--x--", "x--x--x--x--", "", 12, 0, 70 },
            { "Screech gaps", "x-x-..x-..x-x-..", "..x-..x-..x-..x-", "", 16, 0, 60 } }, {
            { "Euphoric up", "x-x-x-x-x-x-x-x-", "x---x---x---x---", "", 16, 0, 85, true, arpUp, 2 },
            { "Triplet lead", "xxxxxxxxxxxx", "x--x--x--x--", "957657857657", 12, 0, 75, true, arpUpDown, 2 },
            { "Gallop up", "x.xxx.xxx.xxx.xx", "x---x---x---x---", "9567956795679567", 16, 0, 60, true, arpUp, 2 },
            { "Break melody", "x--x--x-x---x-x-", "x---------------", "", 16, 0, 95, true, arpDownUp, 1 },
            { "Hard fall", "xxxxxxxxxxxxxxxx", "..xx..xx..xx..xx", "8565756585657565", 16, 0, 60, true, arpDown, 2 } } },
        { "Drum & bass", brokenBeat, {
            { "Two-step hit", "x.........x.....", "x-----....x-----", "9555555555755555", 16, 0, 75 },
            { "Fast stabs", "x..x......x..x..", "x---......x-----", "9557555555855755", 16, 0, 50 },
            { "Rolling pad", "x---------------..x-------------", "x---------------x---------------", "", 16, 0, 100 },
            { "Rave piano", "x..x..x..x.x..x.", "x-------x-------", "9557557557575575", 16, 0, 70 },
            { "Neuro chop", "x.x...x...x.xx..", "x-x-..x---x-xx..", "9575557555857655", 16, 0, 45 },
            { "Late reply", "x---............x---......x..x..", "x---------------x---------------", "85555555555555558555555555755655", 16, 0, 70 } }, {
            { "Jungle run", "xxxxxxxxxxxxxxxx", "x---------------", "9465746594657465", 16, 0, 60, true, arpUpDown, 2 },
            { "Broken steps", "x..x..x...x.x..x", "x---------------", "", 16, 0, 65, true, arpUp, 2 },
            { "Half-speed", "x-x-x-x-x-x-x-x-", "x---------------", "", 16, 0, 85, true, arpUp, 2 },
            { "Glitch run", "xxxx..xx..xxxx..", "x---------------", "", 16, 0, 45, true, arpRandom, 2 },
            { "Dark roll", "x.xx.xx.xx.xx.xx", "x---------------", "", 16, 0, 60, true, arpDown, 1 } } },
        { "Liquid DnB", brokenBeat, {
            { "Flowing keys", "x-----x---x-----", "x-------..x-----", "7555556555655555", 16, 10, 95 },
            { "Soul stabs", "x..x......x-....", "x-------x-------", "8556555555755555", 16, 15, 75 },
            { "Sunrise pad", "x-----------------------x-------", "x---------------x---------------", "", 16, 0, 100 },
            { "Soft piano", "x-..x-x-..x-x-..", "x---------------", "8555756555657555", 16, 10, 90 },
            { "Answer keys", "x---......x.x---", "x-----....x-----", "", 16, 10, 85 },
            { "Gentle push", "x-----x-----x---", "x---------------", "", 16, 0, 95 } }, {
            { "Rippling", "xxxxxxxxxxxxxxxx", "x---------------", "7454645474546454", 16, 0, 85, true, arpUpDown, 2 },
            { "Falling rain", "x-xx-xx-x-xx-xx-", "x---------------", "", 16, 10, 90, true, arpDown, 2 },
            { "Calm climb", "x-x-x-x-x-x-x-x-", "x---------------", "", 16, 0, 95, true, arpUp, 2 },
            { "Harp", "xxxxxxxx........", "x---------------", "5566677855555555", 16, 0, 95, true, arpUp, 3 },
            { "Drops", "x...x.x....x.x..", "x---------------", "", 16, 10, 95, true, arpRandom, 2 } } },
        { "UK garage", brokenBeat, {
            { "Two-step stab", "...x..x....x..x.", "x.....x...x.....", "", 16, 45, 50 },
            { "Organ skip", "x..x..x...x..x..", "x..x......x..x..", "9557557555755755", 16, 45, 55 },
            { "Offbeat bounce", "..x..xx...x..xx.", "x-....x-..x-....", "5585567555855675", 16, 40, 45 },
            { "Speed garage", "..x...x...x..xx.", "x..xx.x.x..xx.x.", "", 16, 30, 50 },
            { "Sweet chords", "x-----x..x--....", "x-----..x-..x-..", "", 16, 35, 85 },
            { "Call and skip", "...x..x.........x..x..x....x..x.", "x---------------x---------------", "", 16, 45, 50 },
            { "Shuffled gate", "x.xx.xx.x.xx.xx.", "x-------x-------", "8567567585675675", 16, 50, 45 } }, {
            { "Skippy organ", "x..x..x...x..x.x", "x..x......x..x..", "", 16, 45, 50, true, arpUp, 1 },
            { "Swung climb", "x.xx.xx.x.xx.xx.", "x---------------", "", 16, 50, 55, true, arpUp, 2 },
            { "Garage bells", "...x..x..x....x.", "x---------------", "", 16, 40, 75, true, arpRandom, 2 },
            { "Bumpy fall", "x..xx.x.x..xx.x.", "x---------------", "", 16, 45, 50, true, arpDown, 1 },
            { "Two-step turn", "x..x..x....x..x.", "x---------------", "", 16, 45, 60, true, arpUpDown, 1 } } },
        { "Future bass", halfBeat, {
            { "Wobble chords", "x-x-x-x-x-x-x-x-", "x-------x-------", "9575857595758575", 16, 0, 70 },
            { "Big push", "x--x--x-..x-x---", "x--x--x-..x-x---", "9558557555857555", 16, 0, 90 },
            { "Triplet flutter", "xxx---xxx---", "x-----x-----", "957555957555", 12, 0, 75 },
            { "Kawaii chop", "x.xx..x.x.xx.x..", "x-------x-------", "8567557585675755", 16, 10, 50 },
            { "Lush hold", "x-------x-----x-", "x---------------", "", 16, 0, 100 },
            { "Roll in", "x-----x-....xxxxx-----x-x-x-x-x-", "x---------------x---------------", "95555575555545679555557585757575", 16, 0, 80 } }, {
            { "Sparkle up", "xxxxxxxxxxxxxxxx", "x---------------", "8565756585657565", 16, 0, 70, true, arpUp, 3 },
            { "Triplet sparkle", "xxxxxxxxxxxx", "x-----------", "", 12, 0, 75, true, arpUpDown, 3 },
            { "Bouncy pluck", "x..x..x.x..x.x..", "x---------------", "", 16, 10, 60, true, arpUp, 2 },
            { "Toy box", "x.x.xx.x.xx.x.x.", "x---------------", "", 16, 10, 65, true, arpRandom, 2 },
            { "Soft fall", "x-x-x-x-x-x-x-x-", "x---------------", "", 16, 0, 95, true, arpDown, 2 } } },
        { "Synthwave", fourBeat, {
            { "Eighties eighths", "x.x.x.x.x.x.x.x.", "x-x-x-x-x-x-x-x-", "8565756585657565", 16, 0, 70 },
            { "Night highway", "x---------------", "x-x-x-x-x-x-x-x-", "", 16, 0, 100 },
            { "Power stabs", "x-..x-..x-x-..x-", "x-x-x-x-x-x-x-x-", "9555855585755575", 16, 0, 75 },
            { "Dotted brass", "x--x--x---------", "x-------x-------", "9557558555555555", 16, 0, 85 },
            { "Offbeat keys", "..x-..x-..x-..x-", "x---x---x---x---", "", 16, 0, 70 },
            { "Chase scene", "x.xxx.xxx.xxx.xx", "x.xxx.xxx.xxx.xx", "9567956795679567", 16, 0, 55 } }, {
            { "Outrun", "xxxxxxxxxxxxxxxx", "x-x-x-x-x-x-x-x-", "8565756585657565", 16, 0, 65, true, arpUp, 2 },
            { "Neon fall", "xxxxxxxxxxxxxxxx", "x-x-x-x-x-x-x-x-", "8565756585657565", 16, 0, 70, true, arpDown, 2 },
            { "Arcade", "x.xx.xx.x.xx.xx.", "x---------------", "", 16, 0, 55, true, arpUpDown, 2 },
            { "Sunset steps", "x-x-x-x-x-x-x-x-", "x---x---x---x---", "", 16, 0, 90, true, arpUpDown, 1 },
            { "Chase", "xxxxxxxxxxxxxxxx", "x-x-x-x-x-x-x-x-", "9565856595658565", 16, 0, 60, true, arpOutsideIn, 2 } } },
        { "Ambient", halfBeat, {
            { "Slow tide", "x-----------------------x-------", "x---------------x---------------", "55555555555555555555555545555555", 16, 0, 100 },
            { "Breathing", "x-----------....", "x---------------", "5555555555555555", 16, 0, 100 },
            { "Distant swell", "........x-------x---------------", "x---------------x---------------", "55555555455555556555555555555555", 16, 0, 100 },
            { "Half-bar drift", "x-------x-------", "x---------------", "6555555545555555", 16, 0, 100 },
            { "Lone chord", "x-------........................", "x---------------x---------------", "", 16, 0, 100 },
            { "Soft echoes", "x---..x---..x-..", "x---------------", "7555555555554555", 16, 0, 95 } }, {
            { "Falling stars", "x...x.....x.....x.....x...x.....", "x---------------x---------------", "65555555554555556555554555555555", 16, 0, 100, true, arpRandom, 3 },
            { "Slow climb", "x---x---x---x---", "x---------------", "6555555565555555", 16, 0, 100, true, arpUp, 2 },
            { "Ripples", "x-x-x-x-x-x-x-x-", "x---------------", "6454545464545454", 16, 0, 100, true, arpUpDown, 2 },
            { "Mist", "x-----x-----x---", "x---------------", "5555555555555555", 16, 0, 100, true, arpDownUp, 2 },
            { "Far bells", "x-------....x---", "x---------------", "", 16, 0, 100, true, arpOutsideIn, 3 } } },
    };
    return g;
}

// Which list suits one of theory::genres(): its own, or the general one.
inline int rhythmGenreFor (const std::string& genre)
{
    const std::string name = genre == "Trap, drill" ? "Dubstep" : genre;
    for (size_t i = 0; i < rhythmGenres().size(); ++i) if (name == rhythmGenres()[i].name) return (int) i;
    return 0;
}

inline Rhythm makeRhythm (const RhythmPreset& p)
{
    Rhythm r;
    r.setName (p.name);
    r.steps = p.steps; r.bars = (int) std::strlen (p.chord) / p.steps;
    r.swing = p.swing; r.gate = p.gate; r.arp = p.arp; r.direction = p.direction; r.octaves = p.octaves;
    const char* rows[] { p.chord, p.bass };
    for (int lane = 0; lane < numLanes; ++lane)
        for (int i = 0, start = -1; rows[lane][i] != 0; ++i)
        {
            if (rows[lane][i] == 'x') start = i;
            if (rows[lane][i] == '.') start = -1;
            if (start >= 0) ++r.hits[(size_t) lane][(size_t) start];
        }
    r.loud.fill (78);
    for (int i = 0; p.loud[i] != 0; ++i) r.loud[(size_t) i] = (uint8_t) ((p.loud[i] - '0') * 100 / 9);
    return r;
}
} // namespace theory
