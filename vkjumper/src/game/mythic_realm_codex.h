#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// Authored location data for the pilgrimage. These are game interpretations
// inspired by traditional stories, not claims that the traditions are identical.
namespace MythicCodex {

struct Landmark {
    std::string_view name;
    std::string_view silhouette;
    std::string_view clue;
};

struct RouteBeat {
    std::string_view name;
    std::string_view traversal;
    std::string_view threat;
    std::string_view tell;
    std::string_view counterplay;
};

struct Secret {
    std::string_view name;
    std::string_view discovery;
    std::string_view reward;
};

struct OptionalTrial {
    std::string_view vow;
    std::string_view condition;
    std::string_view consequence;
};

struct Realm {
    std::string_view name;
    std::string_view tradition;
    std::string_view arrival;
    std::string_view departure;
    std::array<Landmark, 3> landmarks;
    std::array<RouteBeat, 4> route;
    std::array<Secret, 2> secrets;
    OptionalTrial trial;
};

inline constexpr std::array<Realm, 10> realms{{
    {"Tartarus: Prison Gate", "Greek underworld traditions",
     "Bronze doors hang above a black gulf. The warden's bell sounds once as you arrive.",
     "The chained shade gives you a borrowed breath; the gate opens only to the living.",
     {{{"The Bronze Gate", "split lintel and chained uprights", "A broken halo marks the warden's exposed vow."},
       {"The Prison Walk", "narrow ledges beneath a barred wall", "The captive's lantern flickers when the guard turns away."},
       {"The Trial Arch", "a stone arch with a missing crown", "A pale seam points toward the hidden memory shard."}}},
     {{{"The Guard's Reach", "cross short ledges while the warden closes distance", "The guard plants both feet before a lunge", "Dust rises around its bronze greaves", "Step past the lunge, then strike during recovery"},
       {"The Falling Chain", "cross a moving span beneath a swinging chain", "The chain shadow crosses the landing first", "Its shadow reaches the next platform", "Wait for the chain to pass before jumping"},
       {"The Cinder Stair", "climb alternating safe and crumbling stones", "A cracked stone sheds sparks before falling", "The crack glows from edge to edge", "Leave it before the final spark"},
       {"The Prison Ring", "circle the warden on a broad fixed platform", "The warden tracks repeated jumps", "Its halo tilts toward your landing point", "Vary your landing and punish the long tell"}}},
     {{{"The Captive's Mark", "follow the blue lantern behind the prison bars", "a memory shard and a clue about the shade"},
       {"The Broken Manacle", "drop below the third ledge and return by the spring", "bonus points and the warden's old name"}}},
     {"Mercy for the chained", "Free the shade without letting the warden drive you from the prison walk", "The shade lends one fatality ward for this run."}},
    {"Styx: Broken Crossing", "Greek underworld traditions",
     "Black water moves below the causeway. No ferryman waits at this bank.",
     "The river keeps your reflection, but lets your body pass.",
     {{{"The Unmoored Pier", "tilted posts above dark water", "Three pale lights mark the stable stones."},
       {"The Coinless Ferry", "an empty boat caught between banks", "A coin lies beneath the boat, not aboard it."},
       {"The Silt Shrine", "a low altar half-buried at the waterline", "The safest route passes behind the altar."}}},
     {{{"The Moving Stones", "cross staggered platforms that drift sideways", "the current brightens beneath a returning stone", "a silver wake curls below it", "jump with the wake, not against it"},
       {"The Undertow", "climb while the river's wind pushes left", "loose ash streams against the wind", "particles reverse direction before a gust", "wait for the lull, then cross"},
       {"The Ferryman's Echo", "pass a wraith that intercepts grounded landings", "it pauses after every committed lunge", "its oar-shaped shadow points at the target", "bait the strike and change direction"},
       {"The Sunken Span", "use a spring to clear a low broken bridge", "the spring's rim glows before launch", "its light pulses twice", "jump on the second pulse"}}},
     {{{"The Unpaid Fare", "search the underside of the empty ferry", "a memory shard and a coin cache"},
       {"The Reed Signal", "stand on the three safe stones in order", "a temporary bridge over a dangerous gap"}}},
     {"Cross without a fall", "reach the far pier without touching the river or losing a life", "The ferryman's echo retreats and leaves a gem."}},
    {"Asphodel: Ember Road", "Greek underworld traditions",
     "Pale flowers grow through ash. The dead remember every footstep.",
     "A single living ember marks the road beyond the field.",
     {{{"The Ash Orchard", "charred trunks with pale blossoms", "Only the pale flowers survive a hot gust."},
       {"The Mourning Cairn", "a mound of stones bearing unnamed marks", "One fresh stone hides a warm seam."},
       {"The Ember Arch", "a low arch lit from within", "Its inner light dims when a safe path opens."}}},
     {{{"Cinder Wind", "cross tilting stones during a rising ash gust", "embers lift just before the gust", "the ash briefly streams upward", "wait under the arch until the gust passes"},
       {"The Flower Path", "follow the pale blossoms across broken ground", "red blossoms crumble after one landing", "their petals fall on contact", "land only on pale flowers"},
       {"The Mourner", "an ashen stalker follows but pauses at cairns", "it lowers its head before it charges", "the flowers around it bend inward", "use the pause to gain distance"},
       {"The Last Ember", "carry momentum across a narrow spring jump", "the ember dims near the edge", "its glow sharpens at the center of the safe zone", "launch at full brightness"}}},
     {{{"The Name Beneath Ash", "clear ash from the fresh stone at the cairn", "a memory shard and a rescued name"},
       {"The Pale Bloom", "reach the blossom above the tallest broken trunk", "an extra life and a quiet route marker"}}},
     {"Leave no flower crushed", "cross the orchard using only stable pale-flower stones", "The field opens a shortcut and awards a gem."}},
    {"Duat: Sunken Portal", "Ancient Egyptian afterlife traditions",
     "A starless river winds through the Duat. A sealed portal waits below the scales.",
     "The portal opens when the shades' pursuit is broken.",
     {{{"The Night Boat", "a narrow boat silhouette beneath a star disk", "The safe landing is aligned with the disk's center."},
       {"The Reed Hall", "paired pillars and a low lintel", "A faint feather mark identifies the true doorway."},
       {"The Sunken Portal", "a dark frame with a gold center glyph", "The glyph brightens when nearby shades are defeated."}}},
     {{{"The Night Passage", "cross moving platforms as the camera climbs", "a shade's projectile follows your previous height", "the projectile pauses before correcting", "change height after it commits"},
       {"The Feather Scale", "balance on a tilting platform before jumping", "the scale tips toward the heavier side", "its beam settles just before the tilt", "jump while the beam is level"},
       {"The Boatman Shade", "evade a ranged enemy across a narrow water gap", "the shade raises its hand before firing", "a green spark forms at its palm", "break line of sight behind the portal stone"},
       {"The Gate of Night", "reach the portal after meeting both level goals", "the portal rejects an unfinished vow", "its center glyph stays dark", "complete the kill and score goals first"}}},
     {{{"The Feather Record", "find the small feather at the far edge of the Reed Hall", "a memory shard and a clue to the portal"},
       {"The Boat's Shadow", "drop to the underside of the Night Boat and return", "a cache of gems and a safe landing marker"}}},
     {"Carry the feather unbroken", "reach the portal without taking a hit after touching the scale", "The Duat lowers incoming hazard pressure for the final ascent."}},
    {"Osiris: Frost Hall", "Ancient Egyptian afterlife traditions",
     "The weighing hall is silent. Frost creeps over the stone scales.",
     "The balanced heart is released to the next branch of the world tree.",
     {{{"The Hall of Two Truths", "paired columns under a blue-white roof", "The right-hand column bears the living route."},
       {"The Frozen Scale", "a broad tilting beam rimed with frost", "The beam is safest when its center glows."},
       {"The Reed Court", "a court of reeds surrounding a clear pool", "A gem's light reflects only in the still pool."}}},
     {{{"The Frost Beam", "cross the tilting beam before the ice shifts", "a spiderweb crack spreads before the tilt", "the crack reaches the far edge last", "jump before it reaches the edge"},
       {"The Heart's Weight", "avoid a bulwark that guards the center platform", "the bulwark's armor flashes before a charge", "its shoulder dips before the rush", "step aside and strike its exposed side"},
       {"The Cold Breath", "climb through periodic gusts of frost", "mist gathers at platform height first", "the mist turns blue at peak force", "wait above the mist or use the lull"},
       {"The Scale's Verdict", "reach the destination only after both level goals", "a dark scale means the test is incomplete", "a gold line appears when each goal is met", "check the kill and point markers"}}},
     {{{"The Unweighted Feather", "search the pool after the frost gust", "a memory shard and a clue about Yggdrasil"},
       {"The Quiet Offering", "leave the gem on the small altar by the left column", "a restorative power-up appears on the return route"}}},
     {"Do not break the still pool", "cross the Reed Court without landing in the clear pool", "The hall awards a hidden cache and a short shield."}},
    {"Yggdrasil: Roots of the World", "Norse cosmological traditions",
     "Roots bridge worlds overhead. Their motion makes a road that is never still.",
     "A root carries your memory upward, toward the bridge to Hel.",
     {{{"The Well of Urðr", "a round dark well among three roots", "The root that bends toward the well is safe to follow."},
       {"The Root Bridge", "a branching trunk over a deep void", "A branch sways before it can bear weight."},
       {"The Norn's Loom", "three crossing threads above a checkpoint", "One thread repeats the rhythm of the platforms."}}},
     {{{"The Swaying Root", "cross a tilting trunk between two fixed branches", "the outer bark lifts before the trunk turns", "moss peels from the side that will rise", "move toward the lower side before jumping"},
       {"The Norn's Thread", "read three platform pulses to find the stable beat", "the false pulse is shorter", "a white spark holds longer on the safe beat", "wait for the long pulse"},
       {"The Root Wraith", "evade a wraith that predicts repeated jumps", "it watches the last two landings", "its eyes track the predicted landing", "change rhythm and punish its recovery"},
       {"The Well's Edge", "collect the memory shard without dropping into the well", "the shard's glow reflects in the water", "the reflection moves before the gem", "use the reflection to time the leap"}}},
     {{{"The Three Runes", "find one rune on each branch of the root bridge", "a memory shard and a Norn's warning"},
       {"The Well's Reflection", "touch the reflected star at the well's rim", "a hidden spring and a safe climb"}}},
     {"Follow the long pulse", "cross the Norn's Loom only during its stable rhythm", "The Norns reveal the next safe-platform sequence."}},
    {"Hel: Blinking Bridge", "Norse underworld traditions",
     "Mist erases the bridge behind you. Hel's dead follow the last sound they heard.",
     "The bridge remains visible long enough for one final crossing.",
     {{{"Gjöll's Bank", "a pale river bank under blue fog", "The dry stones cast no reflection."},
       {"The Gold-roofed Hall", "a distant roofline split by mist", "A warm window marks a hidden landing."},
       {"The Vanishing Bridge", "stepped stones that blink out of view", "A stone's shadow remains after its surface fades."}}},
     {{{"The Vanishing Step", "cross blinking platforms by following their shadows", "a stone fades after its edge glows", "the shadow stays for one beat", "jump while the shadow remains"},
       {"The Silent Dead", "pass a stalking enemy that reacts to nearby movement", "it turns toward your last landing", "its veil pulls toward the sound", "move after it turns away"},
       {"The Cold Current", "climb against a gust from the river Gjöll", "mist thickens before a push", "the current ripples along the lowest edge", "climb above it or wait for calm"},
       {"The Hall's Window", "reach a warm window before the bridge vanishes", "the window dims as the timer runs", "its gold trim flashes near the deadline", "take the direct route instead of circling"}}},
     {{{"The Silent Bell", "find the bell where the bridge's shadow outlasts its stone", "a memory shard and a silent route cue"},
       {"The Gold Window", "reach the lit window without touching the river bank", "a chest containing a power-up"}}},
     {"Walk without a second landing", "cross the vanishing bridge with no repeated platform landing", "The dead stop pursuing and reveal a shortcut."}},
    {"Xibalba: House of Trials", "Maya K'iche' Popol Vuh traditions",
     "The road descends through the houses of trial. The lords expect fear to make you hurry.",
     "The final door opens when you survive the trial and carry its lesson out.",
     {{{"The Council House", "stepped stone rising above a black court", "The low stair is safer than the high wall."},
       {"The House of Dark", "a doorway that swallows nearby light", "A red spark marks the exit, not the entrance."},
       {"The Bat House", "a vaulted roof with a narrow lower path", "The bats turn before a gust crosses the vault."}}},
     {{{"The House of Dark", "navigate spike platforms through alternating light", "the next safe stone glows before darkness falls", "its glow begins at the outside edge", "jump when the whole stone lights"},
       {"The House of Cold", "cross a frozen slope without losing momentum", "the ice sheen shifts before a slide", "a thin white line points downhill", "countersteer before the line reaches your feet"},
       {"The Bat House", "avoid a diving threat beneath the vaulted roof", "a flock scatters before the dive", "the empty space below it is the attack lane", "move out of that lane, then advance"},
       {"The Lords' Court", "face the Wraith's unbound phase on a spike-lined arena", "the Wraith keeps a longer windup after its armor breaks", "a red flare marks the strike path", "dodge the lane and punish the long recovery"}}},
     {{{"The Lords' Mark", "find the carved mark below the first safe stair", "a memory shard and a clue to the last gate"},
       {"The Bat's Silence", "cross the vault without triggering a dive", "a hidden cache and the lords' respect"}}},
     {"Master the House of Dark", "cross every blinking stone during its full-light window", "The lords withdraw their dead from the next crossing."}},
    {"The Ashen Pass", "cross-cultural underworld pilgrimage motif",
     "The ash front has swallowed the road. Something hunts in the wall of dust.",
     "The storm breaks behind you; only the last gate remains.",
     {{{"The Cinder Pass", "two black ridges with a red horizon between them", "The pale ridge marks a route above the ash."},
       {"The Listening Cairn", "a cairn that vibrates before the storm arrives", "Its stones hum in a rising sequence."},
       {"The Red Horizon", "a thin line of fire behind a dark veil", "The veil moves faster near the destination."}}},
     {{{"The Ash Front", "outclimb a pursuing wall of ash", "the wall brightens before it gains speed", "embers rise in a vertical line", "keep climbing and use the checkpoint"},
       {"The Listening Cairn", "read the vibration to choose a route", "the wrong stones hum out of order", "the safe route hums low to high", "follow the rising sequence"},
       {"The Pursuer's Shadow", "evade a Wraith that has learned your jumping habit", "its second phase reads grounded landings", "the unbound halo burns gold before its tell", "vary your jumps and punish its recovery"},
       {"The Last Ascent", "chain a spring and moving platform before the ash arrives", "the spring dims as the front nears", "the final pulse is bright but brief", "launch on the last pulse"}}},
     {{{"The Cairn's Name", "touch the warm stone at the center of the listening cairn", "a memory shard and a clear reading of the storm"},
       {"The Pale Ridge", "take the high route without touching the red horizon", "a life-saving power-up and a scenic overlook"}}},
     {"Leave the storm behind", "reach the destination without taking damage from the ash front", "The storm breaks early, leaving an extra life."}},
    {"The Last Gate", "the campaign's converging mythic threshold",
     "The God of the Way no longer speaks in riddles. The Wraith waits at the sealed gate.",
     "The gate opens onto a road that can be chosen, not merely endured.",
     {{{"The Unnamed Threshold", "a gate built from fragments of every prior realm", "Each fragment glows when its memory is recovered."},
       {"The Wraith's Ring", "a broad arena marked by ten broken sigils", "The sigils light in the order of your recovered memories."},
       {"The Open Road", "a sunrise beyond the gate", "The road bends toward the player's chosen vow."}}},
     {{{"The Ten Memories", "bring the realm shards to the Wraith's ring", "the gate's sigils light for each memory held" ,"a missing sigil stays dark", "collect the optional shards across the pilgrimage"},
       {"The Unbound Hunt", "survive the Wraith's second phase", "it predicts habits but commits to a long tell", "the red lane marks its target", "break the prediction and strike during recovery"},
       {"The Broken Oath", "choose whether to bind or release the pursuing shade", "the shade lowers its weapon before the choice", "its gold eye dims if you choose release", "read the final line before confirming"},
       {"The Open Road", "reach the gate after choosing your final vow", "a closed memory archive leaves one route veiled", "the archive glows when complete", "return for any missing realm shard"}}},
     {{{"The Gate's Missing Piece", "search the ring for the sigil matching the oldest shard", "a final memory and the Wraith's true name"},
       {"The Road Unchosen", "return to the gate after the first ending", "an alternate vow and a new route"}}},
     {"Keep or release the hunt", "collect the ten memories, then choose the Wraith's fate", "The ending changes the God and shade's final words."}}
}};

inline constexpr const Realm& at(int level) noexcept {
    const int index = level < 1 ? 0 : level > static_cast<int>(realms.size())
        ? static_cast<int>(realms.size()) - 1 : level - 1;
    return realms[static_cast<std::size_t>(index)];
}

} // namespace MythicCodex
