#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// Short, reusable voice lines for campaign events. The table is deliberately
// data-only so gameplay code can choose a voice without coupling dialogue to
// rendering. Lines are authored by realm, speaker, and event; callers may use
// the event seed to vary repeated encounters without adding mutable state.
namespace MythicDialogue {

enum class Speaker : std::size_t { WAYFARER, SHADE, WARDEN, WRAITH, COUNT };
enum class Event : std::size_t { ARRIVAL, CHECKPOINT, RELIC, DANGER, DEATH, GATE, CHOICE, COUNT };

struct VoiceSet {
    std::array<std::string_view, 3> lines;
};

struct RealmVoices {
    std::array<std::array<VoiceSet, static_cast<std::size_t>(Event::COUNT)>,
               static_cast<std::size_t>(Speaker::COUNT)> voices;
};

inline constexpr std::array<RealmVoices, 10> realms = [] {
    std::array<RealmVoices, 10> authored{};
    // 1. Tartarus: the prison debt
    authored[0].voices[0][0] = VoiceSet{{"The first lock is bronze; the second is the name you answer to.", "Do not mistake the warden's silence for mercy.", "A chain can hold a body long after its owner has forgotten why."}};
    authored[0].voices[0][1] = VoiceSet{{"This stone remembers the sound of every key turned against you.", "Rest here. Even Tartarus must pause between torments.", "The warden cannot make this ground move beneath your feet."}};
    authored[0].voices[0][2] = VoiceSet{{"The seal bears a sentence no living hand wrote.", "A shard of the prison's first dawn; keep it from the dark.", "The bronze remembers the smith who made it, not the king who ordered it."}};
    authored[0].voices[0][3] = VoiceSet{{"The bars are open. The keeper still believes you belong inside.", "A broken halo means the warden has chosen a side.", "The lower stair is falling. Take the high stones."}};
    authored[0].voices[0][4] = VoiceSet{{"Death here is a door that returns you to the last stone.", "The shade cannot follow you through every fall.", "Remember where the ground held. The prison forgets nothing."}};
    authored[0].voices[0][5] = VoiceSet{{"The gate opens for proof, not pleading.", "A warden defeated is not a sentence lifted.", "Carry the freed breath onward; the next lock is not bronze."}};
    authored[0].voices[0][6] = VoiceSet{{"Free the chained soul, or leave it to count the bars alone.", "The keeper guards a prisoner, but who guards the keeper?", "You may break the ward without breaking the one inside."}};
    authored[0].voices[1][0] = VoiceSet{{"The river begins beneath this cell. I heard it before I heard my name.", "I cannot tell you who built the prison. The stones will not speak of them.", "The little ember in your palm is older than the chain."}};
    authored[0].voices[1][1] = VoiceSet{{"For one breath, the wall is not closing in.", "I will remember this stone if I lose my way again.", "A rest is still a choice, even here."}};
    authored[0].voices[1][2] = VoiceSet{{"That shard is a piece of my first memory. It was not always sorrow.", "Keep the light. I have carried it long enough.", "It shows the shape of the lock before the metal was forged."}};
    authored[0].voices[1][3] = VoiceSet{{"Do not strike the bars. The warden listens through them.", "He cannot see the living unless the ember shines.", "When the halo flares, move beneath its gaze."}};
    authored[0].voices[1][4] = VoiceSet{{"I was not ready to return. Thank you for making the path back.", "I will spend the borrowed breath carefully.", "The fall is not the end while one of us remembers the way."}};
    authored[0].voices[1][5] = VoiceSet{{"Go. I will not call this freedom until the gate is behind you.", "The river knows your footstep now.", "I will keep the sound of your name, in case the next place takes it."}};
    authored[0].voices[1][6] = VoiceSet{{"Leave me, and the prison wins nothing it has not already taken.", "A hand on the chain is enough. You need not promise more.", "If you free me, I can lend you one breath. No more."}};
    authored[0].voices[2][0] = VoiceSet{{"I was set here to guard a door. I have forgotten what lies beyond it.", "You carry the smell of rain. Tartarus has no weather.", "The halo is a mark of office. The crack is the only part that is mine."}};
    authored[0].voices[2][1] = VoiceSet{{"Step on the sigil and I will know you have returned.", "I was told this stone would never fail. It has outlived the oath.", "You may rest. The prison has no need to hurry."}};
    authored[0].voices[2][2] = VoiceSet{{"That light belongs to the condemned. Put it down.", "The seal is evidence. The court has been dust for an age.", "Do not carry the prison's memory where it can be read."}};
    authored[0].voices[2][3] = VoiceSet{{"You strike the chain; I feel the blow.", "The halo is bright because the prisoner is near.", "I am not the only thing behind these bars."}};
    authored[0].voices[2][4] = VoiceSet{{"Return. The sentence is not complete.", "A fall is not a verdict.", "I was ordered to count every attempt."}};
    authored[0].voices[2][5] = VoiceSet{{"The door opens. My duty does not.", "You have passed the keeper; you have not passed judgment.", "The river will ask what you did with the key."}};
    authored[0].voices[2][6] = VoiceSet{{"Break the lock, if you must. Do not call it kindness.", "The prisoner once held the key. Ask why it was taken.", "I can release the chain. I cannot release its history."}};
    authored[0].voices[3][0] = VoiceSet{{"You begin where the world keeps its oldest debt.", "The keeper has a cracked halo. Strike the seam, not the plate.", "The first prison is a lesson: every guard has a wound."}};
    authored[0].voices[3][1] = VoiceSet{{"You stopped where the chain cannot reach. Interesting.", "The warden counts stillness as surrender. Prove otherwise.", "Your breath will be easier to find when you have earned it."}};
    authored[0].voices[3][2] = VoiceSet{{"The shard is a memory, not a weapon. Do not let it be weighed.", "You carry one piece of the old sentence. I will find the rest.", "The seal remembers the first escape. It ended badly."}};
    authored[0].voices[3][3] = VoiceSet{{"The prisoner is not the only one bound here.", "When the halo burns, its guard will lunge. Step through the opening.", "I am behind you, even when you cannot see me."}};
    authored[0].voices[3][4] = VoiceSet{{"A fall returns you to the last promise you kept.", "Get up. The warden is already deciding what your return means.", "You have not died while the shade still speaks."}};
    authored[0].voices[3][5] = VoiceSet{{"The gate opens. I will meet you where the river narrows.", "The warden's vow broke before its armor did.", "Carry the key. Leave the sentence."}};
    authored[0].voices[3][6] = VoiceSet{{"Free the shade and I will have to hunt two names.", "Leave it chained, and I will call that the safer choice.", "Choose quickly; the lock has heard us."}};
    // 2. Styx: the negotiated crossing
    authored[1].voices[0][0] = VoiceSet{{"The river takes no coin that was not earned by a living hand.", "These stones drift toward an unseen shore. Follow their slow turn.", "Do not look for a ferryman; listen for the current beneath the stone."}};
    authored[1].voices[0][1] = VoiceSet{{"The current cannot carry you while both feet are still.", "Let the checkpoint hold your place against the water.", "The river has not learned this stone's name."}};
    authored[1].voices[0][2] = VoiceSet{{"The shard shows two shores and no bridge between them.", "A river remembers every crossing, even those made in fear.", "This light belongs to the drowned road, not the ferry."}};
    authored[1].voices[0][3] = VoiceSet{{"The stones shift after the ripple passes. Move on its second beat.", "The Wraith waits where the current changes direction.", "A broken stepping stone is a question; answer before it sinks."}};
    authored[1].voices[0][4] = VoiceSet{{"The current returns the living to the last safe bank.", "You fell downstream, but the river has not claimed your name.", "Stand again. The ferry has not sounded its bell."}};
    authored[1].voices[0][5] = VoiceSet{{"The shore accepts your weight, not your apology.", "The Styx parts for a living footstep once, then closes.", "No fare was paid. You earned the passage yourself."}};
    authored[1].voices[0][6] = VoiceSet{{"You can cross quickly or cross with the ferryman's mark.", "A promise made on this shore follows you farther than a coin.", "The river asks which name you are willing to leave behind."}};
    authored[1].voices[1][0] = VoiceSet{{"I heard a bell from the far bank. It rang before the river existed.", "The drowned leave their stories on the stones; I can hear them move.", "If you reach the other side, do not say the water is empty."}};
    authored[1].voices[1][1] = VoiceSet{{"The current is quieter here. I can hear my own voice again.", "This stone held me once before. I thought it was a dream.", "Rest while the river forgets to pull."}};
    authored[1].voices[1][2] = VoiceSet{{"That shard shines with a reflection of a shore I never reached.", "I remember a boat, but not the face that rowed it.", "Keep it. The river may try to trade for it."}};
    authored[1].voices[1][3] = VoiceSet{{"The water rises when the stones turn. Watch the silver line.", "The Wraith is learning to cross without a boat.", "If the current takes you, aim for the lit stone."}};
    authored[1].voices[1][4] = VoiceSet{{"I have fallen into this river more times than I can count.", "The checkpoint keeps the current from rewriting the beginning.", "You came back. That is a kind of crossing."}};
    authored[1].voices[1][5] = VoiceSet{{"The far bank has no welcome, but it has ground.", "The river will tell the next place you passed.", "Go before it asks for the shard back."}};
    authored[1].voices[1][6] = VoiceSet{{"A boat can carry two, but the river will remember both fares.", "I will cross beside you if you offer your name to the water.", "Leave me here, and I will wait without asking why."}};
    authored[1].voices[2][0] = VoiceSet{{"No toll, no passage. That is what they taught me to say.", "The stones are not a bridge; they are the river's patience.", "I can hear your heart over the current."}};
    authored[1].voices[2][1] = VoiceSet{{"This stone is fixed for a time. Do not mistake that for safety.", "You stopped where the ferry cannot turn.", "I will not take your checkpoint as payment."}};
    authored[1].voices[2][2] = VoiceSet{{"The shard is counterfeit: it reflects a shore that never was.", "Return the river's memory to me.", "A bright thing is not always a fare."}};
    authored[1].voices[2][3] = VoiceSet{{"I will move the stones when you look away.", "The current has no rhythm. That is what makes it honest.", "Your pursuer has learned the river's turn."}};
    authored[1].voices[2][4] = VoiceSet{{"The water gives back what it has not yet named.", "I have seen you fall. I have seen you return.", "No fare is collected from the dead who are not mine."}};
    authored[1].voices[2][5] = VoiceSet{{"You crossed without paying. The river will remember the insult.", "The far bank is not the end of the crossing.", "I cannot stop the gate from opening."}};
    authored[1].voices[2][6] = VoiceSet{{"Give me a name, and I will give you a shore.", "The shade can cross if you tie it to your breath.", "You may refuse. The current will still move."}};
    authored[1].voices[3][0] = VoiceSet{{"The river cannot predict you while you keep moving.", "I will meet you at the turning stone.", "You look down when the bridge shifts. I will use that."}};
    authored[1].voices[3][1] = VoiceSet{{"You found a dry stone. I will wait above the spray.", "The current slows your landing; I can still catch you.", "The ferry's shadow is a better refuge than its deck."}};
    authored[1].voices[3][2] = VoiceSet{{"The shard reflects the moment before you chose to cross.", "I see the shore you left, but not the one ahead.", "Keep the memory; it makes your direction legible."}};
    authored[1].voices[3][3] = VoiceSet{{"The river tilts the stones; my strike will follow the tilt.", "When I raise my arm, the current will turn. Jump after it does.", "You cannot outswim me. You can outread the bank."}};
    authored[1].voices[3][4] = VoiceSet{{"The current sends you back to the last stone. Again.", "Your return leaves ripples I can follow.", "I know the sound of your fall now."}};
    authored[1].voices[3][5] = VoiceSet{{"You crossed the Styx without my permission.", "I will find you beyond the next shore.", "The river has taken your scent and given it back to me."}};
    authored[1].voices[3][6] = VoiceSet{{"Give me the ferryman's token and I will stop the hunt.", "Trust the boat, and I will strike from below.", "Refuse every fare. The current is the only honest witness."}};
    // 3. Asphodel: memory among ash
    authored[2].voices[0][0] = VoiceSet{{"The flowers turn toward whatever name you fear to forget.", "The ash road is older than the gate at its end.", "Every fallen soul left one warm stone behind."}};
    authored[2].voices[0][1] = VoiceSet{{"This flower will not wilt while you stand here.", "Rest; the plain has no wind on this hill.", "The ashes pause with you."}};
    authored[2].voices[0][2] = VoiceSet{{"The shard carries a voice without a mouth.", "This is not treasure. It is the last thing someone remembered.", "The flower's shadow points toward the next crossing."}};
    authored[2].voices[0][3] = VoiceSet{{"Do not follow the pale flame. It marks a false step.", "The dead move when you stop looking at them.", "The ash is thin over the broken stone."}};
    authored[2].voices[0][4] = VoiceSet{{"You return with ash on your hands, but not on your name.", "The plain recognizes the path you took before.", "A fall does not erase a remembered choice."}};
    authored[2].voices[0][5] = VoiceSet{{"The road keeps your footprints, even after the wind.", "The next gate opens for the living and the remembered.", "Leave one flower standing for those who cannot climb."}};
    authored[2].voices[0][6] = VoiceSet{{"Speak a name aloud, or let the dead keep it.", "You can carry one memory forward; choose whose.", "A promise to the nameless still counts."}};
    authored[2].voices[1][0] = VoiceSet{{"I thought I was alone here. Then the flowers began saying my name.", "The old souls are quiet because no one asks their stories.", "There is a child beneath the ash who remembers the sun."}};
    authored[2].voices[1][1] = VoiceSet{{"The flowers are still. I can rest without hearing the road.", "You have made a place that does not forget us.", "For this breath, I am more than a shadow."}};
    authored[2].voices[1][2] = VoiceSet{{"I remember the first rain now. It smelled like stone.", "This shard is a piece of my life before the crossing.", "Keep it; I would rather be remembered than complete."}};
    authored[2].voices[1][3] = VoiceSet{{"The pale flames are not souls. They are bait.", "The Wraith walks without leaving ash behind.", "There is a hollow under the bright flowers."}};
    authored[2].voices[1][4] = VoiceSet{{"I remember falling, but not the fear this time.", "The flowers kept your name while you were gone.", "You came back for a reason. Keep it close."}};
    authored[2].voices[1][5] = VoiceSet{{"The road moves on, but it does not take every memory.", "Carry the shard where the dead cannot see it.", "I will stay until the flowers stop speaking."}};
    authored[2].voices[1][6] = VoiceSet{{"Take the child's memory, or take mine. You cannot keep both.", "I have waited so long that leaving feels like another death.", "Ask the flowers; they remember what I chose."}};
    authored[2].voices[2][0] = VoiceSet{{"The flowers grow over the old road. I have not burned them.", "I was told to guard the living from the dead. The plain changed the order.", "Do not wake the ash with a careless step."}};
    authored[2].voices[2][1] = VoiceSet{{"The checkpoint is a living root. It holds where the plain cannot.", "This is the only stone the fire has not claimed.", "You may stop here without owing anyone."}};
    authored[2].voices[2][2] = VoiceSet{{"The shard belongs to a voice still waiting in the flower field.", "Take it and that voice will know you heard it.", "You cannot return the memory by leaving the gem."}};
    authored[2].voices[2][3] = VoiceSet{{"The ash hides a sinkhole beneath the red bloom.", "The pale lights will follow your shadow, not your body.", "My armor is cold; the fire here is not."}};
    authored[2].voices[2][4] = VoiceSet{{"You have seen this field before. It has seen you too.", "Stand again. The roots remember your weight.", "A second chance is not the same as forgiveness."}};
    authored[2].voices[2][5] = VoiceSet{{"The gate is clear. Do not let the wind erase the names.", "The field has not chosen you. It has allowed you through.", "Carry one story, not the whole plain."}};
    authored[2].voices[2][6] = VoiceSet{{"I can give you the child's path, but not the child's name.", "There are too many souls to rescue. Choose one to remember.", "If you turn back, the flowers will keep the road open."}};
    authored[2].voices[3][0] = VoiceSet{{"The ash knows which way you will fall.", "I will strike when you turn to read the flowers.", "Do not mistake remembrance for protection."}};
    authored[2].voices[3][1] = VoiceSet{{"The flowers are watching you rest.", "Your pause has a shape. I can follow it.", "The checkpoint keeps the ash from closing in."}};
    authored[2].voices[3][2] = VoiceSet{{"That shard has learned a name I had buried.", "I want the memory, not the stone.", "You can carry the voice. I will carry the silence."}};
    authored[2].voices[3][3] = VoiceSet{{"The false flames flare before the ground gives way.", "I will make the field answer your step.", "Watch the ash fall upward; the stone below is unsafe."}};
    authored[2].voices[3][4] = VoiceSet{{"The flowers repeat your last choice.", "You cannot keep returning unchanged.", "I will wait where the path begins again."}};
    authored[2].voices[3][5] = VoiceSet{{"The plain opens its road. I will not.", "I have your scent in the ash now.", "The next realm has roots deeper than this field."}};
    authored[2].voices[3][6] = VoiceSet{{"Take the child's story; I will take the shade.", "Remember me, and the field will remember you.", "Let the flowers decide which of us leaves."}};
    // 4. Duat: the night journey
    authored[3].voices[0][0] = VoiceSet{{"The sun travels here at night, and still it casts a shadow.", "Each gate asks a different question. Do not answer them all the same.", "The boat is not a refuge; it is a promise that must be rowed."}};
    authored[3].voices[0][1] = VoiceSet{{"The star on this stone is the same one above the western door.", "Rest while the river of night keeps its course.", "The checkpoint remembers which gate you passed."}};
    authored[3].voices[0][2] = VoiceSet{{"This shard shows a scale, but no heart upon it.", "The Duat records a passage by its choices, not its speed.", "Keep the memory turned toward the sun."}};
    authored[3].voices[0][3] = VoiceSet{{"The gate is open only while the dark current runs outward.", "The shadows rise after the lantern dims.", "Do not stand in the boat's path when it returns."}};
    authored[3].voices[0][4] = VoiceSet{{"The night journey returns you to the last named gate.", "The sun has not left you; it is below the horizon.", "Your path is still recorded here."}};
    authored[3].voices[0][5] = VoiceSet{{"The next gate opens at the sun's turning.", "You have passed the night watch without losing your name.", "The boat will carry no one who refuses to row."}};
    authored[3].voices[0][6] = VoiceSet{{"Take the lantern, or take the oar. Each reveals a different door.", "You may trust the guide or the star. They disagree tonight.", "The gate will not wait for a perfect answer."}};
    authored[3].voices[1][0] = VoiceSet{{"My mother said the sun crossed here every night. I thought she meant the sky.", "There are twelve gates, but the dark has more than twelve names.", "If the boat reaches the horizon, I can hear the morning."}};
    authored[3].voices[1][1] = VoiceSet{{"The star on this stone is familiar. I used to call it home.", "I can rest without fearing the dark will take the route.", "Thank you for letting the boat wait."}};
    authored[3].voices[1][2] = VoiceSet{{"The shard remembers sunrise, though it has never seen it here.", "I hear a name inside the gold; it is not mine.", "Keep it near the water. The current will explain the rest."}};
    authored[3].voices[1][3] = VoiceSet{{"When the lantern gutters, the second gate opens.", "The shade is walking backward through the current.", "The boat needs a hand on the left oar."}};
    authored[3].voices[1][4] = VoiceSet{{"I fell at the third gate once. This time I know where the current turns.", "You came back under the same star.", "The night has not erased your passage."}};
    authored[3].voices[1][5] = VoiceSet{{"I can see the sun's edge from here. It is not the same as morning.", "The next shore is colder than this river.", "Keep the shard dry, if you can."}};
    authored[3].voices[1][6] = VoiceSet{{"Trust the lantern, and I will follow the star.", "Choose the oar; I will keep the boat straight.", "I can no longer tell which guide is telling the truth."}};
    authored[3].voices[2][0] = VoiceSet{{"The gate has a name. You have not learned it yet.", "Do not point the lantern at the water; it will look back.", "The current counts your steps for the scales."}};
    authored[3].voices[2][1] = VoiceSet{{"The checkpoint is aligned with the western gate.", "The light here is measured, not given.", "You may rest while the sun is below us."}};
    authored[3].voices[2][2] = VoiceSet{{"The shard is an entry in the ledger of the night journey.", "It records a choice that was never made.", "The scales are not fooled by a bright stone."}};
    authored[3].voices[2][3] = VoiceSet{{"The lantern's shadow marks the safe side of the gate.", "The water is rising behind the boat.", "You must cross before the second horn."}};
    authored[3].voices[2][4] = VoiceSet{{"The gate returns what has not been weighed.", "Your fall is recorded; your return is too.", "The night journey is not a sentence."}};
    authored[3].voices[2][5] = VoiceSet{{"One gate yields. The ledger remains open.", "The next realm will weigh your memory differently.", "You have crossed the night without claiming its throne."}};
    authored[3].voices[2][6] = VoiceSet{{"Take the lantern and lose the star, or keep the star and trust the dark.", "The guide will not choose for you.", "Both gates lead onward; only one leads back."}};
    authored[3].voices[3][0] = VoiceSet{{"I will strike when the lantern turns toward the water.", "The gate's rhythm is slower than your fear.", "The current will expose your landing. I will meet it there."}};
    authored[3].voices[3][1] = VoiceSet{{"The checkpoint puts you beyond the first gate. I will take the second.", "Even the night needs a place to pause.", "I can see your star from this bank."}};
    authored[3].voices[3][2] = VoiceSet{{"The shard records every step. It does not record why.", "I know the name that stone refuses to say.", "Bring it to the far gate; then you will understand."}};
    authored[3].voices[3][3] = VoiceSet{{"When the lantern dims, the gate opens. When it brightens, move.", "I am not the shade in the water.", "The oar will not save you from a direct strike."}};
    authored[3].voices[3][4] = VoiceSet{{"The night gives you back to the last gate.", "I will keep count until you stop returning.", "The sun is not a witness here."}};
    authored[3].voices[3][5] = VoiceSet{{"You left the Duat with an unbalanced ledger.", "I will follow the boat's wake.", "The next crossing has no water to hide in."}};
    authored[3].voices[3][6] = VoiceSet{{"Take the lantern; I will take the star from you.", "Trust your guide, and I will prove it false.", "Choose a route. I have already chosen mine."}};
    // 5. Osiris Hall: measure without absolution
    authored[4].voices[0][0] = VoiceSet{{"The scales measure the weight you carry, not the weight you deserve.", "Ice preserves a verdict long after the judge is gone.", "The spring is a gift; the frozen stair is a test."}};
    authored[4].voices[0][1] = VoiceSet{{"This stone is warm beneath the frost. Remember that difference.", "Rest before the scales ask their question.", "The hall has not yet decided what your heart weighs."}};
    authored[4].voices[0][2] = VoiceSet{{"The shard holds an unfinished judgment.", "A memory can be heavy without being guilty.", "Keep the gold; do not mistake it for absolution."}};
    authored[4].voices[0][3] = VoiceSet{{"The ice breaks from the center outward.", "The Warden's armor has the same crack as the scale.", "A clean path can still lead to a fall."}};
    authored[4].voices[0][4] = VoiceSet{{"The hall returns you to the last stable stone.", "Your name is not written on the scale yet.", "Stand again; the judgment is not the journey."}};
    authored[4].voices[0][5] = VoiceSet{{"The scale is level, but the gate is not kind.", "You leave with no verdict. That is not the same as innocence.", "The cold releases what it cannot keep."}};
    authored[4].voices[0][6] = VoiceSet{{"Speak your truth, or carry the silence forward.", "A name weighs less when it is shared.", "The hall can judge your acts, never your reason."}};
    authored[4].voices[1][0] = VoiceSet{{"I once feared the scale. Now I fear what it cannot measure.", "The spring is warm because someone kept it flowing.", "The frozen hall is full of people waiting for an answer."}};
    authored[4].voices[1][1] = VoiceSet{{"My hands are warm here. I had forgotten they could be.", "The checkpoint sits beside the only living water.", "I will rest while the scale is still."}};
    authored[4].voices[1][2] = VoiceSet{{"I remember the face of the one who judged me. It was my own.", "This shard has no verdict inside it.", "Keep it; I do not want to be weighed by a memory."}};
    authored[4].voices[1][3] = VoiceSet{{"The ice cracks when the Warden lifts its shield.", "Do not jump toward the scale; the floor is hollow there.", "The spring gives you a second route upward."}};
    authored[4].voices[1][4] = VoiceSet{{"I return with the same heart and a different fear.", "The hall does not ask me to be perfect.", "You came back to the place where the water lives."}};
    authored[4].voices[1][5] = VoiceSet{{"The scale has stopped moving. I do not know what that means.", "We can leave without calling ourselves forgiven.", "The next roots will hold our footsteps."}};
    authored[4].voices[1][6] = VoiceSet{{"Tell the hall what you did, or let it keep guessing.", "I will stand beside you if you name the loss.", "Silence protected me once. It may not protect you."}};
    authored[4].voices[2][0] = VoiceSet{{"I was appointed to weigh the dead. The living keep arriving.", "The scales do not know mercy; only measure.", "The spring beneath the hall is not part of my sentence."}};
    authored[4].voices[2][1] = VoiceSet{{"This stone is outside the scale's shadow.", "You may rest here without changing the balance.", "The checkpoint has been set against the frost."}};
    authored[4].voices[2][2] = VoiceSet{{"That shard is not an argument. It is a witness.", "The memory has more weight than its gold.", "Bring it forward if you want the hall to remember."}};
    authored[4].voices[2][3] = VoiceSet{{"The ice will crack if you strike the left plate.", "The spring path is slower but sound.", "Do not follow the bright seam across the floor."}};
    authored[4].voices[2][4] = VoiceSet{{"The scale records the fall, not the return.", "The hall has no place for your name yet.", "There is no shame in beginning the measure again."}};
    authored[4].voices[2][5] = VoiceSet{{"You may pass; no verdict has been entered.", "The gate will not call you innocent.", "A balanced scale is not a closed case."}};
    authored[4].voices[2][6] = VoiceSet{{"Tell the truth, and the hall will preserve it.", "Withhold it, and the record will remain incomplete.", "I cannot choose which record you leave behind."}};
    authored[4].voices[3][0] = VoiceSet{{"Your heart is not heavy enough to stop me.", "The scale tips when you rush the frozen plate.", "I will attack where the ice is thinnest."}};
    authored[4].voices[3][1] = VoiceSet{{"You found warmth. I will wait until you leave it.", "The spring does not conceal your footsteps.", "A checkpoint only fixes the ground, not the judgment."}};
    authored[4].voices[3][2] = VoiceSet{{"The shard reveals a crack in the scale's beam.", "Keep the witness; I will break the balance.", "The memory makes you look backward."}};
    authored[4].voices[3][3] = VoiceSet{{"When the left plate lifts, the right stair will fracture.", "The ice announces its break with a low groan.", "You can dodge the lunge by landing on the warm stone."}};
    authored[4].voices[3][4] = VoiceSet{{"The hall returns you to the last measure.", "I will count the times you rise.", "The scale has not weighed your resolve."}};
    authored[4].voices[3][5] = VoiceSet{{"The judgment is unfinished. I will finish it later.", "The next tree has no scales, only roots.", "Leave the cold with your name intact."}};
    authored[4].voices[3][6] = VoiceSet{{"Tell the truth; it will not save you from the strike.", "Keep silent; I will make the choice visible.", "The hall will remember whichever path you take."}};
    // 6. Yggdrasil: roots between worlds
    authored[5].voices[0][0] = VoiceSet{{"The roots are roads before they are trees.", "Every branch carries a world; every world carries a debt.", "The wind is not the tree's voice. Listen beneath it."}};
    authored[5].voices[0][1] = VoiceSet{{"This root is old enough to remember the first frost.", "Rest where the branch thickens; the thin roots sway.", "The tree holds you without promising to keep you."}};
    authored[5].voices[0][2] = VoiceSet{{"The shard remembers the sap before the worlds divided.", "A root can be a road and a wound at once.", "Keep the memory where the wind cannot strip it."}};
    authored[5].voices[0][3] = VoiceSet{{"The branch bends after your weight leaves it.", "The Wraith rides the return sway. Jump on the first bend.", "A cut root grows back in the wrong direction."}};
    authored[5].voices[0][4] = VoiceSet{{"You return to the root that held you last.", "The tree carries your weight in both directions.", "Your fall has become one more ring in its memory."}};
    authored[5].voices[0][5] = VoiceSet{{"The branch points toward a world below the storm.", "The tree lets you pass, but the roots will remember.", "Do not call the road yours because it bore you."}};
    authored[5].voices[0][6] = VoiceSet{{"Take the living branch or the dead one; both will hold once.", "A root can be severed to save the road above it.", "Choose which world you will inconvenience."}};
    authored[5].voices[1][0] = VoiceSet{{"I can hear roots under the ice, under the river, under my own feet.", "The birds know which branch will bend next.", "The tree's shadow falls on worlds that have never seen it."}};
    authored[5].voices[1][1] = VoiceSet{{"This branch is wide enough for two shadows.", "I can rest without being carried away by the wind.", "The tree has made a place for the living here."}};
    authored[5].voices[1][2] = VoiceSet{{"The shard remembers the first seed, but not who planted it.", "It smells of rain before the worlds had names.", "Keep it. I will carry its echo in song."}};
    authored[5].voices[1][3] = VoiceSet{{"The thin branch snaps after the second sway.", "The Wraith is hiding where the bark splits.", "The wind changes before the branch does."}};
    authored[5].voices[1][4] = VoiceSet{{"I returned to the root, and it knew my weight.", "The tree kept your place while you were gone.", "A fall is not a severed branch."}};
    authored[5].voices[1][5] = VoiceSet{{"The next realm is held in the roots below us.", "The tree has not chosen a favorite world.", "I will carry this memory as far as it grows."}};
    authored[5].voices[1][6] = VoiceSet{{"Cut the dead branch, and the path will steady.", "Leave it, and we can cross together once.", "I do not know which world needs the root more."}};
    authored[5].voices[2][0] = VoiceSet{{"Do not cut the living root. It supports more than this road.", "The branch gives way only after your second step.", "This is not a bridge; it is a limb."}};
    authored[5].voices[2][1] = VoiceSet{{"The checkpoint grows from the old root. It cannot be moved.", "This branch has carried heavier things than you.", "Rest. The wind will not reach this hollow."}};
    authored[5].voices[2][2] = VoiceSet{{"The shard belongs to the seed that began this branch.", "A memory can germinate in the wrong world.", "Plant it, and something will grow where the route ends."}};
    authored[5].voices[2][3] = VoiceSet{{"The branch bends before the hazard strikes.", "A broken root swings back harder than a living one.", "Your pursuer learned to move with the wind."}};
    authored[5].voices[2][4] = VoiceSet{{"The tree returns you to the last branch you trusted.", "Your fall has not killed the root.", "The ring of your return is visible now."}};
    authored[5].voices[2][5] = VoiceSet{{"The route branches; both directions lead onward.", "The tree has no gate, only a point where you choose to leave.", "Carry no root with you. It will grow better here."}};
    authored[5].voices[2][6] = VoiceSet{{"Sever the dead limb, or risk the living one.", "I will not ask which world you value more.", "The cut will close after the storm."}};
    authored[5].voices[3][0] = VoiceSet{{"I will strike as the branch swings back.", "Your landing bends the path before you can read it.", "The tree will warn you with leaves; watch the underside."}};
    authored[5].voices[3][1] = VoiceSet{{"The root holds you here. It cannot hold the whole world.", "I will wait above the checkpoint.", "The branch sways even when you stop."}};
    authored[5].voices[3][2] = VoiceSet{{"The shard has a root-shaped crack. It points below.", "Take it to the fork; the tree will answer.", "I can feel the memory growing through your pack."}};
    authored[5].voices[3][3] = VoiceSet{{"The branch snaps on its second return; cross on the first.", "I will lunge with the sway, not against it.", "The wind hides my telegraph, not my landing."}};
    authored[5].voices[3][4] = VoiceSet{{"The root sends you back to the last branch.", "You leave a ring in the bark each time.", "I can follow the marks you make by returning."}};
    authored[5].voices[3][5] = VoiceSet{{"You leave the tree; the roots still reach your shadow.", "The next realm has no branches to soften the fall.", "I will hunt where the ground stops moving."}};
    authored[5].voices[3][6] = VoiceSet{{"Cut the branch and the route steadies. Leave it and I can follow.", "Both choices cost the tree something.", "You cannot save every world with one step."}};
    // 7. Hel: the vanishing bridge
    authored[6].voices[0][0] = VoiceSet{{"The road vanishes behind you because Hel keeps no return path.", "A name spoken here remains after its speaker is gone.", "The pale bridge is a promise made from ice."}};
    authored[6].voices[0][1] = VoiceSet{{"This stone holds its shape through the fog.", "Rest while your footprints are still visible.", "The road will return when you are ready."}};
    authored[6].voices[0][2] = VoiceSet{{"The shard carries a name that the fog tried to swallow.", "Keep it covered; the dead will hear it if it shines.", "A memory is a light the cold cannot extinguish."}};
    authored[6].voices[0][3] = VoiceSet{{"The bridge blinks after the bell, not before it.", "The Wraith follows your last visible footprint.", "Step where the fog thins; the stone is beneath it."}};
    authored[6].voices[0][4] = VoiceSet{{"You return to a place the road had hidden.", "Hel has not crossed your name out.", "The checkpoint is a promise that survives the fog."}};
    authored[6].voices[0][5] = VoiceSet{{"The bridge lets you leave, but not forget.", "The dead of Hel have seen you twice now.", "Carry the name; the next land will test it."}};
    authored[6].voices[0][6] = VoiceSet{{"Speak your name to the fog, or keep it for the gate.", "A lost name can be found, but never returned unchanged.", "You may walk alone, or let the shade call you back."}};
    authored[6].voices[1][0] = VoiceSet{{"The fog sounds like my sister when the wind comes north.", "I was told Hel is a place, but it feels like a decision.", "The road disappears because someone must choose to continue."}};
    authored[6].voices[1][1] = VoiceSet{{"I can see the stone beneath the fog here.", "Thank you for giving the road a name again.", "I will rest before the bridge forgets us."}};
    authored[6].voices[1][2] = VoiceSet{{"The shard holds my sister's name. I thought it was gone.", "Keep it where the cold cannot crack it.", "I can hear her, but I do not know if she is ahead or behind."}};
    authored[6].voices[1][3] = VoiceSet{{"The bell rings once before the bridge blinks.", "The Wraith's shadow is the only thing that stays visible.", "Do not jump toward the pale light; it is mist."}};
    authored[6].voices[1][4] = VoiceSet{{"I fell into the fog and came back to the stone.", "The road remembered you better than it remembered me.", "I will not pretend the return was easy."}};
    authored[6].voices[1][5] = VoiceSet{{"The fog has opened a road to the next world.", "I will say my sister's name once before we go.", "The dead heard us, and did not answer."}};
    authored[6].voices[1][6] = VoiceSet{{"I can give the fog my name so it leaves yours alone.", "Or we can both walk unnamed until the gate.", "I do not know which is kinder."}};
    authored[6].voices[2][0] = VoiceSet{{"The road fades when no living footstep claims it.", "I am not the fog. I only know how to stand inside it.", "The bridge's first stone is always the one you cannot see."}};
    authored[6].voices[2][1] = VoiceSet{{"The checkpoint stone remains when the road is gone.", "This is the only place Hel permits a pause.", "You may rest without naming yourself."}};
    authored[6].voices[2][2] = VoiceSet{{"The shard contains a name that the register rejected.", "The dead are not reduced to their entry in the book.", "Keep the name visible. It is safer than the fog."}};
    authored[6].voices[2][3] = VoiceSet{{"The bridge blinks after the bell's echo fades.", "The safe stones are marked with frost, not light.", "Your pursuer cannot hide its landing."}};
    authored[6].voices[2][4] = VoiceSet{{"The road returns the traveller to its last mark.", "Hel does not confuse a fall with a departure.", "Your name remains in the register."}};
    authored[6].voices[2][5] = VoiceSet{{"The next gate is not a door. It is a place where fog ends.", "You have not been entered among the dead.", "Go while the bridge remembers your weight."}};
    authored[6].voices[2][6] = VoiceSet{{"You may leave your name in the register, or take it with you.", "Both choices will be written down.", "I will not choose what the dead remember."}};
    authored[6].voices[3][0] = VoiceSet{{"Your footprints disappear; your rhythm does not.", "The bell is my windup. The bridge's blink is your opening.", "Do not leap until the fog settles."}};
    authored[6].voices[3][1] = VoiceSet{{"The checkpoint keeps the road visible for one breath.", "I can wait in the fog longer than you can rest.", "The stone is real; the bridge beyond it is not always."}};
    authored[6].voices[3][2] = VoiceSet{{"The shard lets me read your name in the mist.", "I will not say it aloud. I want you to keep it.", "The memory has outlasted its owner."}};
    authored[6].voices[3][3] = VoiceSet{{"After the bell, the near stone fades; take the far one.", "I follow the last footprint, not the next.", "You can turn my hunt into a crossing."}};
    authored[6].voices[3][4] = VoiceSet{{"The fog returns you to the last named stone.", "I know where your rhythm begins again.", "Each return makes your name clearer."}};
    authored[6].voices[3][5] = VoiceSet{{"You leave Hel without giving me your name.", "The fog cannot follow, but I can.", "The next realm has roots to hide you."}};
    authored[6].voices[3][6] = VoiceSet{{"Give Hel your name and I will forget your footsteps.", "Keep it, and I will follow the rhythm.", "The bridge has already chosen to vanish."}};
    // 8. Xibalba: the trial road
    authored[7].voices[0][0] = VoiceSet{{"Xibalba does not hide the test; it hides the rule.", "The spike field rises where the floor is warm.", "A house of trials can still be crossed without becoming its judge."}};
    authored[7].voices[0][1] = VoiceSet{{"This stone marks the pause between houses.", "Rest here; the lords count only choices made in motion.", "The checkpoint is not one of their tests."}};
    authored[7].voices[0][2] = VoiceSet{{"The shard holds the answer to a trial nobody asked you.", "Keep it; the lords will claim it is theirs.", "A secret is safer when it is shared with the living."}};
    authored[7].voices[0][3] = VoiceSet{{"The spikes rise after the third shadow passes.", "The ball court's wall is a safe place only once.", "Watch the torch: blue means the route is false."}};
    authored[7].voices[0][4] = VoiceSet{{"The house returns you to the last threshold.", "You are not the first to fall here, but you may be the first to learn.", "The rule remains after the mistake."}};
    authored[7].voices[0][5] = VoiceSet{{"The ninth gate yields to a traveller who reads the test.", "The lords did not approve your answer. The door did.", "Keep the shard beyond their reach."}};
    authored[7].voices[0][6] = VoiceSet{{"Take the short road with the spikes, or the long road with the watchers.", "The test has no correct answer, only a cost.", "You can refuse the wager, but the house will still stand."}};
    authored[7].voices[1][0] = VoiceSet{{"I heard laughter from the dark house. It was my own voice.", "The ball court has no ball, only a wall that remembers impact.", "The torch changed color while nobody was looking."}};
    authored[7].voices[1][1] = VoiceSet{{"The stone between houses is quiet.", "I can rest before another rule is hidden.", "You have given the dead a place to stop."}};
    authored[7].voices[1][2] = VoiceSet{{"The shard contains an answer my fear kept from me.", "The lords know the secret, but they do not own it.", "Keep it. I will carry the next one."}};
    authored[7].voices[1][3] = VoiceSet{{"The spikes rise on the third shadow. I counted twice.", "The blue torch points toward a trap, not a path.", "The wall is safe until the echo returns."}};
    authored[7].voices[1][4] = VoiceSet{{"I fell because I answered the first question too quickly.", "The house remembers my mistake without repeating it for me.", "Let us try with the rule in mind."}};
    authored[7].voices[1][5] = VoiceSet{{"The lords are still laughing, but the gate is open.", "We have not defeated the house; we have crossed it.", "Leave the answer where another traveller can find it."}};
    authored[7].voices[1][6] = VoiceSet{{"I will take the long road if you take the short one.", "Or we can stay and let the lords grow bored.", "I do not want to wager another name."}};
    authored[7].voices[2][0] = VoiceSet{{"The test is clear. Your attention is not.", "A spike is honest; the shadow that triggers it is not.", "You may study the torch before you choose a house."}};
    authored[7].voices[2][1] = VoiceSet{{"This checkpoint sits between trials, not inside one.", "The lords cannot change this stone's rule.", "Rest without giving them a reaction."}};
    authored[7].voices[2][2] = VoiceSet{{"The shard is an answer written before the question.", "The memory may unmake one of the houses.", "Keep it away from the ball court."}};
    authored[7].voices[2][3] = VoiceSet{{"Blue torch: false route. Amber torch: delayed spikes.", "The wall returns the echo after two beats.", "The safe stone is the one with no shadow."}};
    authored[7].voices[2][4] = VoiceSet{{"The house returns the traveller, not the answer.", "You can learn without passing the test.", "The threshold remains open for your next attempt."}};
    authored[7].voices[2][5] = VoiceSet{{"You passed the gate; the house is not satisfied.", "The lords will prepare a different question next time.", "Leave the answer where the next living hand can reach it."}};
    authored[7].voices[2][6] = VoiceSet{{"Short path: risk. Long path: pursuit.", "The wager changes the trial, not its reward.", "You may choose neither and test the house's patience."}};
    authored[7].voices[3][0] = VoiceSet{{"I will strike after you look toward the torch.", "The spike's shadow is part of my tell; do not miss it.", "The lords change the test. I change the timing."}};
    authored[7].voices[3][1] = VoiceSet{{"A checkpoint lies between us and the next house.", "I will wait until the torch turns blue.", "Your pause is outside the trial, but not outside my reach."}};
    authored[7].voices[3][2] = VoiceSet{{"The shard has a rule written in its reflection.", "Read it before I take it away.", "The lords want you to believe there is only one answer."}};
    authored[7].voices[3][3] = VoiceSet{{"Third shadow, then spikes. The echo comes two beats later.", "The ball court wall will save you once.", "I will meet you where the false route narrows."}};
    authored[7].voices[3][4] = VoiceSet{{"The house returns you to the same question.", "You have learned the shape of the trap.", "I will change my approach, not the rule."}};
    authored[7].voices[3][5] = VoiceSet{{"The gate opens. I will wait outside the house.", "You passed the test, not the hunt.", "Xibalba keeps its answers longer than its dead."}};
    authored[7].voices[3][6] = VoiceSet{{"Short road: I can corner you. Long road: I can wait.", "You can refuse, but the house will still close behind you.", "Choose the cost. I will choose the moment."}};
    // 9. The Ashen Pass: the closing front
    authored[8].voices[0][0] = VoiceSet{{"The ash front has no hunger; it only moves.", "The wind carries the dead uphill behind you.", "The safest route is the one you can finish before the sky changes."}};
    authored[8].voices[0][1] = VoiceSet{{"This stone is above the ash for now.", "Rest while the wind turns east.", "The pass does not forgive a long pause."}};
    authored[8].voices[0][2] = VoiceSet{{"The shard is warm because it remembers a world before the fire.", "Keep it close; ash will bury any light left behind.", "The wind cannot erase what the stone has recorded."}};
    authored[8].voices[0][3] = VoiceSet{{"The red gust comes before the ash wall.", "The Wraith rides the front's shadow.", "The broken platform will hold until the second gust."}};
    authored[8].voices[0][4] = VoiceSet{{"The checkpoint returns you above the ash line.", "You fell, but the front is still behind you.", "Stand quickly; the wind has not stopped."}};
    authored[8].voices[0][5] = VoiceSet{{"You outran the front without outrunning the dead.", "The next gate is clear of ash, not of consequence.", "Leave a marker for those who follow the wind."}};
    authored[8].voices[0][6] = VoiceSet{{"Take the low route and move faster, or the high route and risk the gust.", "You can save the shard or save your time.", "The pass is narrowing while you choose."}};
    authored[8].voices[1][0] = VoiceSet{{"I can taste the ash before I see the front.", "The dead behind us do not make a sound.", "The wind carries pieces of the old road."}};
    authored[8].voices[1][1] = VoiceSet{{"This stone is above the ash. I can breathe here.", "You returned me to the ridge before the wind changed.", "I will rest quickly."}};
    authored[8].voices[1][2] = VoiceSet{{"The shard remembers a blue sky. I had forgotten its color.", "Keep it dry, though there is no rain here.", "I will not let the wind take this memory."}};
    authored[8].voices[1][3] = VoiceSet{{"The red gust came first. We have one crossing before the wall.", "The broken platform is still holding.", "The Wraith is not walking; it is riding the ash."}};
    authored[8].voices[1][4] = VoiceSet{{"I fell behind the front and heard no impact.", "The checkpoint brought me back above the line.", "Thank you for not letting the wind choose my ending."}};
    authored[8].voices[1][5] = VoiceSet{{"The ash is behind us, but the dead still know the road.", "I can see a gate beyond the haze.", "Carry the shard where the next wind cannot reach it."}};
    authored[8].voices[1][6] = VoiceSet{{"I will take the high route. The shard matters more than speed.", "You take the low road; I will meet you at the gate.", "If we split, remember the red gust comes first."}};
    authored[8].voices[2][0] = VoiceSet{{"The front moves at a constant pace. It is your hesitation that changes.", "This ridge is high enough to survive the next gust.", "Do not wait for the ash to clear; it will not."}};
    authored[8].voices[2][1] = VoiceSet{{"The checkpoint is above the current front.", "This stone will stay until the next level begins.", "Rest, but keep one eye on the wind."}};
    authored[8].voices[2][2] = VoiceSet{{"The shard remembers clean air. It is rare evidence.", "Carry it; the pass has no archive.", "The ash will cover every other record."}};
    authored[8].voices[2][3] = VoiceSet{{"Red gust, ash wall, then falling debris.", "The broken platform is safe only before the second gust.", "The pursuer uses the shadow under the wall."}};
    authored[8].voices[2][4] = VoiceSet{{"The ridge returns you above the ash line.", "You can still outrun the front if you move now.", "The dead behind you do not slow it."}};
    authored[8].voices[2][5] = VoiceSet{{"The pass has been crossed; the front continues without you.", "No victory stops the wind.", "The gate is built beyond the reach of this ash."}};
    authored[8].voices[2][6] = VoiceSet{{"Low road saves time and exposes you to the wall.", "High road saves the shard and spends your breath.", "I will not choose which loss is lighter."}};
    authored[8].voices[3][0] = VoiceSet{{"The red gust is my signal. The wall is my cover.", "I will strike while the ash hides your landing.", "You can outrun the front; you cannot outrun its shadow."}};
    authored[8].voices[3][1] = VoiceSet{{"The ridge gives you a place to pause.", "I will wait where the front turns east.", "Your checkpoint is a marker on my map."}};
    authored[8].voices[3][2] = VoiceSet{{"The shard has a blue sky inside it.", "I will take it after the next gust.", "The ash cannot cover what you carry."}};
    authored[8].voices[3][3] = VoiceSet{{"Second gust breaks the platform. Cross before the first red burst fades.", "The wall hides my lunge, not the falling stone.", "Move after the debris hits, not before."}};
    authored[8].voices[3][4] = VoiceSet{{"The ridge returns you above the ash, again.", "The front has not slowed. Neither have I.", "Your return costs time; make it count."}};
    authored[8].voices[3][5] = VoiceSet{{"The gate is clear. The front is not defeated.", "I will find another road through the ash.", "The last realm has no weather to hide me."}};
    authored[8].voices[3][6] = VoiceSet{{"Take the high route, and I can follow the ridge.", "Take the low road, and the front will close behind us.", "Your choice changes my angle, not my pursuit."}};
    // 10. The Last Gate: a mirror and a vow
    authored[9].voices[0][0] = VoiceSet{{"The last gate is not a destination. It is a mirror with a lock.", "You have carried ten memories; now choose which one speaks.", "The way ends only when you stop answering it."}};
    authored[9].voices[0][1] = VoiceSet{{"This stone stands outside the gate's shadow.", "Rest before the last question; it is not timed.", "I will wait while you decide what you brought here."}};
    authored[9].voices[0][2] = VoiceSet{{"The last shard contains no new memory. It holds the first one whole.", "All ten voices fit in this small light.", "Keep it until the Wraith asks what it means."}};
    authored[9].voices[0][3] = VoiceSet{{"The Wraith uses the habit you repeated most.", "Change your rhythm after the first lunge.", "The gate's lock turns when the armor breaks."}};
    authored[9].voices[0][4] = VoiceSet{{"The last stone returns you to yourself, not to the beginning.", "You have already crossed every other realm.", "Stand again with all the names you kept."}};
    authored[9].voices[0][5] = VoiceSet{{"The gate opens only after the Wraith's vow is broken.", "You may leave, or stay and carry the memories onward.", "No one can tell you which ending is kinder."}};
    authored[9].voices[0][6] = VoiceSet{{"Open the gate and let the journey end, or keep it sealed and wander.", "Choose one memory to leave at the threshold.", "The Wraith will accept any answer that is yours."}};
    authored[9].voices[1][0] = VoiceSet{{"I remember the first stone now. It was warm, not golden.", "The Wraith has been following the names we carried.", "The last gate sounds like a door closing from the other side."}};
    authored[9].voices[1][1] = VoiceSet{{"This stone is quiet. There is no road behind us now.", "I can rest without hearing the next realm call.", "Thank you for carrying the memories this far."}};
    authored[9].voices[1][2] = VoiceSet{{"The first memory was not mine, but I know it now.", "The shard has returned every voice I lost.", "Let me keep one name after the gate opens."}};
    authored[9].voices[1][3] = VoiceSet{{"The Wraith leans toward whichever move you repeat.", "Change your landing after its first strike.", "Its broken armor is the only honest sign it gives."}};
    authored[9].voices[1][4] = VoiceSet{{"I fell at the last stone and came back with every name.", "The journey did not make the return smaller.", "The gate still knows we are here."}};
    authored[9].voices[1][5] = VoiceSet{{"I will cross with you, or I will keep the threshold.", "The memories are safe if someone remembers them.", "You may go without asking me to follow."}};
    authored[9].voices[1][6] = VoiceSet{{"Leave one name with me, and I will guard it.", "Take every memory, and I will walk empty-handed.", "I have waited for this choice longer than I knew."}};
    authored[9].voices[2][0] = VoiceSet{{"The lock has ten teeth. Each belongs to a place you crossed.", "The gate does not judge the journey; it records it.", "I was built to close this door, not to decide what comes after."}};
    authored[9].voices[2][1] = VoiceSet{{"This stone is beyond the lock's reach.", "The checkpoint will hold until you choose.", "There is no punishment for waiting here."}};
    authored[9].voices[2][2] = VoiceSet{{"The final shard is a record of the first crossing.", "It cannot be used as a key until the vow is broken.", "All ten memories are written inside its light."}};
    authored[9].voices[2][3] = VoiceSet{{"The Wraith attacks the move you favor. Change it after the tell.", "Its armor opens after a grounded strike.", "The gate's teeth turn one by one as the vow weakens."}};
    authored[9].voices[2][4] = VoiceSet{{"The final stone returns you to the threshold.", "The lock is still closed; the choice is not lost.", "Your passage has been recorded in full."}};
    authored[9].voices[2][5] = VoiceSet{{"The gate has opened. I will not name what waits beyond it.", "The record is complete, but not sealed.", "You may pass without becoming the keeper."}};
    authored[9].voices[2][6] = VoiceSet{{"Leave a memory, and the gate will preserve it.", "Carry every name, and the lock will remember your burden.", "The choice belongs to the traveller, not the keeper."}};
    authored[9].voices[3][0] = VoiceSet{{"I learned your habit before you learned mine.", "The last fight is not a test of strength; it is a test of pattern.", "Repeat your best move and I will be waiting there."}};
    authored[9].voices[3][1] = VoiceSet{{"You found a stone where I cannot strike.", "Rest. The gate will not open without the vow.", "Your pause is the last choice I cannot imitate."}};
    authored[9].voices[3][2] = VoiceSet{{"The shard contains every name I failed to keep.", "I wanted the memory because it proves I was once someone else.", "Bring it to the gate. I will not take it from you."}};
    authored[9].voices[3][3] = VoiceSet{{"I attack the jump you repeat. Change the rhythm after the windup.", "When the armor breaks, my strike is faster but the recovery is longer.", "The lock turns with each wound, not each blow."}};
    authored[9].voices[3][4] = VoiceSet{{"You returned with a different rhythm.", "The gate still waits; I will still stand here.", "Your fall did not teach me your next move."}};
    authored[9].voices[3][5] = VoiceSet{{"My vow is broken. I will not call that defeat.", "The gate opens because you changed, not because I stopped.", "Choose what the memories mean without me."}};
    authored[9].voices[3][6] = VoiceSet{{"Leave one name at the threshold, and I will remember it.", "Carry them all; I will follow the sound.", "There is no pattern to this choice. I cannot predict you."}};
    return authored;
}();
inline constexpr const RealmVoices& realm(int level) noexcept {
    const int index = level < 1 ? 0 : level > static_cast<int>(realms.size())
        ? static_cast<int>(realms.size()) - 1 : level - 1;
    return realms[static_cast<std::size_t>(index)];
}

inline constexpr const VoiceSet& lines(int level, Speaker speaker, Event event) noexcept {
    return realm(level).voices[static_cast<std::size_t>(speaker)]
                              [static_cast<std::size_t>(event)];
}

inline constexpr std::string_view choose(int level, Speaker speaker, Event event,
                                          unsigned seed) noexcept {
    const VoiceSet& set = lines(level, speaker, event);
    return set.lines[seed % set.lines.size()];
}

} // namespace MythicDialogue
