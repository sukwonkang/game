#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// Runtime-ready encounter doctrine for the mythic pilgrimage. The game can
// use these records to choose a regional foe, communicate its intent, and
// reward the counterplay described by its weakness.
namespace MythicBestiary {

enum class Role : unsigned char {
    Warden, Pursuer, Artillery, Ambusher, Bulwark, Harrier, Trickster, Boss
};

enum class Tell : unsigned char {
    HaloFlash, GroundRune, RaisedArms, CrouchAndShake, EyeGlow,
    WindCurl, FrostBloom, VenomDrip, SplitShadow, BellPulse
};

enum class Counter : unsigned char {
    StompDuringRecovery, ChangeElevation, CrossBehind, WaitForLanding,
    BreakLineOfSight, StrikeAfterProjectile, LureIntoHazard, KeepMoving
};

enum class Phase : unsigned char { Guarded, Provoked, Unbound, Exhausted };

struct Doctrine {
    Role role;
    Tell tell;
    Counter counter;
    float preferredRange;
    float windupSeconds;
    float recoverySeconds;
    unsigned char phaseThreshold;
    std::string_view name;
    std::string_view arenaRole;
    std::string_view reaction;
    std::string_view weakness;
};

struct RealmEncounter {
    std::string_view realm;
    std::array<Doctrine, 4> foes;
    std::string_view combination;
    std::string_view bossOpening;
    std::string_view phaseChange;
    std::string_view victoryReaction;
};

inline constexpr std::array<RealmEncounter, 10> encounters{{
    {"Tartarus",
     {{{Role::Warden, Tell::HaloFlash, Counter::StompDuringRecovery, 70.f, .72f, 1.1f, 1, "Bronze Warden", "Guards the prison bars and cages the chained shade.", "Turns toward every approach, then lowers the broken halo before a lunge.", "A stomp or saber strike during recovery breaks the ward; ranged hits free the captive without killing the guardian."},
       {Role::Pursuer, Tell::BellPulse, Counter::ChangeElevation, 260.f, .66f, 1.12f, 0, "Bell Hound", "Follows the player between prison platforms.", "The collar rings once before it leaps toward the player's last height.", "Change levels as the bell sounds; it lands briefly stunned."},
       {Role::Ambusher, Tell::GroundRune, Counter::KeepMoving, 110.f, .58f, .9f, 0, "Ashbound Gaoler", "Waits near narrow platforms and blocks retreat.", "A red rune spreads under its feet before a short rush.", "Do not duel on its platform; jump over the rush and strike from behind."},
       {Role::Artillery, Tell::RaisedArms, Counter::CrossBehind, 340.f, .8f, 1.f, 0, "Chain Cantor", "Covers the route with slow fire bolts.", "Raises both arms and marks the player's current height.", "Cross behind it while it chants; the bolt cannot turn around."}}},
     "The Warden holds the shade while the Bell Hound presses the next platform. Free the shade first or draw the hound away.",
     "The warden's halo burns, then its lunge leaves the bars exposed.",
     "When the halo cracks, it attacks faster but its recovery grows longer.",
     "The captive shade leaves one borrowed breath beside the broken bars."},
    {"Styx",
     {{{Role::Harrier, Tell::WindCurl, Counter::ChangeElevation, 180.f, .64f, 1.f, 0, "Black Shore Ferryman", "Paces along the moving stone crossing.", "A dark current curls around its pole before a sweeping strike.", "Jump over the sweep; it cannot hit above the pole's arc."},
       {Role::Trickster, Tell::SplitShadow, Counter::WaitForLanding, 230.f, .78f, .75f, 0, "Coin-Eyed Shade", "Creates false safe spots near the river.", "Its reflection moves first, pointing to the real attack lane.", "Follow the reflection, not the body; strike after the false image fades."},
       {Role::Bulwark, Tell::RaisedArms, Counter::CrossBehind, 65.f, .82f, 1.3f, 1, "Oar-Bearer", "Stands on the narrowest landing and shields the route.", "Raises a broad oar before driving it down in a vertical slam.", "Cross behind during the slam; its shield faces only forward."},
       {Role::Artillery, Tell::GroundRune, Counter::KeepMoving, 390.f, .9f, 1.05f, 0, "River Wailer", "Fires a slow stream of cold motes across gaps.", "A pale ring appears on the platform where the next mote will land.", "Keep moving until the ring fades, then close in."}}},
     "A Wailer marks the landing while the Ferryman guards it. Use the moving stones to approach during the chant.",
     "The Ferryman draws a black arc across the crossing before striking.",
     "After losing its ward, it sweeps twice; the second arc is slower and leaves a safe opening.",
     "The river carries the pursuer's bell away for a moment."},
    {"Asphodel",
     {{{Role::Ambusher, Tell::FrostBloom, Counter::LureIntoHazard, 125.f, .7f, 1.f, 0, "Ember Shepherd", "Drives wandering shades toward the player.", "Embers rise from its sleeves before it pushes forward.", "Lure it onto a broken platform; its heavy step cannot stop in time."},
       {Role::Harrier, Tell::CrouchAndShake, Counter::StompDuringRecovery, 90.f, .52f, .92f, 0, "Poppy Wight", "Leaps between low platforms and interrupts jumps.", "Crouches until the flower mask shakes, then springs upward.", "Stomp it as it lands; attacking while airborne exposes its back."},
       {Role::Artillery, Tell::VenomDrip, Counter::BreakLineOfSight, 310.f, .86f, 1.f, 0, "Cinder Scribe", "Paints temporary danger lanes across the path.", "A line of sparks crawls along the floor toward the player.", "Break line of sight behind a pillar or jump over the last spark."},
       {Role::Boss, Tell::EyeGlow, Counter::StrikeAfterProjectile, 220.f, .9f, 1.4f, 2, "Keeper of the Quiet Field", "Tests whether the player reads its slow, deliberate attacks.", "Its eyes flare before a falling ember marks the next platform.", "Strike the mask after the ember lands; the open face is vulnerable."}}},
     "The Poppy Wight draws attention while the Scribe marks the floor. Leave the marked lane before the leap lands.",
     "The Keeper marks a platform, then descends only after the ember strikes.",
     "At half ward, the Keeper leaves two marks but one is an echo; watch the eyes for the true mark.",
     "The quiet field opens a path through the ash."},
    {"Duat",
     {{{Role::Trickster, Tell::SplitShadow, Counter::BreakLineOfSight, 210.f, .75f, .85f, 0, "Duat Mirror", "Lures the player toward false portals.", "Its shadow points away from the portal it will use.", "Turn away from the shadow's point and watch the platform itself."},
       {Role::Pursuer, Tell::BellPulse, Counter::ChangeElevation, 260.f, .7f, 1.05f, 0, "Jackal Lantern", "Tracks the player between portals.", "The lantern burns blue before it blinks to the player's level.", "Change elevation during the blue pulse; its landing point is fixed."},
       {Role::Bulwark, Tell::HaloFlash, Counter::CrossBehind, 75.f, .8f, 1.2f, 1, "Canopic Sentinel", "Defends the portal threshold.", "A gold band flashes across its chest before a shield bash.", "Jump behind it during the flash; its turning speed is slow."},
       {Role::Boss, Tell::GroundRune, Counter::WaitForLanding, 300.f, 1.05f, 1.35f, 2, "Gate of the Night Boat", "Controls the portal arena and tests route reading.", "A rune appears at the portal destination before the boss arrives.", "Wait for the rune to appear, then move to the opposite platform."}}},
     "The Mirror misdirects while the Sentinel protects the portal. Follow floor runes, not reflections.",
     "The Gate writes its destination before it crosses the portal.",
     "At half ward it uses two portals in sequence; the second rune appears later.",
     "The portal opens toward the next hour of the Duat."},
    {"Osiris Hall",
     {{{Role::Warden, Tell::HaloFlash, Counter::StompDuringRecovery, 80.f, .8f, 1.1f, 1, "Scale-Bound Judge", "Punishes rushed attacks on the icy hall.", "A scale tilts before the judge drops its hammer.", "Wait for the hammer to strike; the judge slides during recovery."},
       {Role::Artillery, Tell::FrostBloom, Counter::KeepMoving, 360.f, .88f, 1.1f, 0, "Blue Lotus Adept", "Freezes the player's next landing platform.", "A blue bloom opens over the target platform.", "Keep moving until the bloom closes; then the frost fades."},
       {Role::Harrier, Tell::CrouchAndShake, Counter::ChangeElevation, 130.f, .58f, .9f, 0, "Heart Hawk", "Swoops between icy ledges.", "Its wings fold tight before a diving pass.", "Drop through or jump above the dive; do not run across its line."},
       {Role::Boss, Tell::RaisedArms, Counter::StrikeAfterProjectile, 210.f, .95f, 1.5f, 2, "The Empty Scale", "Turns the player's greed into a timing test.", "Raises both pans; the heavy pan glows before it falls.", "Strike the glowing chain after the fall, not the armored body."}}},
     "The Lotus Adept chills the landing while the Heart Hawk dives. Use the spring to break both attack lanes.",
     "The Empty Scale weighs one side before its hammer falls.",
     "At half ward, the lighter pan becomes a false tell; follow the chain glow.",
     "The balanced scale releases a pale feather of safe passage."},
    {"Yggdrasil",
     {{{Role::Harrier, Tell::WindCurl, Counter::KeepMoving, 155.f, .62f, .94f, 0, "Root Runner", "Uses swaying platforms to chase upward.", "Leaves scatter upward before its branch leap.", "Keep moving after the leap; it targets the old landing point."},
       {Role::Artillery, Tell::VenomDrip, Counter::BreakLineOfSight, 320.f, .82f, .95f, 0, "Sap Seer", "Shoots amber sap that slows the player.", "A strand stretches from its hand to the target platform.", "Break the strand with a vertical change before it hardens."},
       {Role::Bulwark, Tell::GroundRune, Counter::CrossBehind, 72.f, .86f, 1.2f, 1, "Barkbound Guardian", "Blocks the narrow root bridge.", "A ring of roots tightens around its feet before a charge.", "Cross behind as roots tighten; it cannot turn while charging."},
       {Role::Boss, Tell::EyeGlow, Counter::LureIntoHazard, 240.f, 1.f, 1.35f, 2, "The Rootless One", "Makes the world-root arena sway against the player.", "Three leaves glow in order before the branch sweep.", "Stand on the unlit branch; the glowing branches are the attack path."}}},
     "The Sap Seer slows the route while the Guardian blocks the bridge. Break the sap line before committing to the jump.",
     "The Rootless One marks its sweeping branches with three lights.",
     "At half ward the lights travel in reverse; wait for the last leaf to flare.",
     "A living root takes the memory shard and carries it upward."},
    {"Hel",
     {{{Role::Trickster, Tell::SplitShadow, Counter::WaitForLanding, 205.f, .8f, .85f, 0, "Fog Twin", "Hides the safe blink-stone among false images.", "Its reflection stays still while the body flickers.", "Trust the still reflection; it marks the stone that will remain."},
       {Role::Pursuer, Tell::BellPulse, Counter::ChangeElevation, 260.f, .72f, 1.05f, 0, "Hel Hound", "Follows the player through vanishing platforms.", "Its collar flashes just before a platform disappears.", "Leave that platform at once; the hound cannot change targets mid-leap."},
       {Role::Artillery, Tell::WindCurl, Counter::BreakLineOfSight, 330.f, .9f, 1.05f, 0, "Rime Cantor", "Blows the player off narrow stones.", "Mist funnels toward the platform edge before the gust.", "Move toward the center before the funnel closes."},
       {Role::Boss, Tell::HaloFlash, Counter::StrikeAfterProjectile, 220.f, 1.02f, 1.4f, 2, "The Bridge Keeper", "Guards the crossing between living and dead.", "A pale bridge rail flashes on the side about to vanish.", "Move to the opposite rail, then strike while the keeper rebuilds the bridge."}}},
     "The Rime Cantor pushes toward the edge while the Hel Hound tracks the landing. Center yourself before the gust.",
     "The Bridge Keeper flashes the rail that will disappear.",
     "At half ward the Keeper alternates rails faster, but leaves the center safe.",
     "The fog thins; the road remains visible for one breath."},
    {"Xibalba",
     {{{Role::Ambusher, Tell::GroundRune, Counter::KeepMoving, 115.f, .62f, .92f, 0, "Bat Courtier", "Hides beside spike lanes and punishes hesitation.", "A dust ring appears before the courtier bursts forward.", "Jump over the burst; it cannot follow while spikes are raised."},
       {Role::Artillery, Tell::VenomDrip, Counter::ChangeElevation, 310.f, .9f, 1.05f, 0, "House of Knives", "Marks a platform before a falling blade volley.", "A thin red line appears above the marked stone.", "Leave the marked height before the blades fall."},
       {Role::Bulwark, Tell::RaisedArms, Counter::CrossBehind, 68.f, .78f, 1.2f, 1, "Macaw Mask Bearer", "Guards the stair to the next trial.", "The mask tilts back before a forward blast.", "Cross behind during the tilt; the blast cannot turn."},
       {Role::Boss, Tell::EyeGlow, Counter::LureIntoHazard, 225.f, 1.02f, 1.45f, 2, "Lord of the Cold House", "Uses the spike floor as part of the attack pattern.", "A cold blue eye opens before the floor rises.", "Lure the lord across a raised spike lane, then strike during its retreat."}}},
     "The Courtier rushes while the House of Knives marks a falling volley. Take the upper route and let the burst pass below.",
     "The Cold House Lord chills the floor before its spikes rise.",
     "At half ward the safe lanes rotate, but the blue eye still marks the next rise.",
     "The lords remember the living who crossed their house."},
    {"Ashen Pass",
     {{{Role::Pursuer, Tell::BellPulse, Counter::ChangeElevation, 275.f, .7f, 1.05f, 0, "Cinder Pursuer", "Keeps pressure on the final ascent.", "Its bell rings once before it targets the player's level.", "Change elevation after the ring and it misses the landing."},
       {Role::Artillery, Tell::WindCurl, Counter::KeepMoving, 365.f, .88f, .98f, 0, "Ash Choir", "Fills a route lane with slow falling cinders.", "The singers inhale together; sparks point to the fall line.", "Move outside the sparks, then cross while the choir exhales."},
       {Role::Harrier, Tell::CrouchAndShake, Counter::StompDuringRecovery, 125.f, .56f, .9f, 0, "Coal Kite", "Swoops along the hot front.", "Folds its wings and drops below the player before climbing.", "Stomp during the climb; it cannot attack while recovering."},
       {Role::Boss, Tell::BellPulse, Counter::StrikeAfterProjectile, 245.f, 1.05f, 1.4f, 2, "The Last Huntsman", "Tests all learned tells without a new hidden rule.", "The bell pattern repeats the warnings heard in earlier realms.", "Recognize the old tells; every missed lunge leaves a punish window."}}},
     "The Ash Choir limits safe space while the Cinder Pursuer follows. Wait out the cinder line before changing height.",
     "The Last Huntsman rings the same warning heard in earlier realms.",
     "At half ward it combines two known attacks, but keeps both original tells.",
     "The pursuit ends; the path behind you is yours to remember."}
}};

inline constexpr const RealmEncounter& forRealm(int realmIndex) noexcept {
    const int index = realmIndex < 0 ? 0 : realmIndex >= static_cast<int>(encounters.size())
        ? static_cast<int>(encounters.size()) - 1 : realmIndex;
    return encounters[static_cast<std::size_t>(index)];
}

inline constexpr const Doctrine& foe(int realmIndex, std::size_t foeIndex) noexcept {
    const RealmEncounter& realm = forRealm(realmIndex);
    return realm.foes[foeIndex < realm.foes.size() ? foeIndex : realm.foes.size() - 1];
}

} // namespace MythicBestiary
