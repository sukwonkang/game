#pragma once

#include <array>
#include <cstddef>

// Compact source of truth for the ten realm pilgrimage. World generation,
// dialogue, and objectives all resolve the current level through this table so
// the names and events stay connected as campaign content grows.
namespace MythicCampaign {

struct Realm {
    const char* title;
    const char* briefing;
    const char* wraithWarning;
    const char* checkpointVoice;
    const char* gateResponse;
    const char* memoryResponse;
};

inline constexpr std::array<Realm, 10> realms{{
    {"TARTARUS: THE PRISON GATE",
     "Break the prison warden's hold. Free the chained shade and carry its borrowed breath.",
     "THE WARDEN'S BELL HAS WOKEN",
     "THE WARDEN CANNOT TAKE THIS GROUND FROM YOU",
     "THE SHADES OF TARTARUS KNOW YOUR NAME",
     "THE TARTARUS SEAL REMEMBERS"},
    {"STYX: THE BROKEN CROSSING",
     "The river has no ferryman here. Take the moving stones and keep your footing.",
     "THE FERRYMAN HAS LEFT THE BLACK SHORE",
     "THE STYX RUNS BENEATH YOU. KEEP MOVING",
     "THE STYX HAS LET YOU PASS",
     "THE STYX REFLECTS YOUR NAME"},
    {"ASPHODEL: THE EMBER ROAD",
     "Ash remembers every fallen soul. Cross the road and carry a mark of your own.",
     "THE ASHEN DEAD HAVE LEARNED YOUR NAME",
     "EVEN ASPHODEL REMEMBERS THE LIVING",
     "ASPHODEL WILL REMEMBER THIS ASCENT",
     "ASH REMEMBERS ITS OWN"},
    {"DUAT: THE SUNKEN PORTAL",
     "The Duat turns back the unworthy. Hunt its shades and press on to the gate.",
     "A SHADOW CROSSES THE DUAT",
     "THE DUAT COUNTS EVERY FOOTSTEP",
     "THE DUAT OPENS ITS NEXT GATE",
     "THE DUAT RECORDS YOUR PASSAGE"},
    {"OSIRIS: THE FROST HALL",
     "In Osiris's hall, one mistake can end the climb. Find the spring and ascend.",
     "THE WEIGHER OF HEARTS COUNTS YOUR BREATHS",
     "YOUR HEART IS NOT YET WEIGHED",
     "THE SCALES OF OSIRIS BALANCE",
     "OSIRIS WEIGHS THE MEMORY"},
    {"YGGDRASIL: ROOTS OF THE WORLD",
     "The roots sway beneath the worlds. Read their rhythm before you leap.",
     "YGGDRASIL HAS FELT YOUR STEP",
     "THE ROOTS CARRY YOUR NAME",
     "YGGDRASIL BEARS WITNESS",
     "YGGDRASIL TAKES ROOT"},
    {"HEL: THE BLINKING BRIDGE",
     "Hel's path vanishes without warning. Watch the stones, then strike true.",
     "THE DEAD OF HEL SEE THROUGH THE FOG",
     "HEL SEES THE ROAD YOU LEAVE BEHIND",
     "HEL'S BRIDGE RELEASES YOU",
     "HEL RECEIVES THE ECHO"},
    {"XIBALBA: THE SPIKE TRIAL",
     "Xibalba tests the living with perilous roads. Let no spike claim your passage.",
     "XIBALBA HAS SET ANOTHER TRIAL",
     "XIBALBA WATCHES FROM BENEATH THE STONE",
     "THE GATES OF XIBALBA YIELD",
     "XIBALBA KEEPS THE SECRET"},
    {"THE ASHEN PASS",
     "The ash front is closing. Gather strength and outrun the pursuing dead.",
     "THE ASH FRONT HIDES THE HUNT",
     "THE ASH FRONT HAS NOT CAUGHT YOU",
     "THE ASH FRONT FALLS BEHIND YOU",
     "THE ASHEN WIND HOLDS THE VERSE"},
    {"THE LAST GATE",
     "The pursuer knows your habits. Break its pattern and reach the final gate.",
     "THE LAST GATE WILL NOT STAND UNGUARDED",
     "THE LAST GATE IS NEAR",
     "THE LAST GATE HAS BEEN BROKEN",
     "THE LAST GATE REMEMBERS"}
}};

inline constexpr const Realm& forLevel(int level) noexcept {
    const int index = level < 1 ? 0 : level > static_cast<int>(realms.size())
        ? static_cast<int>(realms.size()) - 1 : level - 1;
    return realms[static_cast<std::size_t>(index)];
}

} // namespace MythicCampaign
