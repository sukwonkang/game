#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// Final threshold outcomes. These are authored responses to the ten memories
// gathered along the pilgrimage; callers may select a vow and render its
// immediate witness line plus the accumulated realm callbacks.
namespace MythicEnding {

enum class Choice : unsigned char { CarryAll, ReturnOne, ReleaseTheRecord };
enum class Witness : unsigned char { Shade, Wraith, Keeper, Chorus };

struct RealmMemory {
    std::string_view realm;
    std::string_view carried;
    std::string_view returned;
    std::string_view released;
};

struct Outcome {
    Choice choice;
    Witness witness;
    std::string_view title;
    std::string_view prompt;
    std::string_view immediateLine;
    std::string_view consequence;
    std::string_view epilogue;
};

inline constexpr std::array<Outcome, 3> outcomes{{
    {Choice::CarryAll, Witness::Shade, "Carry every name",
     "Keep all ten memories and leave the gate open behind you.",
     "I will walk with the whole of it, even when the road grows heavy.",
     "The recovered voices remain in the pilgrim's journal; the shade follows beyond the threshold.",
     "The gate stays open. In every realm, one pale lantern marks the road home."},
    {Choice::ReturnOne, Witness::Wraith, "Return one memory",
     "Choose one realm's memory and place it back in the keeping of its dead.",
     "You give something back without asking the dead to call it forgiveness.",
     "The selected realm answers with a new final line; the Wraith keeps the returned name.",
     "The threshold closes gently. A single unlit seal remains for the name you returned."},
    {Choice::ReleaseTheRecord, Witness::Keeper, "Release the record",
     "Let the archive go. No realm will own the story after this.",
     "Then let the living remember badly, and honestly, in their own words.",
     "The archive fades from the journal; the shade and Wraith part without a keeper.",
     "The gate becomes an ordinary road. Nothing is sealed, and nothing is promised."}
}};

inline constexpr std::array<RealmMemory, 10> memories{{
    {"Tartarus", "The freed shade keeps the prisoner's name alive.", "The name returns to the bronze cell, spoken without a chain.", "The first seal opens; no keeper can claim the prisoner's name."},
    {"Styx", "The river carries every crossing without taking a fare.", "One name is set on the far bank for the ferryman to guard.", "The current runs clear; passage belongs to whoever crosses."},
    {"Asphodel", "The pale flowers keep each voice among the ash.", "One voice returns to the field where it first fell silent.", "The flowers release their names to the wind and bloom unclaimed."},
    {"Duat", "The night ledger travels with the pilgrim, still unfinished.", "One entry is restored to the gate beneath the western star.", "The ledger dissolves; no guide can use it to judge a soul."},
    {"Osiris Hall", "The scales record the journey without naming it innocent.", "One memory is weighed again, with no verdict attached.", "The scales are left level and empty; the hall gives no sentence."},
    {"Yggdrasil", "Every memory takes root along the branch between worlds.", "One root is replanted beside the well that first remembered it.", "The roots loosen their hold and let each world tell its own story."},
    {"Hel", "The shade carries the echo through the vanishing bridge.", "One echo is returned to the stone that held its last breath.", "The mist parts once, then closes without keeping anyone behind."},
    {"Xibalba", "The trial's names remain witness to the route you chose.", "One name is returned to the house that first called it.", "The trial stones fall quiet; no keeper inherits their answers."},
    {"The Ashen Pass", "The verse travels with you beyond the closing front.", "One line is returned to the ridge where the storm began.", "The ash settles, carrying no record of who outran it."},
    {"The Last Gate", "The Wraith walks beside the memories it once hunted.", "The Wraith keeps one name and releases its pursuit.", "The final lock opens without a keeper or a record."}
}};

inline constexpr const Outcome& outcome(Choice choice) noexcept {
    const auto index = static_cast<std::size_t>(choice);
    return outcomes[index < outcomes.size() ? index : 0];
}

inline constexpr const RealmMemory& memory(int level) noexcept {
    const int index = level < 1 ? 0 : level > static_cast<int>(memories.size())
        ? static_cast<int>(memories.size()) - 1 : level - 1;
    return memories[static_cast<std::size_t>(index)];
}

inline constexpr std::string_view callback(int level, Choice choice) noexcept {
    const RealmMemory& record = memory(level);
    switch (choice) {
    case Choice::CarryAll: return record.carried;
    case Choice::ReturnOne: return record.returned;
    case Choice::ReleaseTheRecord: return record.released;
    }
    return record.carried;
}

inline constexpr std::string_view witnessName(Witness witness) noexcept {
    switch (witness) {
    case Witness::Shade: return "THE SHADE";
    case Witness::Wraith: return "THE WRAITH";
    case Witness::Keeper: return "THE KEEPER";
    case Witness::Chorus: return "THE CHORUS";
    }
    return "THE WAY";
}

} // namespace MythicEnding
