#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// Optional campaign vows and secrets. Entries are authored as actual gameplay
// contracts: a trigger identifies an event the runtime can observe, a proof
// condition distinguishes success from simple contact, and a reward describes
// an in-game consequence. The journal may surface one vow at a time while the
// full archive remains available for future branching scenes.
namespace MythicQuestArchive {

enum class Trigger : unsigned char {
    FreePrisoner, CollectShard, ReachCheckpoint, DefeatWraith, NoLifeLost,
    AvoidDamage, UseSpring, CrossMovingPlatforms, FollowSafeRoute,
    AvoidHazard, RecoverChest, LandOnMarkedStone, ChangeElevation,
    WaitForTelegraph, BreakLineOfSight, PreserveGem, UsePortal,
    CompleteInTime, TouchLandmark, ChooseMercy, ChooseDefiance,
    ReturnToGate, CollectAllMemories, Count
};

enum class Reward : unsigned char {
    GhostWard, BonusPoints, ExtraLife, Health, Shield, SafeBridge,
    HazardRelief, HiddenCache, RouteHint, WraithRetreat, MemoryEntry,
    AlternateEnding, Count
};

struct Vow {
    std::string_view title;
    std::string_view witness;
    std::string_view instruction;
    std::string_view proof;
    std::string_view consequence;
    Trigger trigger;
    Reward reward;
    unsigned short value;
};

struct Secret {
    std::string_view title;
    std::string_view place;
    std::string_view clue;
    std::string_view discovery;
    std::string_view rewardText;
    Trigger trigger;
    Reward reward;
    unsigned short value;
};

struct RealmQuests {
    std::string_view realm;
    std::array<Vow, 6> vows;
    std::array<Secret, 4> secrets;
};

inline constexpr std::array<RealmQuests, 10> realms{{
    {"Tartarus: Prison Gate",
     {{{
        "Mercy for the Chained",
        "The captive shade",
        "Break the warden's hold and free the prisoner before leaving the prison walk.",
        "The shade follows you as a pale ghost and speaks after the bars open.",
        "One fatal fall is forgiven by the borrowed breath.",
        Trigger::FreePrisoner,
        Reward::GhostWard,
        1
    },
       {
        "The Bronze Seal",
        "The first keeper",
        "Find the guaranteed memory shard beyond the prison trial arch.",
        "The shard leaves the route platform and the archive mark lights.",
        "The archive records the first seal and awards 250 points.",
        Trigger::CollectShard,
        Reward::MemoryEntry,
        250
    },
       {
        "No Chain Behind",
        "The shade",
        "Reach the checkpoint without losing a life after freeing the prisoner.",
        "The shade's ward remains unspent when the checkpoint is reached.",
        "The shade adds a second line to the journal and 300 points.",
        Trigger::ReachCheckpoint,
        Reward::BonusPoints,
        300
    },
       {
        "The Warden's Office",
        "A chalk mark under the bars",
        "Drop beneath the prison platform and return by the spring route.",
        "Open the chest hidden on the low ledge beneath the cage.",
        "A cache of gems and the warden's forgotten title are revealed.",
        Trigger::RecoverChest,
        Reward::HiddenCache,
        2
    },
       {
        "Broken Halo",
        "The keeper's stance",
        "Wait through the warden's committed lunge, then strike during recovery.",
        "The armor seam flashes after the lunge and a counter-hit lands.",
        "The prison trial grants a short shield.",
        Trigger::WaitForTelegraph,
        Reward::Shield,
        4
    },
       {
        "The First Escape",
        "The God of the Way",
        "Reach the golden gate with the shade freed and the shard recovered.",
        "Both marks appear beside Tartarus in the journal.",
        "The God changes the next realm's arrival line.",
        Trigger::CollectAllMemories,
        Reward::RouteHint,
        1
    }}},
     {{{
        "The Key Beneath the Third Bar",
        "The lower prison ledge",
        "A blue flicker appears only after the warden turns toward the player.",
        "Drop below the cage and land on the narrow ledge without touching the ash.",
        "Recover a hidden coin cache and the captive's first name.",
        Trigger::LandOnMarkedStone,
        Reward::HiddenCache,
        1
    },
       {
        "The Keeper's Chalk",
        "The western cell wall",
        "A chalk line stops before the wall's deepest crack.",
        "Touch the landmark after the shade has been freed.",
        "The prison record adds a journal memory.",
        Trigger::TouchLandmark,
        Reward::MemoryEntry,
        1
    },
       {
        "The Unbroken Chain",
        "The warden's platform",
        "A chain shadow crosses the next landing before the chain itself moves.",
        "Cross the span without taking damage from the falling chain.",
        "A temporary safe bridge appears beyond the gate.",
        Trigger::AvoidDamage,
        Reward::SafeBridge,
        1
    },
       {
        "The Empty Manacle",
        "The cage floor",
        "A ring of dust remains where the captive stood.",
        "Return to the prison after freeing the shade and stand on its mark.",
        "The shade's story is completed and the archive receives a second entry.",
        Trigger::ReturnToGate,
        Reward::MemoryEntry,
        1
    }}}},
    {"Styx: Broken Crossing",
     {{{
        "The Unpaid Fare",
        "The black-shore ferryman",
        "Cross the moving stones without falling into the river.",
        "Reach the far bank with no life loss during the crossing.",
        "The ferryman's echo retreats and leaves a gem cache.",
        Trigger::NoLifeLost,
        Reward::HiddenCache,
        2
    },
       {
        "A Name for the River",
        "The chained shade",
        "Recover the Styx memory shard and keep it through the gate.",
        "The archive mark stays lit after the destination is reached.",
        "The God records the player's name in the river ledger.",
        Trigger::CollectShard,
        Reward::MemoryEntry,
        250
    },
       {
        "Three Dry Stones",
        "A reed signal on the shore",
        "Stand on the three pale stepping stones in order.",
        "The checkpoint cue moves from left to right as each safe stone is touched.",
        "A temporary bridge joins the last two drifting platforms.",
        Trigger::FollowSafeRoute,
        Reward::SafeBridge,
        1
    },
       {
        "The Ferryman's Patience",
        "The empty boat",
        "Wait for the Wraith's first committed lunge before crossing behind it.",
        "The Wraith enters recovery while the player lands on the opposite bank.",
        "Gain 400 points and a route hint for the Duat.",
        Trigger::WaitForTelegraph,
        Reward::RouteHint,
        400
    },
       {
        "Current Without a Fall",
        "The silver wake",
        "Use the moving stones only when their wake curls toward the bank.",
        "Cross four moving platforms without a fall.",
        "The river's wind weakens for the final ascent.",
        Trigger::CrossMovingPlatforms,
        Reward::HazardRelief,
        1
    },
       {
        "The Boat Remembers",
        "The far-bank witness",
        "Open the shore chest after reaching the checkpoint.",
        "The chest opens while the river crossing remains intact.",
        "A memory entry reveals why the ferryman has no boat.",
        Trigger::RecoverChest,
        Reward::MemoryEntry,
        1
    }}},
     {{{
        "Fare Below the Hull",
        "The empty ferry's underside",
        "A coin glints beneath the boat when the platform drifts left.",
        "Drop under the ferry and return to the crossing without falling.",
        "A gem cache and a line from the ferryman are added to the archive.",
        Trigger::LandOnMarkedStone,
        Reward::HiddenCache,
        2
    },
       {
        "The Reed Signal",
        "Three pale stones",
        "The pale lights move in a slow, repeating sequence.",
        "Touch the three stones in the same order as the lights.",
        "A safe bridge forms over the next gap.",
        Trigger::FollowSafeRoute,
        Reward::SafeBridge,
        1
    },
       {
        "A Reflection with No Face",
        "The black waterline",
        "One reflection remains still while every other light ripples.",
        "Touch the fixed reflection marker on a dry platform.",
        "The archive learns the ferryman's discarded name.",
        Trigger::TouchLandmark,
        Reward::MemoryEntry,
        1
    },
       {
        "The Current's Lull",
        "The western bank",
        "The silver wake thins just before the current changes direction.",
        "Cross during the lull without taking a hit.",
        "Restore health before the next realm.",
        Trigger::AvoidDamage,
        Reward::Health,
        25
    }}}},
    {"Asphodel: Ember Road",
     {{{
        "Leave One Flower",
        "The pale orchard",
        "Cross the ember road without landing on a red bloom.",
        "The red flower count remains untouched at the far checkpoint.",
        "The field opens a shortcut and grants a gem.",
        Trigger::FollowSafeRoute,
        Reward::SafeBridge,
        1
    },
       {
        "The Name Beneath Ash",
        "The listening cairn",
        "Recover the memory shard hidden beside the fresh stone.",
        "The shard's light stays with the player beyond the orchard.",
        "A rescued name is recorded and 250 points are awarded.",
        Trigger::CollectShard,
        Reward::MemoryEntry,
        250
    },
       {
        "The Mourner's Pause",
        "The ashen stalker",
        "Lure the stalker to a cairn and wait for its lowered head.",
        "Strike during the pause after its charge ends.",
        "The stalker leaves a health power-up.",
        Trigger::WaitForTelegraph,
        Reward::Health,
        20
    },
       {
        "Cinder Wind",
        "The ember arch",
        "Wait beneath the arch until the ash streams upward, then cross.",
        "Pass the tilting stones without taking a gust hit.",
        "Incoming hazard pressure eases for the remainder of the realm.",
        Trigger::AvoidDamage,
        Reward::HazardRelief,
        1
    },
       {
        "The Unnamed Child",
        "A warm stone in the field",
        "Return to the cairn after recovering the shard.",
        "The player touches the warm stone while the shard is held.",
        "A second memory entry tells the child's story.",
        Trigger::TouchLandmark,
        Reward::MemoryEntry,
        1
    },
       {
        "A Flower Still Standing",
        "The highest broken trunk",
        "Reach the pale bloom above the orchard without falling.",
        "The checkpoint is reached with no life lost in Asphodel.",
        "An extra life waits on the return route.",
        Trigger::NoLifeLost,
        Reward::ExtraLife,
        1
    }}},
     {{{
        "The Pale Bloom",
        "The tallest charred trunk",
        "A pale flower turns toward the safe ledge before each gust.",
        "Reach its platform without landing on the red blooms below.",
        "Reveal an extra life and a scenic route marker.",
        Trigger::FollowSafeRoute,
        Reward::ExtraLife,
        1
    },
       {
        "Mourning Cairn",
        "The fresh stone",
        "One cairn stone stays warm after the ash wind begins.",
        "Touch it after the ember gust has passed.",
        "The archive records the name under the ash.",
        Trigger::TouchLandmark,
        Reward::MemoryEntry,
        1
    },
       {
        "The Quiet Flower",
        "The low orchard",
        "The stalker lowers its head when standing beside the pale flower.",
        "Avoid attacking until it finishes the charge and returns to its platform.",
        "The stalker retreats and drops a gem.",
        Trigger::WaitForTelegraph,
        Reward::HiddenCache,
        1
    },
       {
        "The Last Ember",
        "The spring at the field's edge",
        "The ember reaches full brightness for one brief beat.",
        "Launch from the spring during the bright beat and land on the high stone.",
        "Restore a small amount of health and reveal a safe route.",
        Trigger::UseSpring,
        Reward::Health,
        15
    }}}},
    {"Duat: Sunken Portal",
     {{{
        "The Feather Record",
        "The Reed Hall",
        "Find the feather mark on the true doorway, not its reflection.",
        "Touch the hall landmark and recover the memory shard.",
        "The portal's gold glyph stays lit and grants 250 points.",
        Trigger::CollectShard,
        Reward::MemoryEntry,
        250
    },
       {
        "Balance the Scale",
        "The feather scale",
        "Wait until the beam is level, then cross to the far side.",
        "Land on the far platform without a tilt-induced fall.",
        "The gate's pressure is reduced for this ascent.",
        Trigger::FollowSafeRoute,
        Reward::HazardRelief,
        1
    },
       {
        "Night Boat's Shadow",
        "The underside of the boat",
        "The safe landing is aligned with the star disk's center.",
        "Drop below the boat and return to the checkpoint.",
        "Open a gem chest hidden behind the portal stone.",
        Trigger::RecoverChest,
        Reward::HiddenCache,
        2
    },
       {
        "The Jackal Lantern",
        "The blue pulse",
        "Change elevation after the lantern flashes, before it blinks.",
        "The pursuer's blink misses and leaves it stunned.",
        "Gain 350 points and a journal account of the night journey.",
        Trigger::ChangeElevation,
        Reward::MemoryEntry,
        350
    },
       {
        "The Twelve Gates",
        "The gate of night",
        "Reach the destination only after both goals are complete.",
        "The portal glyph turns gold before the player crosses.",
        "A restorative power appears on the portal's return route.",
        Trigger::CompleteInTime,
        Reward::Health,
        20
    },
       {
        "The Boatman's Oar",
        "The western reed bank",
        "The boatman's shadow points toward the lower safe stone.",
        "Follow the shadow through three route beats.",
        "The Duat records a hidden route and grants a bridge.",
        Trigger::FollowSafeRoute,
        Reward::SafeBridge,
        1
    }}},
     {{{
        "The Boat's Shadow",
        "Below the Night Boat",
        "The shadow's edge points toward a hidden portal marker.",
        "Drop below the boat and touch the marker on the way back.",
        "Reveal gems and the boat's true destination.",
        Trigger::LandOnMarkedStone,
        Reward::HiddenCache,
        2
    },
       {
        "Feather at the Reed Hall",
        "The eastern pillar",
        "A feather mark appears only when the player stands still.",
        "Touch the pillar after the shade's projectile passes.",
        "The journal records a Duat passage.",
        Trigger::BreakLineOfSight,
        Reward::MemoryEntry,
        1
    },
       {
        "The Star Disk",
        "The portal's upper lintel",
        "One star is missing from the disk above the safe landing.",
        "Reach the high lintel and collect the memory shard.",
        "The portal opens a temporary safe bridge.",
        Trigger::CollectShard,
        Reward::SafeBridge,
        1
    },
       {
        "The Unweighed Name",
        "The scale's left pan",
        "A small name is scratched beneath the pan.",
        "Touch the mark without taking damage from the hall guardian.",
        "The archive remembers a forgotten judge.",
        Trigger::AvoidDamage,
        Reward::MemoryEntry,
        1
    }}}},
    {"Osiris: Frost Hall",
     {{{
        "The Unweighted Feather",
        "The still pool",
        "Recover the shard after the frost gust settles.",
        "The pool reflection remains calm when the memory is claimed.",
        "A clue to the world-tree route and 250 points.",
        Trigger::CollectShard,
        Reward::MemoryEntry,
        250
    },
       {
        "Do Not Break the Pool",
        "The Reed Court",
        "Cross the court without landing in the clear pool.",
        "Reach the far checkpoint without a pool collision.",
        "A hidden cache and a short shield are granted.",
        Trigger::FollowSafeRoute,
        Reward::Shield,
        5
    },
       {
        "Heart Hawk's Feint",
        "The icy ledges",
        "Change height when the hawk folds its wings.",
        "The dive passes below and the hawk enters recovery.",
        "Gain 400 points and open the upper route.",
        Trigger::ChangeElevation,
        Reward::RouteHint,
        400
    },
       {
        "A Quiet Offering",
        "The left column altar",
        "Set a gem on the altar by standing near it with one gem held.",
        "The gem is exchanged when the altar's glow turns blue.",
        "A restorative power-up appears above the frozen scale.",
        Trigger::PreserveGem,
        Reward::Health,
        30
    },
       {
        "The Judge's Chain",
        "The frozen scale",
        "Strike the chain only after the hammer lands.",
        "The scale judge's armor breaks during recovery.",
        "The hall awards a gem and a record of the verdict.",
        Trigger::DefeatWraith,
        Reward::HiddenCache,
        1
    },
       {
        "The Second Truth",
        "The Hall of Two Truths",
        "Reach the right-hand column without taking a hit.",
        "The gold seam on the column lights before the gate.",
        "The next route begins with a short shield.",
        Trigger::AvoidDamage,
        Reward::Shield,
        4
    }}},
     {{{
        "The Pool Reflection",
        "The still pool",
        "A gem's light is reflected only while the pool is still.",
        "Touch the reflected light from the platform beside the water.",
        "Reveal a hidden gem cache and a route note.",
        Trigger::TouchLandmark,
        Reward::HiddenCache,
        2
    },
       {
        "The Unweighted Feather",
        "The frost gust's lee",
        "The feather remains visible after the blue mist clears.",
        "Recover the memory shard during a lull.",
        "The archive explains why the hall keeps a spring.",
        Trigger::CollectShard,
        Reward::MemoryEntry,
        1
    },
       {
        "The Quiet Offering",
        "The altar by the left column",
        "A small blue flame appears when a gem is carried nearby.",
        "Stand beside the altar and preserve the gem until the flame steadies.",
        "A restorative power-up is left on the return route.",
        Trigger::PreserveGem,
        Reward::Health,
        20
    },
       {
        "The Scale's True Beam",
        "The frozen beam",
        "The center line glows only when the beam is safe.",
        "Cross while the line is gold and do not fall.",
        "The judge's chamber gives a bonus life.",
        Trigger::FollowSafeRoute,
        Reward::ExtraLife,
        1
    }}}},
    {"Yggdrasil: Roots of the World",
     {{{
        "The Three Runes",
        "The Norn's Loom",
        "Touch one rune on each branch in the long-pulse order.",
        "The white sparks remain lit at all three branches.",
        "The Norns reveal the next safe-platform sequence.",
        Trigger::FollowSafeRoute,
        Reward::RouteHint,
        1
    },
       {
        "A Memory Takes Root",
        "The well of Urðr",
        "Recover the shard without falling into the well.",
        "The world-root takes the light and records the memory.",
        "A living root forms a safe bridge and adds 250 points.",
        Trigger::CollectShard,
        Reward::SafeBridge,
        250
    },
       {
        "The Rootless One",
        "The swaying trunk",
        "Bait the boss toward the unlit branch, then strike during its sweep recovery.",
        "The branch remains unbroken when the boss retreats.",
        "The world-tree gives a health power-up.",
        Trigger::DefeatWraith,
        Reward::Health,
        20
    },
       {
        "Sap without Stain",
        "The amber span",
        "Break the sap strand by changing elevation before it hardens.",
        "Reach the checkpoint without taking a slow effect.",
        "The next route begins with a speed charge.",
        Trigger::ChangeElevation,
        Reward::HazardRelief,
        1
    },
       {
        "The Well's Reflection",
        "The outer rim",
        "Follow the moving star reflection, not the platform's shadow.",
        "Touch the safe rim without dropping below the well.",
        "Open a hidden spring and a Norn memory.",
        Trigger::TouchLandmark,
        Reward::SafeBridge,
        1
    },
       {
        "The Long Pulse",
        "The crossing root",
        "Move only during the sustained white pulse.",
        "Cross four route beats without taking a hit.",
        "The root reveals a shortcut to Hel.",
        Trigger::CompleteInTime,
        Reward::RouteHint,
        1
    }}},
     {{{
        "The Well's Reflection",
        "The outer rim",
        "The star reflection moves before the gem itself.",
        "Touch the point where the reflection meets the root.",
        "A safe spring and a map of the lower branches are revealed.",
        Trigger::LandOnMarkedStone,
        Reward::SafeBridge,
        1
    },
       {
        "The Third Rune",
        "The far branch",
        "A rune shines only after the first two long pulses.",
        "Touch it before the platform tilts away.",
        "The Norns leave a shield in the branch hollow.",
        Trigger::FollowSafeRoute,
        Reward::Shield,
        4
    },
       {
        "Root Runner's Mark",
        "The trunk behind the checkpoint",
        "The bark has a fresh scratch at the player's last landing height.",
        "Touch the mark after changing rhythm against the Wraith.",
        "The journal records a counter-pattern.",
        Trigger::TouchLandmark,
        Reward::MemoryEntry,
        1
    },
       {
        "The Unspoken Norn",
        "Beneath the loom",
        "Three threads cross, but one has no visible anchor.",
        "Drop through the empty space and land on the concealed root.",
        "An extra life waits in the root hollow.",
        Trigger::LandOnMarkedStone,
        Reward::ExtraLife,
        1
    }}}},
    {"Hel: Blinking Bridge",
     {{{
        "Walk without a Second Landing",
        "The vanished bridge",
        "Cross the marked stones without landing twice on one platform.",
        "The journal's repeated-platform count remains zero at the far bank.",
        "The dead stop pursuing and reveal a shortcut.",
        Trigger::FollowSafeRoute,
        Reward::SafeBridge,
        1
    },
       {
        "The Silent Bell",
        "The shadow after the stone",
        "Find the bell where its shadow outlasts the bridge surface.",
        "Touch the landmark before the blink-stone fades.",
        "Recover the Hel memory shard and 250 points.",
        Trigger::CollectShard,
        Reward::MemoryEntry,
        250
    },
       {
        "The Fog Twin",
        "The still reflection",
        "Trust the reflection that does not flicker.",
        "The real safe stone is reached while the false image fades.",
        "Gain a route hint to the House of Trials.",
        Trigger::FollowSafeRoute,
        Reward::RouteHint,
        1
    },
       {
        "The Gold Window",
        "The distant hall",
        "Reach the warm window without touching the river bank.",
        "The chest opens before the bridge's final blink.",
        "A power-up is left beside the window.",
        Trigger::RecoverChest,
        Reward::HiddenCache,
        1
    },
       {
        "Quiet Crossing",
        "The Silent Dead",
        "Wait for the veiled pursuer to turn away before moving.",
        "Cross the next span without provoking a dive.",
        "The fog thins for the remainder of the ascent.",
        Trigger::WaitForTelegraph,
        Reward::HazardRelief,
        1
    },
       {
        "The Cold Current",
        "The low river mist",
        "Climb above the current or cross during its lull.",
        "No gust damage is taken on the river's lower route.",
        "Restore health before the final gate.",
        Trigger::AvoidDamage,
        Reward::Health,
        20
    }}},
     {{{
        "The Silent Bell",
        "The long shadow",
        "The bell's shadow remains after the stone begins to fade.",
        "Touch the bell's mark before the next blink cycle.",
        "A memory shard and a silent route cue are revealed.",
        Trigger::TouchLandmark,
        Reward::MemoryEntry,
        1
    },
       {
        "The Gold Window",
        "The distant hall",
        "A warm window flashes once before the bridge disappears.",
        "Reach it without repeating a platform landing.",
        "Open a power-up chest.",
        Trigger::RecoverChest,
        Reward::HiddenCache,
        1
    },
       {
        "The Still Reflection",
        "The false bridge",
        "One reflection stays still through the fog pulse.",
        "Land on the platform it marks.",
        "A safe bridge is formed across the next gap.",
        Trigger::LandOnMarkedStone,
        Reward::SafeBridge,
        1
    },
       {
        "The Hound's Collar",
        "The blinking stair",
        "The hound's collar flashes before each platform vanishes.",
        "Change height after the flash so the hound's leap misses.",
        "The hound retreats and leaves a gem cache.",
        Trigger::ChangeElevation,
        Reward::HiddenCache,
        1
    }}}},
    {"Xibalba: Houses of Trial",
     {{{
        "Master the House of Dark",
        "The first trial house",
        "Cross each blinking stone during its full-light window.",
        "No dark stone is touched on the way to the court.",
        "The lords withdraw their dead from the next crossing.",
        Trigger::FollowSafeRoute,
        Reward::HazardRelief,
        1
    },
       {
        "The Lords' Mark",
        "The low stair",
        "Find the carved mark below the first safe stair.",
        "Touch the mark after recovering the Xibalba shard.",
        "A clue to the last gate is added to the archive.",
        Trigger::CollectShard,
        Reward::MemoryEntry,
        250
    },
       {
        "The Bat's Silence",
        "The vaulted house",
        "Cross the vault without triggering a diving attack.",
        "The flock settles after the far checkpoint is reached.",
        "The lords leave a hidden cache and a route note.",
        Trigger::AvoidDamage,
        Reward::HiddenCache,
        2
    },
       {
        "The Cold House",
        "The lord's spike floor",
        "Lure the lord across a raised spike lane, then strike its retreat.",
        "The boss enters recovery after crossing the spike row.",
        "Gain 500 points and a short shield.",
        Trigger::DefeatWraith,
        Reward::Shield,
        5
    },
       {
        "The Macaw Mask",
        "The upper stair",
        "Cross behind the mask bearer as it tilts its head.",
        "The blast passes forward and misses the player.",
        "The bearer leaves an extra life on the safe stair.",
        Trigger::BreakLineOfSight,
        Reward::ExtraLife,
        1
    },
       {
        "No Fear in the House",
        "The Council House",
        "Reach the gate without taking spike damage.",
        "The player arrives with no spike hit recorded.",
        "The lords reveal the next gate's weakness.",
        Trigger::AvoidDamage,
        Reward::RouteHint,
        1
    }}},
     {{{
        "The Lords' Mark",
        "Below the first stair",
        "A red mark appears only after the first safe stone lights.",
        "Drop beneath the stair and return without touching a spike.",
        "The archive learns the lords' oldest title.",
        Trigger::LandOnMarkedStone,
        Reward::MemoryEntry,
        1
    },
       {
        "The Bat's Nest",
        "The vaulted roof",
        "The bats turn before the gust sweeps the lower ledge.",
        "Touch the nest after the flock passes overhead.",
        "A cache of gems is hidden behind the roofline.",
        Trigger::TouchLandmark,
        Reward::HiddenCache,
        2
    },
       {
        "The House of Dark's True Door",
        "The red spark",
        "The red spark marks the exit rather than the entrance.",
        "Follow it through the blinking room and touch the far lintel.",
        "A safe bridge bypasses the next spike lane.",
        Trigger::FollowSafeRoute,
        Reward::SafeBridge,
        1
    },
       {
        "The Cold House's Name",
        "The lord's arena",
        "A blue eye opens before the floor rises.",
        "Strike after the floor rises and before the eye closes.",
        "Record the boss's true name in the journal.",
        Trigger::WaitForTelegraph,
        Reward::MemoryEntry,
        1
    }}}},
    {"Ashen Pass",
     {{{
        "Leave the Storm Behind",
        "The ash front",
        "Reach the gate without taking damage from the ash front.",
        "The front never catches the player's landing point.",
        "The storm breaks early and leaves an extra life.",
        Trigger::AvoidDamage,
        Reward::ExtraLife,
        1
    },
       {
        "The Listening Cairn",
        "The vibrating stones",
        "Follow the low-to-high hum sequence at the cairn.",
        "Three stones resonate in the correct order.",
        "The storm's next gust is revealed before it begins.",
        Trigger::FollowSafeRoute,
        Reward::RouteHint,
        1
    },
       {
        "The Cinder Pursuer",
        "The red gust",
        "Change elevation after the warning bell and before the ash wall.",
        "The pursuer commits to the old landing and misses.",
        "Gain 400 points and a short shield.",
        Trigger::ChangeElevation,
        Reward::Shield,
        5
    },
       {
        "The Pale Ridge",
        "The high road",
        "Take the high ridge without touching the red horizon.",
        "The player reaches the checkpoint above the ash front.",
        "A life-saving power-up waits on the ridge.",
        Trigger::FollowSafeRoute,
        Reward::Health,
        30
    },
       {
        "The Last Spring",
        "The final pulse",
        "Launch at the spring's last bright pulse.",
        "The player lands beyond the wall before the second gust.",
        "The gate opens with a bridge already formed.",
        Trigger::UseSpring,
        Reward::SafeBridge,
        1
    },
       {
        "Remember the Wind",
        "The listening cairn",
        "Recover the shard and touch the cairn's warm center.",
        "Both marks remain in the archive at the destination.",
        "The archive stores the storm's true rhythm.",
        Trigger::CollectShard,
        Reward::MemoryEntry,
        250
    }}},
     {{{
        "The Cairn's Name",
        "The listening cairn",
        "One stone hums lower than the others before the gust.",
        "Touch the warm stone after following the rising sequence.",
        "Recover a shard and a clear reading of the storm.",
        Trigger::TouchLandmark,
        Reward::MemoryEntry,
        1
    },
       {
        "The Pale Ridge Cache",
        "The high road",
        "A pale marker stands above the red horizon.",
        "Reach the marker without entering the ash front.",
        "Find a health power-up and an overlook.",
        Trigger::FollowSafeRoute,
        Reward::Health,
        20
    },
       {
        "The Choir's Breath",
        "The falling cinder lane",
        "Sparks point toward the fall line as the choir inhales.",
        "Break line of sight before the cinders descend.",
        "The choir falls silent for one route beat.",
        Trigger::BreakLineOfSight,
        Reward::HazardRelief,
        1
    },
       {
        "The Last Huntsman's Echo",
        "The gate approach",
        "The bell pattern repeats a warning from an earlier realm.",
        "Dodge the marked lane and strike during recovery.",
        "The Wraith retreats and leaves a gem cache.",
        Trigger::DefeatWraith,
        Reward::HiddenCache,
        2
    }}}},
    {"The Last Gate",
     {{{
        "Carry All Ten Names",
        "The Wraith's ring",
        "Recover every realm shard before facing the final vow.",
        "All ten archive marks shine in the gate's order.",
        "Unlock the full memory ending.",
        Trigger::CollectAllMemories,
        Reward::AlternateEnding,
        1
    },
       {
        "The Unbound Hunt",
        "The Wraith's second phase",
        "Change your landing rhythm after the armor breaks.",
        "The Wraith's lunge misses and the long recovery is punished.",
        "The God lets the shade choose whether to remain or leave.",
        Trigger::DefeatWraith,
        Reward::AlternateEnding,
        2
    },
       {
        "The Broken Oath",
        "The final threshold",
        "Defeat the Wraith, then choose whether to bind or release it.",
        "The player confirms a vow at the open gate.",
        "The God and shade's final words change with the choice.",
        Trigger::ChooseMercy,
        Reward::AlternateEnding,
        1
    },
       {
        "The Road Unchosen",
        "Beyond the first ending",
        "Return to the gate after the first vow and inspect the second road.",
        "The alternate route is revealed in the journal.",
        "Open a new route and a second ending line.",
        Trigger::ReturnToGate,
        Reward::RouteHint,
        1
    },
       {
        "The Gate's Missing Piece",
        "The oldest sigil",
        "Find the missing mark that matches the first recovered shard.",
        "Touch the sigil after the Wraith's vow is broken.",
        "Record the Wraith's true name and recover the final memory.",
        Trigger::TouchLandmark,
        Reward::MemoryEntry,
        1
    },
       {
        "A Keeper's Choice",
        "The God of the Way",
        "Choose whether the God keeps the gate or gives it to the shade.",
        "The selected choice is recorded before leaving the threshold.",
        "Unlock the alternate ending and a permanent journal entry.",
        Trigger::ChooseDefiance,
        Reward::AlternateEnding,
        1
    }}},
     {{{
        "The Gate's Missing Piece",
        "The ring of broken sigils",
        "A sigil remains dark until the matching memory is recovered.",
        "Touch the mark after all ten shards are held.",
        "Reveal the Wraith's true name and final memory.",
        Trigger::CollectAllMemories,
        Reward::MemoryEntry,
        1
    },
       {
        "The Road Unchosen",
        "Beyond the open gate",
        "The road bends left only after the first ending line plays.",
        "Return to the threshold and touch the unlit road marker.",
        "Unlock an alternate vow and a new route.",
        Trigger::ReturnToGate,
        Reward::AlternateEnding,
        1
    },
       {
        "The Wraith's First Name",
        "The sealed ring",
        "The Wraith's first name appears when the last armor shard breaks.",
        "Break its ward and wait for the gold sigil to settle.",
        "The journal records the adversary as more than a pursuer.",
        Trigger::DefeatWraith,
        Reward::MemoryEntry,
        1
    },
       {
        "The Keeper's Last Breath",
        "The God of the Way",
        "The God falls silent when all ten memories have been restored.",
        "Carry the archive to the threshold before choosing a vow.",
        "One final dialogue branch opens beyond the gate.",
        Trigger::ChooseMercy,
        Reward::AlternateEnding,
        1
    }}}}
}};

// A staged contract can be activated by the journal when a realm is entered.
// Each step has a world reaction so the runtime can make progress visible before
// the final proof is recorded. These contracts are separate from the shorter vows
// above and can be exposed as optional multi-stage trials.
struct ContractStep {
    std::string_view action;
    std::string_view proof;
    std::string_view worldReaction;
};

struct PlayableContract {
    std::string_view realm;
    std::string_view title;
    std::string_view hook;
    std::array<ContractStep, 3> steps;
    std::string_view completionProof;
    std::string_view failureRule;
    std::string_view witnessReaction;
    std::string_view rewardText;
    Trigger trigger;
    Reward reward;
    unsigned short value;
};

inline constexpr std::array<PlayableContract, 10> playableContracts{{
    {
        "Tartarus: Prison Gate",
        "The Chain That Remembers",
        "The freed shade asks you to recover the chain-link that once held its name.",
        {{{
            "Cross the barred gallery only after the freed captive lights its first lamp.",
            "The captive's lamp remains lit while the player reaches the gallery ledge.",
            "The warden turns away from the door and exposes a narrow service stair."
        }, {
            "Use the service stair to reach the hanging link without striking the warden.",
            "The link is touched while the warden's alert state is inactive.",
            "A broken chain rings once; the captive calls the player by a borrowed name."
        }, {
            "Carry the link to the empty manacle and return it before opening the gate.",
            "The manacle landmark is touched while the link memory is recorded.",
            "The manacle opens and the prison's falling chain hazard stops for one crossing."
        }}},
        "Record the link memory and reach the prison gate with the captive still freed.",
        "The link is lost if the player leaves Tartarus before returning it to the manacle.",
        "The shade recognizes the sound and reveals which prison door the warden fears.",
        "Store one chain ward; the next fatal chain impact is ignored and logged in the journal.",
        Trigger::ReturnToGate, Reward::GhostWard, 1
    },
    {
        "Styx: Broken Crossing",
        "The Ferryman's Unmoored Oar",
        "The ferryman will lend his oar only if you prove the river cannot dictate your pace.",
        {{{
            "Read the river's pulse from the three lantern buoys before boarding the raft.",
            "Touch each buoy landmark in downstream order without entering the water.",
            "The current pauses briefly, exposing a stepping stone under the raft."
        }, {
            "Cross the stepping stones while the current is pulling toward the black eddy.",
            "Reach the midstream bell without losing a life during the active surge.",
            "The ferryman lowers the oar and names the safe return rhythm."
        }, {
            "Ring the far-bank bell, then return the oar to its empty hook on the shore.",
            "Touch the bell and the hook landmarks in sequence in the same crossing.",
            "The boat waits at both banks for the remainder of the realm trial."
        }}},
        "Both shore landmarks are activated in order and no life is lost on the crossing.",
        "The oar contract resets if the player falls into the river before ringing the far bell.",
        "The ferryman stops demanding a fare and offers a warning about the next current.",
        "Reveal a safe crossing route and award a river token worth 400 points.",
        Trigger::NoLifeLost, Reward::RouteHint, 400
    },
    {
        "Asphodel: Ashen Orchard",
        "The Orchard's Last Green Shoot",
        "A root-bound gardener asks for a living sprout from the grove before ash covers it.",
        {{{
            "Follow the brief windbreak shadows instead of crossing the open ash basin.",
            "Reach the first root shrine without taking hazard damage.",
            "A sealed seed pod opens and marks a sheltered path between the trees."
        }, {
            "Carry the pod through the ember gusts without spending the orchard shield.",
            "The pod remains unbroken when the upper grove checkpoint is reached.",
            "The gardener's dry roots flower, showing a climbable branch to the ridge."
        }, {
            "Plant the shoot at the scorched tree beside the orchard's exit stone.",
            "Touch the tree after the pod is collected and before leaving the realm.",
            "Green leaves briefly reveal a hidden memory cache under the exit stone."
        }}},
        "The shoot is planted and the exit stone is reached with the seed memory recorded.",
        "The contract fails if the seed pod is abandoned or the tree is passed before planting.",
        "The gardener gives the player a living leaf and remembers the orchard's former shade.",
        "Grant one ember shield charge and add the orchard's lost season to the archive.",
        Trigger::TouchLandmark, Reward::Shield, 1
    },
    {
        "Duat: Hall of Weighing",
        "The Feather's Counterweight",
        "A silent scribe says one stolen truth is heavier than a hundred honest memories.",
        {{{
            "Find the scribe's two erased names among the painted scales and return each name.",
            "Touch both name tablets before approaching the central balance.",
            "The scales settle and a side passage opens behind the scribe's bench."
        }, {
            "Cross the passage without taking the offered coin from the false judge.",
            "Reach the second checkpoint while the coin remains untouched.",
            "The false judge's shadow separates from the body and blocks its attack lane."
        }, {
            "Stand on the light pan and let the feather settle before touching the verdict mark.",
            "Trigger the balance's full weighing animation before recording the verdict.",
            "The scribe writes the player's choice into the gate lintel."
        }}},
        "Both names are restored, the false coin is refused, and the verdict mark is reached.",
        "Taking the judge's coin ends the vow because the weighing can no longer be impartial.",
        "The scribe names the honest dead and opens a dialogue about judgment without fear.",
        "Record a judgment memory and grant a one-use ward against the hall's scale trap.",
        Trigger::ChooseMercy, Reward::MemoryEntry, 1
    },
    {
        "Osiris: Green Court",
        "The Gardener Beneath the Throne",
        "A court gardener asks you to restore the canal that once carried water to the dead.",
        {{{
            "Turn the three cracked sluice wheels in the order shown by the river mural.",
            "Each wheel state is recorded and the canal remains free of poison.",
            "Water reaches the first dry bed and a drowned path rises from the court floor."
        }, {
            "Use the raised path to carry a lotus bulb to the sealed eastern plot.",
            "Collect the bulb and reach the plot without dropping into the canal.",
            "The gardener opens the garden gate and calls the player by an old title."
        }, {
            "Plant the bulb, then return to the throne steps to witness its first bloom.",
            "The planted landmark and throne checkpoint are activated in this order.",
            "The court's dead begin to speak as neighbors instead of subjects."
        }}},
        "The canal flows, the lotus is planted, and its bloom is witnessed at the throne steps.",
        "The bulb withers if the player exits the court before returning to witness the bloom.",
        "The gardener offers a short blessing and a new line appears in the court's dialogue.",
        "Restore a small health cache at the next checkpoint and archive the court's memory.",
        Trigger::ReachCheckpoint, Reward::Health, 1
    },
    {
        "Yggdrasil: Root Bridge",
        "The Root That Refuses the Axe",
        "A root spirit asks you to reroute one broken bridge without cutting a living branch.",
        {{{
            "Listen for the root pulse and touch the three living knots beneath the bridge.",
            "The knots are touched in pulse order while the axe relic remains unused.",
            "A lower branch bends into a temporary platform across the chasm."
        }, {
            "Take the branch route and recover the fallen bark seal on the far root.",
            "Land on the marked root and collect its bark without taking fall damage.",
            "The bridge's roots tighten and stop swaying during the return crossing."
        }, {
            "Return the bark seal to the split trunk at the bridge's near end.",
            "Touch the split trunk with all three knot marks recorded.",
            "The root spirit anchors the route and leaves a seed-light on the trunk."
        }}},
        "Three knots and the bark seal are recorded with no living branch cut.",
        "Using the axe on a living root ends the contract and enrages the bridge spirit.",
        "The root spirit grants passage to the high branch and remembers the restraint shown.",
        "Create a safe bridge for one return trip and add the root spirit's testimony.",
        Trigger::FollowSafeRoute, Reward::SafeBridge, 1
    },
    {
        "Hel: Hall of Cold Names",
        "The Warmth Kept for Another",
        "A child shade asks for the last ember in your lantern to be carried to its mother.",
        {{{
            "Find the child at the cold-name arch and accept the ember without spending it.",
            "The ember marker follows the player after the child dialogue completes.",
            "The arch's frost recedes enough to expose a lower corridor."
        }, {
            "Cross the lower corridor while avoiding the frost vents and the sleeping guard.",
            "Reach the burial niche with the ember carrier state intact and no vent hit.",
            "The mother's name becomes visible on the niche wall."
        }, {
            "Set the ember beside the name and wait for the mother shade to answer.",
            "The niche interaction is completed and the answering dialogue is heard.",
            "Both shades walk together toward the hall exit and leave a warm footprint."
        }}},
        "The ember is placed at the niche and the mother shade's response is recorded.",
        "Spending the ember on a personal ward ends the contract before the family reunion.",
        "The reunited shades give the player a quiet passage through the next frost hall.",
        "Grant one cold ward and record the family names in the memory archive.",
        Trigger::AvoidHazard, Reward::HazardRelief, 1
    },
    {
        "Xibalba: House of Knives",
        "The Knife That Must Not Be Drawn",
        "A captive guide says the house's trap can be silenced by carrying its key unbloodied.",
        {{{
            "Read the knife rack's shadow and take the dull iron key from its hidden underside.",
            "Collect the key while no blade trap has struck the player.",
            "A row of blades folds inward and reveals a crawlspace through the wall."
        }, {
            "Carry the key through the crawlspace and follow the captive's tapping signal.",
            "Reach the signal alcove without activating a knife plate.",
            "The captive knocks twice; the maze door answers with a safe opening."
        }, {
            "Unlock the house's inner latch and leave the key in the guide's palm.",
            "Interact with the latch then the captive, without attacking the house guardian.",
            "The captive escapes and the knife racks remain folded for the exit route."
        }}},
        "The inner latch opens and the guide receives the key without a blade strike.",
        "The key becomes bloodied and the contract fails if a knife trap hits its carrier.",
        "The guide teaches a two-tap signal that reveals one hidden Xibalba passage.",
        "Silence one knife corridor and grant a hidden cache at the next checkpoint.",
        Trigger::AvoidDamage, Reward::HiddenCache, 1
    },
    {
        "Ashen Pass: Pilgrim's Stair",
        "The Bell for the Uncounted",
        "A nameless pilgrim asks that a bell be rung for every traveler erased by the storm.",
        {{{
            "Recover the bell clapper from the sheltered ledge below the first stair.",
            "Touch the clapper cache before the wind pushes the player from the ledge.",
            "The bell frame swings once and points toward a line of stone markers."
        }, {
            "Follow the markers and ring the bell at each of the three wind shelters.",
            "Each shelter bell event is recorded in ascending route order.",
            "The storm falls quiet around the marked path for a few seconds."
        }, {
            "Return to the pilgrim's cairn and ring the bell once for the unnamed dead.",
            "The cairn landmark is touched after all shelter bells are logged.",
            "A row of footprints crosses the pass beside the player's own tracks."
        }}},
        "All shelter bells and the final cairn ring are recorded before reaching the pass gate.",
        "Skipping a shelter breaks the sequence; the bell must be recovered again to retry.",
        "The pilgrim adds the lost travelers to the route map and walks beside the player.",
        "Reveal the next sheltered checkpoint and add a pilgrimage entry to the journal.",
        Trigger::TouchLandmark, Reward::RouteHint, 1
    },
    {
        "The Last Gate: Threshold of Names",
        "A Name Given Back",
        "The God of the Way offers one final memory if you speak the Wraith's first name aloud.",
        {{{
            "Gather the final memory shard and listen until the Wraith finishes its warning.",
            "The shard is collected and the warning dialogue reaches its last beat.",
            "A sealed sigil shows the first letter of the Wraith's forgotten name."
        }, {
            "Find the matching letters on the old gate stones and touch them in order.",
            "Each letter landmark is activated without choosing an ending at the threshold.",
            "The Wraith lowers its weapon and the God falls silent."
        }, {
            "Return to the Wraith and speak the complete name before choosing mercy or defiance.",
            "Name dialogue is selected while both ending options remain uncommitted.",
            "The Wraith answers with its mortal voice and opens a final memory scene."
        }}},
        "The full name is spoken, its memory scene completes, and an ending choice follows.",
        "Committing either ending before speaking the name closes this contract for the run.",
        "The Wraith acknowledges its former life and changes the final gate confrontation.",
        "Unlock the hidden name memory and reveal a distinct final dialogue branch.",
        Trigger::CollectAllMemories, Reward::AlternateEnding, 1
    }
}};

inline constexpr const PlayableContract& contract(int level) noexcept {
    const int index = level < 1 ? 0 : level > static_cast<int>(playableContracts.size())
        ? static_cast<int>(playableContracts.size()) - 1 : level - 1;
    return playableContracts[static_cast<std::size_t>(index)];
}

inline constexpr const RealmQuests& forLevel(int level) noexcept {
    const int index = level < 1 ? 0 : level > static_cast<int>(realms.size())
        ? static_cast<int>(realms.size()) - 1 : level - 1;
    return realms[static_cast<std::size_t>(index)];
}

inline constexpr const Vow& vow(int level, std::size_t slot) noexcept {
    const RealmQuests& record = forLevel(level);
    return record.vows[slot % record.vows.size()];
}

inline constexpr const Secret& secret(int level, std::size_t slot) noexcept {
    const RealmQuests& record = forLevel(level);
    return record.secrets[slot % record.secrets.size()];
}

} // namespace MythicQuestArchive
