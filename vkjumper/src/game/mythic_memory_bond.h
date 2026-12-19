#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// A small stateful companion model. The shade's trust changes as the traveller
// protects its memories, and each realm gives that change a local voice.
namespace MythicMemoryBond {

enum class Event : unsigned char { ShadeFreed, RelicRecovered, WraithDefeated, Respawned, Count };
enum class State : unsigned char { Distant, Listening, Bound };

struct Reaction {
    std::string_view line;
    std::string_view behavior;
};
struct Realm {
    std::string_view name;
    std::array<std::array<Reaction, 3>, static_cast<std::size_t>(Event::Count)> reactions;
};
struct Bond {
    unsigned char trust = 0;
    unsigned char memories = 0;
    bool shadeFreed = false;
};

inline constexpr std::array<Realm, 10> realms = [] {
    std::array<Realm, 10> authored{};
    authored[0].name = "Tartarus";
    authored[0].reactions[0][0] = Reaction{"The chain is open. I will lend one breath, then choose my distance.", "hover beside the first checkpoint"};
    authored[0].reactions[1][0] = Reaction{"This seal remembers the lock before it learned to hurt.", "circle the shard once and settle near the route"};
    authored[0].reactions[2][0] = Reaction{"You broke the keeper's pattern. I can look at you now.", "face the player instead of the warden"};
    authored[0].reactions[3][0] = Reaction{"I heard you return through the stone. The chain did not close.", "reform at the checkpoint and wait"};
    authored[0].reactions[0][1] = Reaction{"A name is not a promise.", "remain beyond the player's lantern"};
    authored[0].reactions[1][1] = Reaction{"You carried the memory without asking what it cost.", "follow at a cautious distance"};
    authored[0].reactions[2][1] = Reaction{"The light knows your hands now.", "keep pace beside the player"};
    authored[0].reactions[3][1] = Reaction{"I heard the chain loosen when you fell. It did not close.", "reform beside the nearest prison seal"};
    authored[0].reactions[0][2] = Reaction{"I will stay until the next gate. Do not call it forgiveness.", "guard the player's landing"};
    authored[0].reactions[1][2] = Reaction{"We remember the same door differently.", "turn toward incoming threats"};
    authored[0].reactions[2][2] = Reaction{"I will carry this breath with you.", "trail close and pulse at danger"};
    authored[0].reactions[3][2] = Reaction{"I heard the chain loosen when you fell. It did not close.", "reform beside the closest prison seal"};
    authored[1].name = "Styx";
    authored[1].reactions[0][0] = Reaction{"The river let me go. I will not promise it will do so twice.", "float over dry stones"};
    authored[1].reactions[1][0] = Reaction{"The crossing is written in water, not coin.", "trace the ripple around the relic"};
    authored[1].reactions[2][0] = Reaction{"You crossed without paying for another soul.", "watch the current behind the player"};
    authored[1].reactions[3][0] = Reaction{"The current returned you. I heard your name in it.", "reform from a backward ripple"};
    authored[1].reactions[0][1] = Reaction{"I am still learning which bank is yours.", "hold to the far edge of the screen"};
    authored[1].reactions[1][1] = Reaction{"The river kept your direction.", "follow the wake at mid distance"};
    authored[1].reactions[2][1] = Reaction{"I know the sound of your step on wet stone.", "match the player's pace"};
    authored[1].reactions[3][1] = Reaction{"The current returned your name before it returned your feet.", "reform from the closest dry bank"};
    authored[1].reactions[0][2] = Reaction{"I will not drift away while the current turns.", "mark stable stones with a soft pulse"};
    authored[1].reactions[1][2] = Reaction{"The crossing belongs to both of us now.", "sweep beside the player at each landing"};
    authored[1].reactions[2][2] = Reaction{"If the river takes you, I will call you back.", "hover over the safest nearby platform"};
    authored[1].reactions[3][2] = Reaction{"The current brought your name before it brought your feet.", "reform from the closest dry bank"};
    authored[2].name = "Asphodel";
    authored[2].reactions[0][0] = Reaction{"The ash has covered my footprints. I can make another.", "rise above the flower line"};
    authored[2].reactions[1][0] = Reaction{"Someone's last thought survived the fire.", "warm the relic with a slow orbit"};
    authored[2].reactions[2][0] = Reaction{"The flowers heard the Wraith fall silent.", "turn toward the pale blossoms"};
    authored[2].reactions[3][0] = Reaction{"A place among the flowers was kept for you.", "reform from the nearest pale bloom"};
    authored[2].reactions[0][1] = Reaction{"Do not mistake a flower for a home.", "stay behind the ash veil"};
    authored[2].reactions[1][1] = Reaction{"You gave the dead a name again.", "follow the path of pale blooms"};
    authored[2].reactions[2][1] = Reaction{"I can remember the rain beside you.", "keep close in the warm light"};
    authored[2].reactions[3][1] = Reaction{"The flowers held your place while the ash passed over.", "rise from the nearest pale bloom"};
    authored[2].reactions[0][2] = Reaction{"I will keep one flower lit until we leave.", "mark safe landings with a pale glow"};
    authored[2].reactions[1][2] = Reaction{"Your memory and mine have the same color now.", "circle the player once at each checkpoint"};
    authored[2].reactions[2][2] = Reaction{"We can carry a garden through this ash.", "scatter small embers along the route"};
    authored[2].reactions[3][2] = Reaction{"The flowers held your place while the ash passed over.", "rise from the closest pale bloom"};
    authored[3].name = "Duat";
    authored[3].reactions[0][0] = Reaction{"The night has let me pass its first gate.", "hover below the star disk"};
    authored[3].reactions[1][0] = Reaction{"The ledger records a passage, not a verdict.", "reflect the shard in a brief gold glint"};
    authored[3].reactions[2][0] = Reaction{"The gatekeeper cannot count us separately now.", "watch the second gate behind the player"};
    authored[3].reactions[3][0] = Reaction{"Your name returned beneath the same star.", "reform under the checkpoint constellation"};
    authored[3].reactions[0][1] = Reaction{"I cannot tell whether the lantern is guiding us.", "stay beyond the lit bank"};
    authored[3].reactions[1][1] = Reaction{"You carried the record through the dark.", "follow the star's reflected route"};
    authored[3].reactions[2][1] = Reaction{"The night knows both our names.", "keep near the lantern bearer"};
    authored[3].reactions[3][1] = Reaction{"The night ledger kept your entry open.", "reform beneath the last aligned star"};
    authored[3].reactions[0][2] = Reaction{"I will hold the lantern while you cross.", "light the next safe stone"};
    authored[3].reactions[1][2] = Reaction{"I can be a guide without choosing for you.", "point toward open platforms"};
    authored[3].reactions[2][2] = Reaction{"The ledger has room for both our stories.", "reveal the safe bank before each jump"};
    authored[3].reactions[3][2] = Reaction{"The night ledger kept your entry open.", "reform beneath the last aligned star"};
    authored[4].name = "Osiris Hall";
    authored[4].reactions[0][0] = Reaction{"The scales did not weigh my choice for me.", "hover outside the balance beam"};
    authored[4].reactions[1][0] = Reaction{"This memory is heavy. It is not a sentence.", "glow beside the scale's lighter pan"};
    authored[4].reactions[2][0] = Reaction{"The judge has heard a truth it cannot measure.", "face the broken scale"};
    authored[4].reactions[3][0] = Reaction{"The hall returned you without a verdict.", "reform beside the balanced checkpoint"};
    authored[4].reactions[0][1] = Reaction{"I will not ask the scale to decide my trust.", "keep beyond the beam's shadow"};
    authored[4].reactions[1][1] = Reaction{"You carried the memory without calling it guilt.", "follow the unweighted pan"};
    authored[4].reactions[2][1] = Reaction{"Your truth did not make mine smaller.", "walk beside the player"};
    authored[4].reactions[3][1] = Reaction{"The hall returned you without weighing the fall.", "appear at the checkpoint beam"};
    authored[4].reactions[0][2] = Reaction{"The balance can hold us both for a moment.", "stabilize near safe platforms"};
    authored[4].reactions[1][2] = Reaction{"We leave the hall without a verdict.", "tilt toward the open route"};
    authored[4].reactions[2][2] = Reaction{"I choose to walk with you, not because you were judged.", "guard the next landing"};
    authored[4].reactions[3][2] = Reaction{"The hall brought you without weighing the fall.", "appear at the checkpoint beam"};
    authored[5].name = "Yggdrasil";
    authored[5].reactions[0][0] = Reaction{"The root let go. There are other worlds to touch.", "cling briefly to a low branch"};
    authored[5].reactions[1][0] = Reaction{"A small memory has taken root.", "grow a green pulse from the shard"};
    authored[5].reactions[2][0] = Reaction{"The Wraith's shadow no longer reaches this branch.", "turn toward the well of memory"};
    authored[5].reactions[3][0] = Reaction{"The root remembered your weight and lifted you.", "reform at the nearest branch junction"};
    authored[5].reactions[0][1] = Reaction{"A root can hold without becoming a chain.", "stay on a separate branch"};
    authored[5].reactions[1][1] = Reaction{"You let the memory grow at its own pace.", "follow the new shoot"};
    authored[5].reactions[2][1] = Reaction{"I trust the branch beneath your feet.", "travel on the same root"};
    authored[5].reactions[3][1] = Reaction{"The root knew your weight before you landed.", "grow back from a nearby root junction"};
    authored[5].reactions[0][2] = Reaction{"I will tend the branch behind us.", "leave a faint glow on safe roots"};
    authored[5].reactions[1][2] = Reaction{"Our stories have grown through the same bark.", "pulse across nearby roots"};
    authored[5].reactions[2][2] = Reaction{"The tree bears witness for both of us.", "point toward the next living branch"};
    authored[5].reactions[3][2] = Reaction{"The root knew your weight before you landed.", "grow back from a nearby root junction"};
    authored[6].name = "Hel";
    authored[6].reactions[0][0] = Reaction{"The mist did not keep me. I can choose where to walk.", "hover inside a narrow clear pocket"};
    authored[6].reactions[1][0] = Reaction{"The echo stayed after the stone vanished.", "hold the relic's shadow a beat longer"};
    authored[6].reactions[2][0] = Reaction{"The Wraith cannot follow every voice through this fog.", "reveal the safe rail"};
    authored[6].reactions[3][0] = Reaction{"The last stone held its shape for you.", "reform from a clear pocket in the mist"};
    authored[6].reactions[0][1] = Reaction{"I am not ready to follow every light.", "keep to the rear of the route"};
    authored[6].reactions[1][1] = Reaction{"You held the echo where I could hear it.", "trail toward the shard's afterimage"};
    authored[6].reactions[2][1] = Reaction{"I trust the silence between the fog banks.", "travel within the clear lane"};
    authored[6].reactions[3][1] = Reaction{"The fog opened where your echo stopped.", "reform within the nearest clear pocket"};
    authored[6].reactions[0][2] = Reaction{"I will keep one window clear for you.", "part fog above safe stones"};
    authored[6].reactions[1][2] = Reaction{"Your return has a sound I know.", "mark the checkpoint with a soft lantern"};
    authored[6].reactions[2][2] = Reaction{"We will cross the vanishing bridge together.", "show the safe rail before a leap"};
    authored[6].reactions[3][2] = Reaction{"The fog opened where your echo stopped.", "reform within the closest clear pocket"};
    authored[7].name = "Xibalba";
    authored[7].reactions[0][0] = Reaction{"The trial released me. I still remember the door.", "wait beyond the spike shadow"};
    authored[7].reactions[1][0] = Reaction{"This stone remembers a hand that did not surrender.", "pulse above the safe route"};
    authored[7].reactions[2][0] = Reaction{"The trial can no longer speak in the Wraith's voice.", "face the gate's second sigil"};
    authored[7].reactions[3][0] = Reaction{"The dark returned you to the last named stone.", "reform near the checkpoint rune"};
    authored[7].reactions[0][1] = Reaction{"I do not trust a road because it is quiet.", "stay behind the first warning mark"};
    authored[7].reactions[1][1] = Reaction{"You kept the memory out of the trial's hands.", "follow the lit stone sequence"};
    authored[7].reactions[2][1] = Reaction{"I will believe the safe route you chose.", "move beside the player"};
    authored[7].reactions[3][1] = Reaction{"The trial stone kept one answer for your return.", "re-form at the last named rune"};
    authored[7].reactions[0][2] = Reaction{"I will watch the spikes while you climb.", "mark the next safe landing"};
    authored[7].reactions[1][2] = Reaction{"We survived the trial without becoming its keepers.", "pulse in answer to a cleared hazard"};
    authored[7].reactions[2][2] = Reaction{"The road has room for us both.", "warn of the next spike field"};
    authored[7].reactions[3][2] = Reaction{"The trial stone kept one answer for your return.", "re-form at the last named rune"};
    authored[8].name = "The Ashen Pass";
    authored[8].reactions[0][0] = Reaction{"The front closed behind me. I will keep moving.", "hover ahead of the ash curtain"};
    authored[8].reactions[1][0] = Reaction{"The verse survived the storm.", "shelter the relic from the gust"};
    authored[8].reactions[2][0] = Reaction{"The pursuer lost the path through the ash.", "face the receding front"};
    authored[8].reactions[3][0] = Reaction{"The checkpoint held when the storm turned.", "reform on the upwind side"};
    authored[8].reactions[0][1] = Reaction{"I cannot stay where the ash is falling.", "keep several platforms ahead"};
    authored[8].reactions[1][1] = Reaction{"You kept the old verse out of the storm.", "follow the windward trail"};
    authored[8].reactions[2][1] = Reaction{"I know you will not leave me behind the front.", "stay at the player's shoulder"};
    authored[8].reactions[3][1] = Reaction{"The wind carried your name ahead of the ash front.", "return on the upwind side of the route"};
    authored[8].reactions[0][2] = Reaction{"I will point to the windward stones.", "mark high ground before gusts"};
    authored[8].reactions[1][2] = Reaction{"We can outrun a story that tries to erase us.", "hold a steady pace with the player"};
    authored[8].reactions[2][2] = Reaction{"The front will not separate our names.", "warn before the ash surge"};
    authored[8].reactions[3][2] = Reaction{"The wind carried your name ahead of the ash front.", "return on the upwind side of the route"};
    authored[9].name = "The Last Gate";
    authored[9].reactions[0][0] = Reaction{"The last gate opened. I have not chosen what comes next.", "hover at the threshold, leaving room"};
    authored[9].reactions[1][0] = Reaction{"The first memory returned whole.", "gather the realm lights around the shard"};
    authored[9].reactions[2][0] = Reaction{"You changed your pattern. The Wraith could not hold it.", "stand between the player and the dark"};
    authored[9].reactions[3][0] = Reaction{"You came back with every name still carried.", "reform beneath the final sigil"};
    authored[9].reactions[0][1] = Reaction{"I will not promise to cross the gate.", "remain at the threshold"};
    authored[9].reactions[1][1] = Reaction{"You carried every voice without claiming it.", "follow at a respectful distance"};
    authored[9].reactions[2][1] = Reaction{"I trust you with the choice, not its answer.", "face the open gate"};
    authored[9].reactions[3][1] = Reaction{"Every name came back with you through the final stone.", "re-form under the threshold sigil"};
    authored[9].reactions[0][2] = Reaction{"I can stay here and still be free.", "keep the threshold lit"};
    authored[9].reactions[1][2] = Reaction{"We kept the names together.", "gather lights into a calm orbit"};
    authored[9].reactions[2][2] = Reaction{"Whatever you choose, I will remember that it was yours.", "wait beside the selected path"};
    authored[9].reactions[3][2] = Reaction{"Every name came back with you through the final stone.", "re-form under the threshold sigil"};
    return authored;
}();
inline constexpr const Realm& forRealm(int level) noexcept {
    const int index = level < 1 ? 0 : level > static_cast<int>(realms.size())
        ? static_cast<int>(realms.size()) - 1 : level - 1;
    return realms[static_cast<std::size_t>(index)];
}

inline constexpr State state(const Bond& bond) noexcept {
    return bond.trust < 2 ? State::Distant : bond.trust < 5 ? State::Listening : State::Bound;
}

inline constexpr const Reaction& reaction(int level, const Bond& bond, Event event) noexcept {
    return forRealm(level).reactions[static_cast<std::size_t>(event)]
                                     [static_cast<std::size_t>(state(bond))];
}

inline constexpr void record(Bond& bond, Event event) noexcept {
    switch (event) {
    case Event::ShadeFreed:
        bond.shadeFreed = true;
        bond.trust = static_cast<unsigned char>(bond.trust < 3 ? 3 : bond.trust);
        break;
    case Event::RelicRecovered:
        if (bond.memories < 10) ++bond.memories;
        if (bond.trust < 9) ++bond.trust;
        break;
    case Event::WraithDefeated:
        if (bond.trust < 9) bond.trust = static_cast<unsigned char>(bond.trust + 2);
        break;
    case Event::Respawned:
        if (bond.shadeFreed && bond.trust < 9) ++bond.trust;
        break;
    case Event::Count:
        break;
    }
}

inline constexpr std::string_view stateName(State value) noexcept {
    switch (value) {
    case State::Distant: return "Distant";
    case State::Listening: return "Listening";
    case State::Bound: return "Bound";
    }
    return "Unknown";
}

} // namespace MythicMemoryBond
