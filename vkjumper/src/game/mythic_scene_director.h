#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// Authored scene direction for campaign moments. A director record is a cue,
// not a scripted cutscene: callers can use its priority/cooldown to decide
// whether a voice, visual pulse, or short pause is appropriate.
namespace MythicScene {

enum class Trigger : unsigned char {
    Arrival, Checkpoint, Omen, ShadeRescue, ShardFound,
    WraithPhase, DeathReturn, GateLocked, GateOpened
};
enum class Speaker : unsigned char { Wayfarer, Shade, Warden, Wraith, Chorus };
enum class Mood : unsigned char { Solemn, Foreboding, Defiant, Tender, Triumphant, Uncertain };
enum class VisualCue : unsigned char {
    None, HaloPulse, WaterRipple, EmberRise, StarDisk, ScaleTilt,
    RootGlow, FogPart, RedGust, SigilSequence, MemoryFlare
};

struct Cue {
    Trigger trigger;
    Speaker speaker;
    Mood mood;
    VisualCue visual;
    std::string_view line;
    std::string_view cameraNote;
    float cooldownSeconds;
    unsigned char priority;
};

struct RealmScenes {
    std::string_view realm;
    std::array<Cue, 9> cues;
};

// A caller reports a world event and its facts. The director does not own the
// simulation; it converts those facts into a cue decision. Keeping the facts
// explicit lets platforming/combat systems share the same authored rules.
enum class EventKind : unsigned char {
    LevelEntered, SafeSurfaceReached, ThreatTelegraph, CompanionReleased,
    RelicCollected, BossTransition, PlayerRespawned, ExitInspected,
    ExitActivated
};

struct EventFacts {
    EventKind kind{};
    int level{1};
    unsigned char objectiveCount{};
    unsigned char objectiveRequired{};
    unsigned char rescuedCount{};
    bool firstVisit{};
    bool inCombat{};
    bool playerCanHear{true};
};

struct TriggerRule {
    EventKind event;
    Trigger trigger;
    unsigned char minimumObjectives;
    bool rejectDuringCombat;
    bool firstVisitOnly;
};

inline constexpr std::array<TriggerRule, 9> triggerRules{{
    {EventKind::LevelEntered, Trigger::Arrival, 0, true, true},
    {EventKind::SafeSurfaceReached, Trigger::Checkpoint, 0, true, false},
    {EventKind::ThreatTelegraph, Trigger::Omen, 0, false, false},
    {EventKind::CompanionReleased, Trigger::ShadeRescue, 0, true, false},
    {EventKind::RelicCollected, Trigger::ShardFound, 0, false, false},
    {EventKind::BossTransition, Trigger::WraithPhase, 0, false, false},
    {EventKind::PlayerRespawned, Trigger::DeathReturn, 0, true, false},
    {EventKind::ExitInspected, Trigger::GateLocked, 0, true, false},
    {EventKind::ExitActivated, Trigger::GateOpened, 0, true, false}
}};

struct CooldownState {
    std::array<float, 9> remaining{};
};

struct Decision {
    const Cue* selected{};
    bool eligible{};
    unsigned char priority{};
};

inline constexpr std::array<RealmScenes, 10> realms{{
    {"Tartarus", {{{Trigger::Arrival,Speaker::Wayfarer,Mood::Solemn,VisualCue::HaloPulse,"The prison counts each footstep as another sentence.","Hold on the broken lintel, then settle behind the player.",5.f,2},
      {Trigger::Checkpoint,Speaker::Wayfarer,Mood::Defiant,VisualCue::HaloPulse,"This stone is yours for one breath.","Pulse the checkpoint seal once.",4.f,2},
      {Trigger::Omen,Speaker::Wraith,Mood::Foreboding,VisualCue::HaloPulse,"The warden's bell has woken.","Brief red edge light, then clear the combat lane.",6.f,4},
      {Trigger::ShadeRescue,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"Take my borrowed breath; I will ward one fall.","Warm glow follows the freed shade toward the player.",8.f,5},
      {Trigger::ShardFound,Speaker::Wayfarer,Mood::Uncertain,VisualCue::MemoryFlare,"The seal remembers the first door.","Let the shard flare, then dim to its idle state.",4.f,3},
      {Trigger::WraithPhase,Speaker::Wraith,Mood::Defiant,VisualCue::HaloPulse,"The vow is broken. Now keep your footing.","Show the cracked halo before the longer windup.",5.f,5},
      {Trigger::DeathReturn,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"The chain did not close. You came back.","Fade from the checkpoint seal, not the screen center.",5.f,3},
      {Trigger::GateLocked,Speaker::Warden,Mood::Foreboding,VisualCue::HaloPulse,"The dead will not let you pass unfinished.","Keep the gate dark; do not obscure the missing goal.",4.f,3},
      {Trigger::GateOpened,Speaker::Wayfarer,Mood::Triumphant,VisualCue::SigilSequence,"The shades know your name now.","Light the first sigil and leave the route visible.",7.f,5}}}},
    {"Styx", {{{Trigger::Arrival,Speaker::Wayfarer,Mood::Foreboding,VisualCue::WaterRipple,"No ferryman waits at this bank.","Reveal the moving stones from the far side inward.",5.f,2},
      {Trigger::Checkpoint,Speaker::Wayfarer,Mood::Solemn,VisualCue::WaterRipple,"The river holds still beneath you, briefly.","Ripple outward from the checkpoint post.",4.f,2},
      {Trigger::Omen,Speaker::Wraith,Mood::Foreboding,VisualCue::WaterRipple,"The ferryman has left the black shore.","A wake points toward the pursuer's landing.",6.f,4},
      {Trigger::ShadeRescue,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"I crossed once without a name. I will not ask yours.","Use a cool reflection rather than a flash.",8.f,5},
      {Trigger::ShardFound,Speaker::Wayfarer,Mood::Uncertain,VisualCue::MemoryFlare,"The river reflects a shore that never was.","Show the reflection a beat before the shard glows.",4.f,3},
      {Trigger::WraithPhase,Speaker::Wraith,Mood::Defiant,VisualCue::WaterRipple,"The current turns. I turn with it.","Sweep the wake twice; preserve the longer recovery cue.",5.f,5},
      {Trigger::DeathReturn,Speaker::Shade,Mood::Tender,VisualCue::WaterRipple,"The current returned you to the last dry stone.","Ripple backward toward the checkpoint.",5.f,3},
      {Trigger::GateLocked,Speaker::Chorus,Mood::Foreboding,VisualCue::WaterRipple,"The far bank accepts proof, not fare.","Keep the far-bank lights dim until objectives are met.",4.f,3},
      {Trigger::GateOpened,Speaker::Wayfarer,Mood::Triumphant,VisualCue::WaterRipple,"You crossed without buying passage.","Let the wake part around the player's route.",7.f,5}}}},
    {"Asphodel", {{{Trigger::Arrival,Speaker::Wayfarer,Mood::Solemn,VisualCue::EmberRise,"Every flower keeps a name the ash could not erase.","Lift a few pale embers above the flower line.",5.f,2},
      {Trigger::Checkpoint,Speaker::Wayfarer,Mood::Tender,VisualCue::EmberRise,"Even this field remembers the living.","Embers settle instead of scattering.",4.f,2},
      {Trigger::Omen,Speaker::Wraith,Mood::Foreboding,VisualCue::EmberRise,"The ashen dead have learned your name.","Turn the ash flow toward the approaching enemy.",6.f,4},
      {Trigger::ShadeRescue,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"I remember the rain before I remember the fire.","Warm the shade's outline without hiding the platform.",8.f,5},
      {Trigger::ShardFound,Speaker::Wayfarer,Mood::Uncertain,VisualCue::MemoryFlare,"A voice survived inside this coal.","Let one ember orbit the shard once.",4.f,3},
      {Trigger::WraithPhase,Speaker::Wraith,Mood::Defiant,VisualCue::EmberRise,"The field repeats your last step. I will use it.","Reverse the ash drift at phase change.",5.f,5},
      {Trigger::DeathReturn,Speaker::Shade,Mood::Tender,VisualCue::EmberRise,"The flowers held a place for you.","Re-form from the nearest pale bloom.",5.f,3},
      {Trigger::GateLocked,Speaker::Chorus,Mood::Solemn,VisualCue::EmberRise,"A name remains unspoken.","Keep one flower lit beside the locked gate.",4.f,3},
      {Trigger::GateOpened,Speaker::Wayfarer,Mood::Triumphant,VisualCue::MemoryFlare,"Carry one story. The field has many.","Send the ember line toward the open road.",7.f,5}}}},
    {"Duat", {{{Trigger::Arrival,Speaker::Wayfarer,Mood::Foreboding,VisualCue::StarDisk,"The night has twelve gates and more than twelve names.","Reveal the star disk before the river path.",5.f,2},
      {Trigger::Checkpoint,Speaker::Wayfarer,Mood::Solemn,VisualCue::StarDisk,"This stone remembers the gate you passed.","Hold the disk steady for one beat.",4.f,2},
      {Trigger::Omen,Speaker::Wraith,Mood::Foreboding,VisualCue::StarDisk,"A shadow crosses the Duat.","Let the shadow pass over the false portal first.",6.f,4},
      {Trigger::ShadeRescue,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"The lantern is not the sun, but it is enough.","Warm the lantern while leaving the stars visible.",8.f,5},
      {Trigger::ShardFound,Speaker::Wayfarer,Mood::Uncertain,VisualCue::MemoryFlare,"The ledger records a passage, not a verdict.","Reflect the shard in the river below.",4.f,3},
      {Trigger::WraithPhase,Speaker::Wraith,Mood::Defiant,VisualCue::StarDisk,"The second gate opens behind the first.","Show the delayed second rune before the phase strike.",5.f,5},
      {Trigger::DeathReturn,Speaker::Shade,Mood::Tender,VisualCue::StarDisk,"The night returned you to its last named gate.","Bring the star disk back into alignment.",5.f,3},
      {Trigger::GateLocked,Speaker::Chorus,Mood::Foreboding,VisualCue::StarDisk,"The ledger is still open.","Keep the portal's center glyph dark.",4.f,3},
      {Trigger::GateOpened,Speaker::Wayfarer,Mood::Triumphant,VisualCue::StarDisk,"The night journey carries your name onward.","Turn the disk toward the next realm.",7.f,5}}}},
    {"Osiris Hall", {{{Trigger::Arrival,Speaker::Wayfarer,Mood::Solemn,VisualCue::ScaleTilt,"The scales measure what you carry, not what you deserve.","Settle on the level beam before revealing the hall.",5.f,2},
      {Trigger::Checkpoint,Speaker::Wayfarer,Mood::Tender,VisualCue::ScaleTilt,"Your heart is not yet weighed.","Hold the beam level while the player rests.",4.f,2},
      {Trigger::Omen,Speaker::Wraith,Mood::Foreboding,VisualCue::ScaleTilt,"The judge counts each hurried step.","Tip the empty pan before the enemy appears.",6.f,4},
      {Trigger::ShadeRescue,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"A memory can be heavy without being guilty.","Set the shard light beside the still pool.",8.f,5},
      {Trigger::ShardFound,Speaker::Wayfarer,Mood::Uncertain,VisualCue::MemoryFlare,"The unfinished judgment is still a memory.","Let the scale tip, then return to level.",4.f,3},
      {Trigger::WraithPhase,Speaker::Wraith,Mood::Defiant,VisualCue::ScaleTilt,"The lighter pan is a false answer.","Delay the second pan cue; preserve its longer tell.",5.f,5},
      {Trigger::DeathReturn,Speaker::Shade,Mood::Tender,VisualCue::ScaleTilt,"The hall returned you without a verdict.","Bring the beam back to its last balanced pose.",5.f,3},
      {Trigger::GateLocked,Speaker::Chorus,Mood::Solemn,VisualCue::ScaleTilt,"A balanced scale is not a closed case.","Keep the gate trim cold until both goals are met.",4.f,3},
      {Trigger::GateOpened,Speaker::Wayfarer,Mood::Triumphant,VisualCue::ScaleTilt,"The hall records your passage, not your innocence.","Release the beam and clear the route.",7.f,5}}}},
    {"Yggdrasil", {{{Trigger::Arrival,Speaker::Wayfarer,Mood::Uncertain,VisualCue::RootGlow,"The roots bridge worlds, but none are still.","Trace a glow along the branch that bends toward the well.",5.f,2},
      {Trigger::Checkpoint,Speaker::Wayfarer,Mood::Tender,VisualCue::RootGlow,"The root carries your name for one breath.","Let the root pulse beneath the checkpoint.",4.f,2},
      {Trigger::Omen,Speaker::Wraith,Mood::Foreboding,VisualCue::RootGlow,"Yggdrasil has felt your step.","Send a brief pulse toward the predicted landing.",6.f,4},
      {Trigger::ShadeRescue,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"The well remembers the sound of rain.","Blend a soft green root light with the shard.",8.f,5},
      {Trigger::ShardFound,Speaker::Wayfarer,Mood::Triumphant,VisualCue::MemoryFlare,"A small memory has taken root.","Grow the glow from the shard toward the branch.",4.f,3},
      {Trigger::WraithPhase,Speaker::Wraith,Mood::Defiant,VisualCue::RootGlow,"I know the branch where you land.","Reverse the three-leaf tell at phase change.",5.f,5},
      {Trigger::DeathReturn,Speaker::Shade,Mood::Tender,VisualCue::RootGlow,"The root remembers your weight and lifts you again.","Re-form from the nearest branch junction.",5.f,3},
      {Trigger::GateLocked,Speaker::Chorus,Mood::Solemn,VisualCue::RootGlow,"One branch still has no memory.","Keep the far root unlit until the relic is found.",4.f,3},
      {Trigger::GateOpened,Speaker::Wayfarer,Mood::Triumphant,VisualCue::RootGlow,"The world tree bears witness.","Carry the glow upward, not backward.",7.f,5}}}},
    {"Hel", {{{Trigger::Arrival,Speaker::Wayfarer,Mood::Foreboding,VisualCue::FogPart,"Mist erases the bridge behind you.","Part the fog only around the next safe stone.",5.f,2},
      {Trigger::Checkpoint,Speaker::Wayfarer,Mood::Solemn,VisualCue::FogPart,"This stone will remain while the others vanish.","Hold the checkpoint silhouette inside a clear pocket.",4.f,2},
      {Trigger::Omen,Speaker::Wraith,Mood::Foreboding,VisualCue::FogPart,"The dead of Hel see through the fog.","Reveal the pursuer's shadow before its body.",6.f,4},
      {Trigger::ShadeRescue,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"I can follow the sound even when the road is gone.","Let the shade's lantern cut a narrow lane in the mist.",8.f,5},
      {Trigger::ShardFound,Speaker::Wayfarer,Mood::Uncertain,VisualCue::MemoryFlare,"The echo remains after the stone fades.","Hold its shadow one beat longer than its surface.",4.f,3},
      {Trigger::WraithPhase,Speaker::Wraith,Mood::Defiant,VisualCue::FogPart,"You found the center. I will take the rail.","Mark the rail that remains safe, not the one that vanishes.",5.f,5},
      {Trigger::DeathReturn,Speaker::Shade,Mood::Tender,VisualCue::FogPart,"The last stone held its shape for you.","Clear the mist along the return route.",5.f,3},
      {Trigger::GateLocked,Speaker::Chorus,Mood::Solemn,VisualCue::FogPart,"A closed path still has a shadow.","Keep the warm window dim until the trial is done.",4.f,3},
      {Trigger::GateOpened,Speaker::Wayfarer,Mood::Triumphant,VisualCue::FogPart,"The bridge remains visible for one breath.","Part the fog toward the open route.",7.f,5}}}},
    {"Xibalba", {{{Trigger::Arrival,Speaker::Wayfarer,Mood::Foreboding,VisualCue::SigilSequence,"The houses of trial expect fear to hurry you.","Light the safe stair from the lowest step upward.",5.f,2},
      {Trigger::Checkpoint,Speaker::Wayfarer,Mood::Defiant,VisualCue::SigilSequence,"The lords watch, but this stone is yours.","Pulse the checkpoint mark without lighting the spikes.",4.f,2},
      {Trigger::Omen,Speaker::Wraith,Mood::Foreboding,VisualCue::SigilSequence,"Xibalba has set another trial.","Show the safe sigil, then the false one, quickly.",6.f,4},
      {Trigger::ShadeRescue,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"The dark house has a door that does not belong to it.","Let the shade reveal the exit mark, not the entrance.",8.f,5},
      {Trigger::ShardFound,Speaker::Wayfarer,Mood::Uncertain,VisualCue::MemoryFlare,"The lords keep this secret in a small light.","Burn the memory mark blue, never red.",4.f,3},
      {Trigger::WraithPhase,Speaker::Wraith,Mood::Defiant,VisualCue::SigilSequence,"The floor rises where you keep standing.","Rotate the safe lane but retain the eye-glow tell.",5.f,5},
      {Trigger::DeathReturn,Speaker::Shade,Mood::Tender,VisualCue::SigilSequence,"The house returned you to its first stair.","Light the route back one step at a time.",5.f,3},
      {Trigger::GateLocked,Speaker::Chorus,Mood::Foreboding,VisualCue::SigilSequence,"The lords have not withdrawn their dead.","Keep one trial sigil visible beside the sealed gate.",4.f,3},
      {Trigger::GateOpened,Speaker::Wayfarer,Mood::Triumphant,VisualCue::SigilSequence,"The house remembers the one who crossed it.","Resolve the sigils in the order learned.",7.f,5}}}},
    {"Ashen Pass", {{{Trigger::Arrival,Speaker::Wayfarer,Mood::Foreboding,VisualCue::RedGust,"Something hunts inside the ash wall.","Show the red gust before the wall reaches the route.",5.f,2},
      {Trigger::Checkpoint,Speaker::Wayfarer,Mood::Defiant,VisualCue::RedGust,"The ridge holds above the current front.","Keep the checkpoint marker above the ash line.",4.f,2},
      {Trigger::Omen,Speaker::Wraith,Mood::Foreboding,VisualCue::RedGust,"The ash front hides the hunt.","Reveal the bell ripple inside the dust, not ahead of it.",6.f,4},
      {Trigger::ShadeRescue,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"I remember the color of clean air.","Let the shade's glow remain visible through the dust.",8.f,5},
      {Trigger::ShardFound,Speaker::Wayfarer,Mood::Triumphant,VisualCue::MemoryFlare,"The wind cannot cover what you carry.","Wrap the shard in a clear pocket as ash passes.",4.f,3},
      {Trigger::WraithPhase,Speaker::Wraith,Mood::Defiant,VisualCue::RedGust,"The red gust is my signal. I will strike in its shadow.","Show the safe lane after the gust; keep the long recovery window.",5.f,5},
      {Trigger::DeathReturn,Speaker::Shade,Mood::Tender,VisualCue::RedGust,"The ridge brought you back above the wall.","Clear the return path as the ash moves on.",5.f,3},
      {Trigger::GateLocked,Speaker::Chorus,Mood::Solemn,VisualCue::RedGust,"The wall is still between you and the gate.","Do not hide the destination marker behind the ash effect.",4.f,3},
      {Trigger::GateOpened,Speaker::Wayfarer,Mood::Triumphant,VisualCue::MemoryFlare,"The storm falls behind you; its memory does not.","Let the red gust fade toward the horizon.",7.f,5}}}},
    {"The Last Gate", {{{Trigger::Arrival,Speaker::Wayfarer,Mood::Uncertain,VisualCue::SigilSequence,"The final door is a mirror with a lock.","Light the ten sigils only as their memories return.",5.f,2},
      {Trigger::Checkpoint,Speaker::Wayfarer,Mood::Solemn,VisualCue::SigilSequence,"Rest before the last question. It is not timed.","Hold all lit sigils steady while the player rests.",4.f,2},
      {Trigger::Omen,Speaker::Wraith,Mood::Foreboding,VisualCue::SigilSequence,"I learned your habit before you learned mine.","Echo the player's repeated landing direction once.",6.f,4},
      {Trigger::ShadeRescue,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"I will keep one name if you leave one with me.","Brighten one sigil and leave the others unchanged.",8.f,5},
      {Trigger::ShardFound,Speaker::Wayfarer,Mood::Triumphant,VisualCue::MemoryFlare,"All ten voices fit inside this light.","Resolve the sigils in the route order.",4.f,3},
      {Trigger::WraithPhase,Speaker::Wraith,Mood::Defiant,VisualCue::SigilSequence,"Change your rhythm after the tell.","Show a longer tell, faster lunge, and generous recovery.",5.f,5},
      {Trigger::DeathReturn,Speaker::Shade,Mood::Tender,VisualCue::MemoryFlare,"The last stone returned you to yourself.","Restore the sigils already earned, not the missing ones.",5.f,3},
      {Trigger::GateLocked,Speaker::Chorus,Mood::Uncertain,VisualCue::SigilSequence,"The lock has ten teeth; one still has no name.","Keep the missing shard's tooth dark and identify it clearly.",4.f,3},
      {Trigger::GateOpened,Speaker::Wayfarer,Mood::Triumphant,VisualCue::MemoryFlare,"The way ends only when you stop answering it.","Reveal both vow choices without obscuring the open road.",7.f,5}}}}
}};

inline constexpr const RealmScenes& at(int level) noexcept {
    const int index = level < 1 ? 0 : level > static_cast<int>(realms.size())
        ? static_cast<int>(realms.size()) - 1 : level - 1;
    return realms[static_cast<std::size_t>(index)];
}

inline constexpr const Cue& cue(int level, Trigger trigger) noexcept {
    const RealmScenes& scenes = at(level);
    for (const Cue& candidate : scenes.cues)
        if (candidate.trigger == trigger) return candidate;
    return scenes.cues[0];
}

inline constexpr std::size_t triggerIndex(Trigger trigger) noexcept {
    return static_cast<std::size_t>(trigger);
}

inline constexpr const TriggerRule* ruleFor(EventKind event) noexcept {
    for (const TriggerRule& rule : triggerRules)
        if (rule.event == event) return &rule;
    return nullptr;
}

// Resolve a simulation event into an authored cue. A locked gate beat is
// emitted only while requirements remain; an opened beat requires completion.
inline constexpr Decision evaluate(const EventFacts& facts) noexcept {
    if (!facts.playerCanHear) return {};
    const TriggerRule* rule = ruleFor(facts.kind);
    if (!rule) return {};
    if (rule->firstVisitOnly && !facts.firstVisit) return {};
    if (rule->rejectDuringCombat && facts.inCombat) return {};
    if (facts.kind == EventKind::ExitInspected &&
        facts.objectiveCount >= facts.objectiveRequired) return {};
    if (facts.kind == EventKind::ExitActivated &&
        facts.objectiveCount < facts.objectiveRequired) return {};
    const Cue& selected = cue(facts.level, rule->trigger);
    return {&selected, true, selected.priority};
}

inline constexpr void advance(CooldownState& state, float elapsed) noexcept {
    if (elapsed <= 0.f) return;
    for (float& value : state.remaining) {
        value -= elapsed;
        if (value < 0.f) value = 0.f;
    }
}

inline constexpr bool ready(const CooldownState& state, Trigger trigger) noexcept {
    return state.remaining[triggerIndex(trigger)] <= 0.f;
}

inline constexpr bool canPlay(const CooldownState& state,
                              const Decision& decision) noexcept {
    return decision.eligible && decision.selected &&
           ready(state, decision.selected->trigger);
}

inline constexpr void commit(CooldownState& state,
                             const Decision& decision) noexcept {
    if (!decision.eligible || !decision.selected) return;
    state.remaining[triggerIndex(decision.selected->trigger)] =
        decision.selected->cooldownSeconds;
}

// Higher priority cues preempt lower priority queued cues. Equal-priority
// beats remain stable, preserving event order for deterministic playback.
inline constexpr bool shouldPreempt(unsigned char activePriority,
                                    const Decision& incoming) noexcept {
    return incoming.eligible && incoming.selected &&
           incoming.priority > activePriority;
}

inline constexpr std::string_view speakerName(Speaker speaker) noexcept {
    switch (speaker) {
    case Speaker::Wayfarer: return "Wayfarer";
    case Speaker::Shade: return "Shade";
    case Speaker::Warden: return "Warden";
    case Speaker::Wraith: return "Wraith";
    case Speaker::Chorus: return "Chorus";
    }
    return "Unknown";
}

inline constexpr std::string_view moodName(Mood mood) noexcept {
    switch (mood) {
    case Mood::Solemn: return "solemn";
    case Mood::Foreboding: return "foreboding";
    case Mood::Defiant: return "defiant";
    case Mood::Tender: return "tender";
    case Mood::Triumphant: return "triumphant";
    case Mood::Uncertain: return "uncertain";
    }
    return "neutral";
}

inline constexpr std::string_view visualName(VisualCue visual) noexcept {
    switch (visual) {
    case VisualCue::None: return "none";
    case VisualCue::HaloPulse: return "halo-pulse";
    case VisualCue::WaterRipple: return "water-ripple";
    case VisualCue::EmberRise: return "ember-rise";
    case VisualCue::StarDisk: return "star-disk";
    case VisualCue::ScaleTilt: return "scale-tilt";
    case VisualCue::RootGlow: return "root-glow";
    case VisualCue::FogPart: return "fog-part";
    case VisualCue::RedGust: return "red-gust";
    case VisualCue::SigilSequence: return "sigil-sequence";
    case VisualCue::MemoryFlare: return "memory-flare";
    }
    return "none";
}

// Expanded, realm-specific performance choices for every authored beat.
// These are complete caller-facing treatments: copy, selection condition,
// staging, safety boundary, and sound note travel together as one record.
struct Treatment {
    Trigger trigger;
    std::string_view alternateLine;
    std::string_view selectionContext;
    std::string_view cameraDirection;
    std::string_view gameplayGuard;
    std::string_view soundDirection;
};

struct RealmTreatments {
    std::string_view realm;
    std::array<Treatment, 9> beats;
};

inline constexpr std::array<RealmTreatments, 10> treatments{{
    {"Tartarus", {{
        {Trigger::Arrival,
         "You have entered broken lintel; let the chain teach the first step.",
         "First entry, before the next traversal decision.",
         "Reveal seal from the safe route inward.",
         "Never make scenery read as a platform or objective.",
         "iron bell begins softly, then leaves room for movement."},
        {Trigger::Checkpoint,
         "A small rest is still part of the chain.",
         "At a reached checkpoint outside active combat.",
         "Center the marker, then return framing to the route.",
         "Keep the next jump edge and checkpoint icon visible.",
         "iron bell resolves without a danger-like transient."},
        {Trigger::Omen,
         "The chain has noticed you. Read its warning.",
         "When a threat telegraph becomes relevant to the player.",
         "Stage the cue from the threat side of the frame.",
         "Keep the actual attack tell and safe lane unobscured.",
         "iron bell precedes danger but never masks combat audio."},
        {Trigger::ShadeRescue,
         "I will carry this breath through the chain with you.",
         "On a companion release in a traversable safe pocket.",
         "Let the companion enter from behind the player.",
         "Do not imply invulnerability or block player movement.",
         "iron bell softens the space for one brief beat."},
        {Trigger::ShardFound,
         "The chain could not keep this memory from you.",
         "On a relic pickup when the route remains active.",
         "Let the effect originate at the relic and settle nearby.",
         "Do not suggest a second collectible or new platform.",
         "iron bell supports, but does not replace, pickup audio."},
        {Trigger::WraithPhase,
         "The chain changes its answer. Learn the new tell.",
         "On a boss transition before the new attack begins.",
         "Frame the enemy and its new warning in one readable view.",
         "Keep windup, danger state, and recovery timing accurate.",
         "iron bell signals a change without hiding the tell."},
        {Trigger::DeathReturn,
         "You have returned; the chain remembers the way.",
         "On respawn at the active checkpoint.",
         "Build the return effect from the stable landing point.",
         "Restore control before a hazard can reach the player.",
         "iron bell resolves before normal traversal ambience."},
        {Trigger::GateLocked,
         "The chain leaves one answer unfinished.",
         "When inspecting an exit with local requirements missing.",
         "Show the gate and its missing marker in the same view.",
         "Never obscure, invent, or falsely complete an objective.",
         "iron bell marks refusal without a failure sting."},
        {Trigger::GateOpened,
         "The chain opens a road and lets you choose to cross.",
         "When all exit requirements are satisfied.",
         "Move the visual focus toward the real open route.",
         "Keep interaction available and do not auto-advance.",
         "iron bell resolves without drowning out player choice."}
    }}},
    {"Styx", {{
        {Trigger::Arrival,
         "You have entered river stones; let the current teach the first step.",
         "First entry, before the next traversal decision.",
         "Reveal shore from the safe route inward.",
         "Never make scenery read as a platform or objective.",
         "reversed splash begins softly, then leaves room for movement."},
        {Trigger::Checkpoint,
         "A small rest is still part of the current.",
         "At a reached checkpoint outside active combat.",
         "Center the marker, then return framing to the route.",
         "Keep the next jump edge and checkpoint icon visible.",
         "reversed splash resolves without a danger-like transient."},
        {Trigger::Omen,
         "The current has noticed you. Read its warning.",
         "When a threat telegraph becomes relevant to the player.",
         "Stage the cue from the threat side of the frame.",
         "Keep the actual attack tell and safe lane unobscured.",
         "reversed splash precedes danger but never masks combat audio."},
        {Trigger::ShadeRescue,
         "I will carry this breath through the current with you.",
         "On a companion release in a traversable safe pocket.",
         "Let the companion enter from behind the player.",
         "Do not imply invulnerability or block player movement.",
         "reversed splash softens the space for one brief beat."},
        {Trigger::ShardFound,
         "The current could not keep this memory from you.",
         "On a relic pickup when the route remains active.",
         "Let the effect originate at the relic and settle nearby.",
         "Do not suggest a second collectible or new platform.",
         "reversed splash supports, but does not replace, pickup audio."},
        {Trigger::WraithPhase,
         "The current changes its answer. Learn the new tell.",
         "On a boss transition before the new attack begins.",
         "Frame the enemy and its new warning in one readable view.",
         "Keep windup, danger state, and recovery timing accurate.",
         "reversed splash signals a change without hiding the tell."},
        {Trigger::DeathReturn,
         "You have returned; the current remembers the way.",
         "On respawn at the active checkpoint.",
         "Build the return effect from the stable landing point.",
         "Restore control before a hazard can reach the player.",
         "reversed splash resolves before normal traversal ambience."},
        {Trigger::GateLocked,
         "The current leaves one answer unfinished.",
         "When inspecting an exit with local requirements missing.",
         "Show the gate and its missing marker in the same view.",
         "Never obscure, invent, or falsely complete an objective.",
         "reversed splash marks refusal without a failure sting."},
        {Trigger::GateOpened,
         "The current opens a road and lets you choose to cross.",
         "When all exit requirements are satisfied.",
         "Move the visual focus toward the real open route.",
         "Keep interaction available and do not auto-advance.",
         "reversed splash resolves without drowning out player choice."}
    }}},
    {"Asphodel", {{
        {Trigger::Arrival,
         "You have entered pale bloom; let the ash teach the first step.",
         "First entry, before the next traversal decision.",
         "Reveal flower from the safe route inward.",
         "Never make scenery read as a platform or objective.",
         "dry seed rattle begins softly, then leaves room for movement."},
        {Trigger::Checkpoint,
         "A small rest is still part of the ash.",
         "At a reached checkpoint outside active combat.",
         "Center the marker, then return framing to the route.",
         "Keep the next jump edge and checkpoint icon visible.",
         "dry seed rattle resolves without a danger-like transient."},
        {Trigger::Omen,
         "The ash has noticed you. Read its warning.",
         "When a threat telegraph becomes relevant to the player.",
         "Stage the cue from the threat side of the frame.",
         "Keep the actual attack tell and safe lane unobscured.",
         "dry seed rattle precedes danger but never masks combat audio."},
        {Trigger::ShadeRescue,
         "I will carry this breath through the ash with you.",
         "On a companion release in a traversable safe pocket.",
         "Let the companion enter from behind the player.",
         "Do not imply invulnerability or block player movement.",
         "dry seed rattle softens the space for one brief beat."},
        {Trigger::ShardFound,
         "The ash could not keep this memory from you.",
         "On a relic pickup when the route remains active.",
         "Let the effect originate at the relic and settle nearby.",
         "Do not suggest a second collectible or new platform.",
         "dry seed rattle supports, but does not replace, pickup audio."},
        {Trigger::WraithPhase,
         "The ash changes its answer. Learn the new tell.",
         "On a boss transition before the new attack begins.",
         "Frame the enemy and its new warning in one readable view.",
         "Keep windup, danger state, and recovery timing accurate.",
         "dry seed rattle signals a change without hiding the tell."},
        {Trigger::DeathReturn,
         "You have returned; the ash remembers the way.",
         "On respawn at the active checkpoint.",
         "Build the return effect from the stable landing point.",
         "Restore control before a hazard can reach the player.",
         "dry seed rattle resolves before normal traversal ambience."},
        {Trigger::GateLocked,
         "The ash leaves one answer unfinished.",
         "When inspecting an exit with local requirements missing.",
         "Show the gate and its missing marker in the same view.",
         "Never obscure, invent, or falsely complete an objective.",
         "dry seed rattle marks refusal without a failure sting."},
        {Trigger::GateOpened,
         "The ash opens a road and lets you choose to cross.",
         "When all exit requirements are satisfied.",
         "Move the visual focus toward the real open route.",
         "Keep interaction available and do not auto-advance.",
         "dry seed rattle resolves without drowning out player choice."}
    }}},
    {"Duat", {{
        {Trigger::Arrival,
         "You have entered star disk; let the night teach the first step.",
         "First entry, before the next traversal decision.",
         "Reveal ledger from the safe route inward.",
         "Never make scenery read as a platform or objective.",
         "distant drum begins softly, then leaves room for movement."},
        {Trigger::Checkpoint,
         "A small rest is still part of the night.",
         "At a reached checkpoint outside active combat.",
         "Center the marker, then return framing to the route.",
         "Keep the next jump edge and checkpoint icon visible.",
         "distant drum resolves without a danger-like transient."},
        {Trigger::Omen,
         "The night has noticed you. Read its warning.",
         "When a threat telegraph becomes relevant to the player.",
         "Stage the cue from the threat side of the frame.",
         "Keep the actual attack tell and safe lane unobscured.",
         "distant drum precedes danger but never masks combat audio."},
        {Trigger::ShadeRescue,
         "I will carry this breath through the night with you.",
         "On a companion release in a traversable safe pocket.",
         "Let the companion enter from behind the player.",
         "Do not imply invulnerability or block player movement.",
         "distant drum softens the space for one brief beat."},
        {Trigger::ShardFound,
         "The night could not keep this memory from you.",
         "On a relic pickup when the route remains active.",
         "Let the effect originate at the relic and settle nearby.",
         "Do not suggest a second collectible or new platform.",
         "distant drum supports, but does not replace, pickup audio."},
        {Trigger::WraithPhase,
         "The night changes its answer. Learn the new tell.",
         "On a boss transition before the new attack begins.",
         "Frame the enemy and its new warning in one readable view.",
         "Keep windup, danger state, and recovery timing accurate.",
         "distant drum signals a change without hiding the tell."},
        {Trigger::DeathReturn,
         "You have returned; the night remembers the way.",
         "On respawn at the active checkpoint.",
         "Build the return effect from the stable landing point.",
         "Restore control before a hazard can reach the player.",
         "distant drum resolves before normal traversal ambience."},
        {Trigger::GateLocked,
         "The night leaves one answer unfinished.",
         "When inspecting an exit with local requirements missing.",
         "Show the gate and its missing marker in the same view.",
         "Never obscure, invent, or falsely complete an objective.",
         "distant drum marks refusal without a failure sting."},
        {Trigger::GateOpened,
         "The night opens a road and lets you choose to cross.",
         "When all exit requirements are satisfied.",
         "Move the visual focus toward the real open route.",
         "Keep interaction available and do not auto-advance.",
         "distant drum resolves without drowning out player choice."}
    }}},
    {"Osiris Hall", {{
        {Trigger::Arrival,
         "You have entered still water; let the balance teach the first step.",
         "First entry, before the next traversal decision.",
         "Reveal pool from the safe route inward.",
         "Never make scenery read as a platform or objective.",
         "bronze hinge begins softly, then leaves room for movement."},
        {Trigger::Checkpoint,
         "A small rest is still part of the balance.",
         "At a reached checkpoint outside active combat.",
         "Center the marker, then return framing to the route.",
         "Keep the next jump edge and checkpoint icon visible.",
         "bronze hinge resolves without a danger-like transient."},
        {Trigger::Omen,
         "The balance has noticed you. Read its warning.",
         "When a threat telegraph becomes relevant to the player.",
         "Stage the cue from the threat side of the frame.",
         "Keep the actual attack tell and safe lane unobscured.",
         "bronze hinge precedes danger but never masks combat audio."},
        {Trigger::ShadeRescue,
         "I will carry this breath through the balance with you.",
         "On a companion release in a traversable safe pocket.",
         "Let the companion enter from behind the player.",
         "Do not imply invulnerability or block player movement.",
         "bronze hinge softens the space for one brief beat."},
        {Trigger::ShardFound,
         "The balance could not keep this memory from you.",
         "On a relic pickup when the route remains active.",
         "Let the effect originate at the relic and settle nearby.",
         "Do not suggest a second collectible or new platform.",
         "bronze hinge supports, but does not replace, pickup audio."},
        {Trigger::WraithPhase,
         "The balance changes its answer. Learn the new tell.",
         "On a boss transition before the new attack begins.",
         "Frame the enemy and its new warning in one readable view.",
         "Keep windup, danger state, and recovery timing accurate.",
         "bronze hinge signals a change without hiding the tell."},
        {Trigger::DeathReturn,
         "You have returned; the balance remembers the way.",
         "On respawn at the active checkpoint.",
         "Build the return effect from the stable landing point.",
         "Restore control before a hazard can reach the player.",
         "bronze hinge resolves before normal traversal ambience."},
        {Trigger::GateLocked,
         "The balance leaves one answer unfinished.",
         "When inspecting an exit with local requirements missing.",
         "Show the gate and its missing marker in the same view.",
         "Never obscure, invent, or falsely complete an objective.",
         "bronze hinge marks refusal without a failure sting."},
        {Trigger::GateOpened,
         "The balance opens a road and lets you choose to cross.",
         "When all exit requirements are satisfied.",
         "Move the visual focus toward the real open route.",
         "Keep interaction available and do not auto-advance.",
         "bronze hinge resolves without drowning out player choice."}
    }}},
    {"Yggdrasil", {{
        {Trigger::Arrival,
         "You have entered branch junction; let the root teach the first step.",
         "First entry, before the next traversal decision.",
         "Reveal well from the safe route inward.",
         "Never make scenery read as a platform or objective.",
         "leaf tremor begins softly, then leaves room for movement."},
        {Trigger::Checkpoint,
         "A small rest is still part of the root.",
         "At a reached checkpoint outside active combat.",
         "Center the marker, then return framing to the route.",
         "Keep the next jump edge and checkpoint icon visible.",
         "leaf tremor resolves without a danger-like transient."},
        {Trigger::Omen,
         "The root has noticed you. Read its warning.",
         "When a threat telegraph becomes relevant to the player.",
         "Stage the cue from the threat side of the frame.",
         "Keep the actual attack tell and safe lane unobscured.",
         "leaf tremor precedes danger but never masks combat audio."},
        {Trigger::ShadeRescue,
         "I will carry this breath through the root with you.",
         "On a companion release in a traversable safe pocket.",
         "Let the companion enter from behind the player.",
         "Do not imply invulnerability or block player movement.",
         "leaf tremor softens the space for one brief beat."},
        {Trigger::ShardFound,
         "The root could not keep this memory from you.",
         "On a relic pickup when the route remains active.",
         "Let the effect originate at the relic and settle nearby.",
         "Do not suggest a second collectible or new platform.",
         "leaf tremor supports, but does not replace, pickup audio."},
        {Trigger::WraithPhase,
         "The root changes its answer. Learn the new tell.",
         "On a boss transition before the new attack begins.",
         "Frame the enemy and its new warning in one readable view.",
         "Keep windup, danger state, and recovery timing accurate.",
         "leaf tremor signals a change without hiding the tell."},
        {Trigger::DeathReturn,
         "You have returned; the root remembers the way.",
         "On respawn at the active checkpoint.",
         "Build the return effect from the stable landing point.",
         "Restore control before a hazard can reach the player.",
         "leaf tremor resolves before normal traversal ambience."},
        {Trigger::GateLocked,
         "The root leaves one answer unfinished.",
         "When inspecting an exit with local requirements missing.",
         "Show the gate and its missing marker in the same view.",
         "Never obscure, invent, or falsely complete an objective.",
         "leaf tremor marks refusal without a failure sting."},
        {Trigger::GateOpened,
         "The root opens a road and lets you choose to cross.",
         "When all exit requirements are satisfied.",
         "Move the visual focus toward the real open route.",
         "Keep interaction available and do not auto-advance.",
         "leaf tremor resolves without drowning out player choice."}
    }}},
    {"Hel", {{
        {Trigger::Arrival,
         "You have entered safe stone; let the mist teach the first step.",
         "First entry, before the next traversal decision.",
         "Reveal stone from the safe route inward.",
         "Never make scenery read as a platform or objective.",
         "hollow wind begins softly, then leaves room for movement."},
        {Trigger::Checkpoint,
         "A small rest is still part of the mist.",
         "At a reached checkpoint outside active combat.",
         "Center the marker, then return framing to the route.",
         "Keep the next jump edge and checkpoint icon visible.",
         "hollow wind resolves without a danger-like transient."},
        {Trigger::Omen,
         "The mist has noticed you. Read its warning.",
         "When a threat telegraph becomes relevant to the player.",
         "Stage the cue from the threat side of the frame.",
         "Keep the actual attack tell and safe lane unobscured.",
         "hollow wind precedes danger but never masks combat audio."},
        {Trigger::ShadeRescue,
         "I will carry this breath through the mist with you.",
         "On a companion release in a traversable safe pocket.",
         "Let the companion enter from behind the player.",
         "Do not imply invulnerability or block player movement.",
         "hollow wind softens the space for one brief beat."},
        {Trigger::ShardFound,
         "The mist could not keep this memory from you.",
         "On a relic pickup when the route remains active.",
         "Let the effect originate at the relic and settle nearby.",
         "Do not suggest a second collectible or new platform.",
         "hollow wind supports, but does not replace, pickup audio."},
        {Trigger::WraithPhase,
         "The mist changes its answer. Learn the new tell.",
         "On a boss transition before the new attack begins.",
         "Frame the enemy and its new warning in one readable view.",
         "Keep windup, danger state, and recovery timing accurate.",
         "hollow wind signals a change without hiding the tell."},
        {Trigger::DeathReturn,
         "You have returned; the mist remembers the way.",
         "On respawn at the active checkpoint.",
         "Build the return effect from the stable landing point.",
         "Restore control before a hazard can reach the player.",
         "hollow wind resolves before normal traversal ambience."},
        {Trigger::GateLocked,
         "The mist leaves one answer unfinished.",
         "When inspecting an exit with local requirements missing.",
         "Show the gate and its missing marker in the same view.",
         "Never obscure, invent, or falsely complete an objective.",
         "hollow wind marks refusal without a failure sting."},
        {Trigger::GateOpened,
         "The mist opens a road and lets you choose to cross.",
         "When all exit requirements are satisfied.",
         "Move the visual focus toward the real open route.",
         "Keep interaction available and do not auto-advance.",
         "hollow wind resolves without drowning out player choice."}
    }}},
    {"Xibalba", {{
        {Trigger::Arrival,
         "You have entered safe stair; let the trial teach the first step.",
         "First entry, before the next traversal decision.",
         "Reveal sigil from the safe route inward.",
         "Never make scenery read as a platform or objective.",
         "wooden knock begins softly, then leaves room for movement."},
        {Trigger::Checkpoint,
         "A small rest is still part of the trial.",
         "At a reached checkpoint outside active combat.",
         "Center the marker, then return framing to the route.",
         "Keep the next jump edge and checkpoint icon visible.",
         "wooden knock resolves without a danger-like transient."},
        {Trigger::Omen,
         "The trial has noticed you. Read its warning.",
         "When a threat telegraph becomes relevant to the player.",
         "Stage the cue from the threat side of the frame.",
         "Keep the actual attack tell and safe lane unobscured.",
         "wooden knock precedes danger but never masks combat audio."},
        {Trigger::ShadeRescue,
         "I will carry this breath through the trial with you.",
         "On a companion release in a traversable safe pocket.",
         "Let the companion enter from behind the player.",
         "Do not imply invulnerability or block player movement.",
         "wooden knock softens the space for one brief beat."},
        {Trigger::ShardFound,
         "The trial could not keep this memory from you.",
         "On a relic pickup when the route remains active.",
         "Let the effect originate at the relic and settle nearby.",
         "Do not suggest a second collectible or new platform.",
         "wooden knock supports, but does not replace, pickup audio."},
        {Trigger::WraithPhase,
         "The trial changes its answer. Learn the new tell.",
         "On a boss transition before the new attack begins.",
         "Frame the enemy and its new warning in one readable view.",
         "Keep windup, danger state, and recovery timing accurate.",
         "wooden knock signals a change without hiding the tell."},
        {Trigger::DeathReturn,
         "You have returned; the trial remembers the way.",
         "On respawn at the active checkpoint.",
         "Build the return effect from the stable landing point.",
         "Restore control before a hazard can reach the player.",
         "wooden knock resolves before normal traversal ambience."},
        {Trigger::GateLocked,
         "The trial leaves one answer unfinished.",
         "When inspecting an exit with local requirements missing.",
         "Show the gate and its missing marker in the same view.",
         "Never obscure, invent, or falsely complete an objective.",
         "wooden knock marks refusal without a failure sting."},
        {Trigger::GateOpened,
         "The trial opens a road and lets you choose to cross.",
         "When all exit requirements are satisfied.",
         "Move the visual focus toward the real open route.",
         "Keep interaction available and do not auto-advance.",
         "wooden knock resolves without drowning out player choice."}
    }}},
    {"Ashen Pass", {{
        {Trigger::Arrival,
         "You have entered high path; let the gust teach the first step.",
         "First entry, before the next traversal decision.",
         "Reveal ridge from the safe route inward.",
         "Never make scenery read as a platform or objective.",
         "muffled bell begins softly, then leaves room for movement."},
        {Trigger::Checkpoint,
         "A small rest is still part of the gust.",
         "At a reached checkpoint outside active combat.",
         "Center the marker, then return framing to the route.",
         "Keep the next jump edge and checkpoint icon visible.",
         "muffled bell resolves without a danger-like transient."},
        {Trigger::Omen,
         "The gust has noticed you. Read its warning.",
         "When a threat telegraph becomes relevant to the player.",
         "Stage the cue from the threat side of the frame.",
         "Keep the actual attack tell and safe lane unobscured.",
         "muffled bell precedes danger but never masks combat audio."},
        {Trigger::ShadeRescue,
         "I will carry this breath through the gust with you.",
         "On a companion release in a traversable safe pocket.",
         "Let the companion enter from behind the player.",
         "Do not imply invulnerability or block player movement.",
         "muffled bell softens the space for one brief beat."},
        {Trigger::ShardFound,
         "The gust could not keep this memory from you.",
         "On a relic pickup when the route remains active.",
         "Let the effect originate at the relic and settle nearby.",
         "Do not suggest a second collectible or new platform.",
         "muffled bell supports, but does not replace, pickup audio."},
        {Trigger::WraithPhase,
         "The gust changes its answer. Learn the new tell.",
         "On a boss transition before the new attack begins.",
         "Frame the enemy and its new warning in one readable view.",
         "Keep windup, danger state, and recovery timing accurate.",
         "muffled bell signals a change without hiding the tell."},
        {Trigger::DeathReturn,
         "You have returned; the gust remembers the way.",
         "On respawn at the active checkpoint.",
         "Build the return effect from the stable landing point.",
         "Restore control before a hazard can reach the player.",
         "muffled bell resolves before normal traversal ambience."},
        {Trigger::GateLocked,
         "The gust leaves one answer unfinished.",
         "When inspecting an exit with local requirements missing.",
         "Show the gate and its missing marker in the same view.",
         "Never obscure, invent, or falsely complete an objective.",
         "muffled bell marks refusal without a failure sting."},
        {Trigger::GateOpened,
         "The gust opens a road and lets you choose to cross.",
         "When all exit requirements are satisfied.",
         "Move the visual focus toward the real open route.",
         "Keep interaction available and do not auto-advance.",
         "muffled bell resolves without drowning out player choice."}
    }}},
    {"The Last Gate", {{
        {Trigger::Arrival,
         "You have entered final threshold; let the mirror teach the first step.",
         "First entry, before the next traversal decision.",
         "Reveal name from the safe route inward.",
         "Never make scenery read as a platform or objective.",
         "delayed footstep begins softly, then leaves room for movement."},
        {Trigger::Checkpoint,
         "A small rest is still part of the mirror.",
         "At a reached checkpoint outside active combat.",
         "Center the marker, then return framing to the route.",
         "Keep the next jump edge and checkpoint icon visible.",
         "delayed footstep resolves without a danger-like transient."},
        {Trigger::Omen,
         "The mirror has noticed you. Read its warning.",
         "When a threat telegraph becomes relevant to the player.",
         "Stage the cue from the threat side of the frame.",
         "Keep the actual attack tell and safe lane unobscured.",
         "delayed footstep precedes danger but never masks combat audio."},
        {Trigger::ShadeRescue,
         "I will carry this breath through the mirror with you.",
         "On a companion release in a traversable safe pocket.",
         "Let the companion enter from behind the player.",
         "Do not imply invulnerability or block player movement.",
         "delayed footstep softens the space for one brief beat."},
        {Trigger::ShardFound,
         "The mirror could not keep this memory from you.",
         "On a relic pickup when the route remains active.",
         "Let the effect originate at the relic and settle nearby.",
         "Do not suggest a second collectible or new platform.",
         "delayed footstep supports, but does not replace, pickup audio."},
        {Trigger::WraithPhase,
         "The mirror changes its answer. Learn the new tell.",
         "On a boss transition before the new attack begins.",
         "Frame the enemy and its new warning in one readable view.",
         "Keep windup, danger state, and recovery timing accurate.",
         "delayed footstep signals a change without hiding the tell."},
        {Trigger::DeathReturn,
         "You have returned; the mirror remembers the way.",
         "On respawn at the active checkpoint.",
         "Build the return effect from the stable landing point.",
         "Restore control before a hazard can reach the player.",
         "delayed footstep resolves before normal traversal ambience."},
        {Trigger::GateLocked,
         "The mirror leaves one answer unfinished.",
         "When inspecting an exit with local requirements missing.",
         "Show the gate and its missing marker in the same view.",
         "Never obscure, invent, or falsely complete an objective.",
         "delayed footstep marks refusal without a failure sting."},
        {Trigger::GateOpened,
         "The mirror opens a road and lets you choose to cross.",
         "When all exit requirements are satisfied.",
         "Move the visual focus toward the real open route.",
         "Keep interaction available and do not auto-advance.",
         "delayed footstep resolves without drowning out player choice."}
    }}}
}};

inline constexpr const RealmTreatments& treatmentsAt(int level) noexcept {
    const int index = level < 1 ? 0 : level > static_cast<int>(treatments.size())
        ? static_cast<int>(treatments.size()) - 1 : level - 1;
    return treatments[static_cast<std::size_t>(index)];
}

inline constexpr const Treatment& treatment(int level, Trigger trigger) noexcept {
    const auto& realm = treatmentsAt(level);
    for (const Treatment& candidate : realm.beats)
        if (candidate.trigger == trigger) return candidate;
    return realm.beats[0];
}

// A caller can choose a line without duplicating realm lookup or the base cue
// fallback. The treatment remains available for its richer staging notes.
inline constexpr std::string_view dialogue(int level, Trigger trigger,
                                           bool useAlternate) noexcept {
    return useAlternate ? treatment(level, trigger).alternateLine
                        : cue(level, trigger).line;
}

inline constexpr bool treatmentMatches(const Treatment& candidate,
                                       Trigger trigger) noexcept {
    return candidate.trigger == trigger;
}

inline constexpr bool hasTreatment(int level, Trigger trigger) noexcept {
    for (const Treatment& candidate : treatmentsAt(level).beats)
        if (treatmentMatches(candidate, trigger)) return true;
    return false;
}


} // namespace MythicScene
