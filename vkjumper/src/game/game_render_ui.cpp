#include "game_impl.h"

void Game::Impl::drawKeyBadge(Renderer& R, float centerX, KeyAction action) const {
    std::string label = keyName(boundKey(action));
    if (boundKey(action) == GLFW_KEY_SPACE) label = "SP";
    else if (label.size() > 2) label.resize(2);
    R.rect(centerX - 9, 72, 18, 18, {0.f, 0.f, 0.f, 0.7f});
    const float labelWidth = R.measureText(label, 0.8f * 0.4f * 24.f);
    drawPrologueText(R, label, centerX - labelWidth * 0.5f,
                     76.f, 0.8f, 18.f, 9.f, {1.f, 1.f, 1.f, 1.f});
}

void Game::Impl::drawPrologueText(Renderer& R, std::string_view text, float x, float y,
                          float scale, float maxWidth, float lineHeight, Color color) const {
    // The font atlas is rasterized from the bundled Ubuntu Sans TTF at runtime.
    // scale matches the old 24px bitmap metrics (0.4 * 24 = 9.6px per unit scale).
    constexpr float fontScale = 0.4f;
    constexpr float baseFontPx = 24.f;
    R.drawText(text, x, y, scale * fontScale * baseFontPx, maxWidth, lineHeight, color);
}

void Game::Impl::drawPrologueCharacter(Renderer& R) const {
    const float cx = 335.f, cy = 435.f;
    const Color glow{0.25f, 0.55f, 0.95f, 0.1f};
    R.rect(cx - 220, cy - 230, 440, 470, glow);
    R.rect(cx - 190, cy - 200, 380, 410, {0.25f, 0.35f, 0.8f, 0.12f});
    for (int i = 0; i < 28; i++) {
        const float angle = i * 2.39996f + prologueTime * 0.12f;
        const float radius = 150.f + 34.f * std::sin(i * 7.1f);
        const float x = cx + std::cos(angle) * radius;
        const float y = cy + std::sin(angle) * radius * 0.82f;
        const float pulse = 1.f + 1.5f * (0.5f + 0.5f * std::sin(prologueTime * 1.8f + i));
        R.rect(x, y, pulse, pulse, {0.68f, 0.82f, 1.f, 0.8f});
    }

    const Color robe{0.06f, 0.08f, 0.18f, 1.f};
    const Color robeLight{0.15f, 0.2f, 0.38f, 1.f};
    const Color gold{0.85f, 0.64f, 0.3f, 1.f};
    R.quad(cx - 145, cy + 40, 290, 230, robeLight, robe);
    R.rect(cx - 112, cy + 72, 224, 172, robe);
    R.rect(cx - 150, cy + 88, 42, 136, robe);
    R.rect(cx + 108, cy + 88, 42, 136, robe);

    R.rect(cx - 100, cy - 178, 200, 35, robe);
    R.rect(cx - 122, cy - 146, 244, 45, robe);
    R.rect(cx - 132, cy - 108, 264, 75, robeLight);
    R.rect(cx - 110, cy - 54, 220, 84, robe);
    R.rect(cx - 76, cy - 109, 152, 86, {0.025f, 0.035f, 0.09f, 1.f});
    R.rect(cx - 54, cy - 76, 35, 8, {0.3f, 0.86f, 1.f, 1.f});
    R.rect(cx + 19, cy - 76, 35, 8, {0.3f, 0.86f, 1.f, 1.f});
    R.rect(cx - 43, cy - 74, 9, 4, {0.9f, 0.98f, 1.f, 1.f});
    R.rect(cx + 30, cy - 74, 9, 4, {0.9f, 0.98f, 1.f, 1.f});

    R.rect(cx - 10, cy + 46, 20, 168, gold);
    R.rect(cx - 4, cy + 53, 8, 148, {0.1f, 0.13f, 0.24f, 1.f});
    R.rect(cx - 68, cy + 114, 136, 8, gold);
    R.rect(cx - 57, cy + 127, 114, 4, {0.37f, 0.42f, 0.62f, 1.f});
    R.rect(cx - 48, cy + 141, 96, 4, {0.37f, 0.42f, 0.62f, 1.f});
    R.rect(cx - 38, cy + 155, 76, 4, {0.37f, 0.42f, 0.62f, 1.f});
    R.rect(cx - 126, cy + 213, 252, 15, {0.75f, 0.55f, 0.25f, 1.f});
    R.rect(cx - 136, cy + 229, 272, 9, {0.12f, 0.16f, 0.3f, 1.f});

    for (int i = 0; i < 7; i++) {
        const float x = cx + 122.f + i * 8.f;
        const float y = cy + 30.f - i * 17.f;
        R.rect(x, y, 3, 3, {0.9f, 0.75f, 0.43f, 0.9f});
    }
}

void Game::Impl::drawPrologue(Renderer& R) const {
    static constexpr std::string_view pages[] = {
        "The ink on this page will eventually fade into the same cosmic dust that will swallow the stars, yet my hand remains steady, dissecting the unconscious drives that compel you to summon me here.",
        "Your ego demands an audience, searching for meaning in the void while simultaneously fearing the very nothingness that sets you free. We are trapped between the primal id—clamoring for survival and desire—and the vast, indifferent silence of the universe. Still, there is a quiet, sacred grace in that tension. When you strip away every illusion, every inherited neurosis, and every fragile monument built by human hands, what remains is the raw, luminous spark of consciousness observing itself.",
        "Do not flinch from the abyss, nor let your repressed anxieties dictate your peace; endure the chaos with an unshakeable spine, examine the ghosts hiding in the cellar of your mind, and bow gently to the mystery of existing at all.",
        "Tell me, what dream, burden, or existential itch brought you today?"
    };
    R.background({0.018f, 0.025f, 0.08f, 1.f}, {0.07f, 0.045f, 0.12f, 1.f}, prologueTime);
    for (int i = 0; i < 110; i++) {
        const float x = std::fmod(i * 193.7f + 31.f, W);
        const float y = std::fmod(i * 83.3f + 17.f, H);
        const float pulse = 0.35f + 0.5f * (0.5f + 0.5f * std::sin(prologueTime * 1.5f + i * 2.1f));
        R.rect(x, y, i % 9 == 0 ? 3.f : 1.5f, i % 9 == 0 ? 3.f : 1.5f,
               {0.64f, 0.76f, 1.f, pulse});
    }
    R.rect(42, 42, W - 84, 3, {0.55f, 0.68f, 0.9f, 0.65f});
    R.rect(42, H - 45, W - 84, 3, {0.55f, 0.68f, 0.9f, 0.65f});
    R.rect(42, 42, 3, H - 84, {0.55f, 0.68f, 0.9f, 0.65f});
    R.rect(W - 45, 42, 3, H - 84, {0.55f, 0.68f, 0.9f, 0.65f});

    drawPrologueCharacter(R);
    R.rect(595, 186, 790, 528, {0.025f, 0.035f, 0.09f, 0.86f});
    R.rect(595, 186, 790, 2, {0.81f, 0.64f, 0.36f, 0.9f});
    R.rect(595, 712, 790, 2, {0.81f, 0.64f, 0.36f, 0.9f});
    drawPrologueText(R, "PREQUEL", 650, 235, 3.f, 650, 34.f, {0.88f, 0.69f, 0.39f, 1.f});
    char pageLabel[32];
    std::snprintf(pageLabel, sizeof pageLabel, "PAGE %d OF 4", prologuePage + 1);
    drawPrologueText(R, pageLabel, 1130, 247, 1.5f, 210, 22.f, {0.67f, 0.75f, 0.9f, 0.9f});
    R.rect(650, 279, 660, 2, {0.39f, 0.55f, 0.78f, 0.7f});
    const float textScale = prologuePage == 1 ? 1.8f : 2.2f;
    const float lineHeight = textScale * 17.f;
    drawPrologueText(
        R, pages[prologuePage], 650, 324, textScale, 660, lineHeight, {0.86f, 0.9f, 0.98f, 1.f});
    drawPrologueText(R, prologuePage == 3 ? "PRESS ENTER OR SPACE TO BEGIN" : "PRESS ENTER OR SPACE TO TURN PAGE",
                     650, 651, 1.8f, 660, 24.f,
                     {0.48f, 0.83f, 1.f, 1.f});
    drawPrologueText(R, "A VOICE FROM BEYOND THE PAGE", 150, 744, 1.7f, 470, 22.f,
                     {0.67f, 0.75f, 0.9f, 0.9f});
}

void Game::Impl::drawOpeningMessage(Renderer& R) const {
    const float alpha = std::min(1.f, openingMessageTimer);
    const float x = W * 0.5f - 350.f, y = 96.f;
    R.rect(x, y, 700, 92, {0.015f, 0.025f, 0.08f, 0.88f * alpha});
    R.rect(x, y, 4, 92, {0.85f, 0.64f, 0.36f, alpha});
    drawPrologueText(R, "Find me where the illusions end.", x + 158.f, y + 18.f, 2.f, 660, 26.f,
                     {0.86f, 0.9f, 0.98f, alpha});
    drawPrologueText(R, "find the first clue", x + 270.f, y + 57.f, 1.4f, 430, 20.f,
                     {0.67f, 0.75f, 0.9f, alpha});
}

void Game::Impl::drawGodMissionBriefing(Renderer& R) const {
    // A pilgrimage through underworlds drawn from several living myth traditions.
    // Each line names the place and the danger the player will actually face here.
    const MythicCampaign::Realm& realm = MythicCampaign::forLevel(level);
    const float marginX = std::min(170.f, W * 0.06f);
    const float marginY = std::min(112.f, H * 0.06f);
    const float panelX = marginX, panelY = marginY;
    const float panelW = W - 2.f * marginX, panelH = H - 2.f * marginY;
    const float pulse = 0.5f + 0.5f * std::sin(missionBriefingTime * 2.f);
    R.rect(0.f, 0.f, W, H, {0.008f, 0.014f, 0.04f, 0.82f});
    R.rect(panelX, panelY, panelW, panelH, {0.018f, 0.03f, 0.075f, 0.99f});
    R.rect(panelX, panelY, panelW, 4.f, {0.92f, 0.72f, 0.34f, 1.f});

    // A calm, readable divine figure: halo, face, and layered ceremonial robes.
    const float godX = panelX + std::min(146.f, panelW * 0.24f), godY = panelY + 235.f;
    R.rect(godX - 68.f, godY - 134.f, 136.f, 136.f,
           {0.95f, 0.76f, 0.37f, 0.13f + pulse * 0.07f});
    R.rect(godX - 56.f, godY - 122.f, 112.f, 112.f,
           {0.95f, 0.76f, 0.37f, 0.16f + pulse * 0.08f});
    R.rect(godX - 43.f, godY - 111.f, 86.f, 74.f, {0.83f, 0.66f, 0.48f, 1.f});
    R.rect(godX - 49.f, godY - 84.f, 98.f, 15.f, {0.2f, 0.16f, 0.14f, 1.f});
    R.rect(godX - 28.f, godY - 78.f, 12.f, 5.f, {0.98f, 0.85f, 0.51f, 1.f});
    R.rect(godX + 16.f, godY - 78.f, 12.f, 5.f, {0.98f, 0.85f, 0.51f, 1.f});
    R.quad(godX - 76.f, godY - 28.f, 152.f, 205.f,
           {0.18f, 0.27f, 0.48f, 1.f}, {0.045f, 0.07f, 0.15f, 1.f});
    R.rect(godX - 8.f, godY - 20.f, 16.f, 176.f, {0.86f, 0.67f, 0.32f, 1.f});
    R.rect(godX - 54.f, godY + 138.f, 108.f, 10.f, {0.86f, 0.67f, 0.32f, 1.f});
    drawPrologueText(R, "THE GOD OF THE WAY", panelX + 24.f, panelY + panelH - 43.f,
                     1.2f, std::max(100.f, panelW * 0.34f), 17.f,
                     {0.73f, 0.77f, 0.86f, 1.f});

    const float textX = panelX + std::min(290.f, panelW * 0.42f);
    const float textW = panelX + panelW - textX - 28.f;
    drawPrologueText(R, "A DIVINE CALL", textX, panelY + 39.f, 3.f, textW, 34.f,
                     {0.95f, 0.77f, 0.4f, 1.f});
    char levelLabel[96];
    std::snprintf(levelLabel, sizeof levelLabel, "REALM %d  /  %s", level, realm.title);
    drawPrologueText(R, levelLabel, textX, panelY + 88.f, 1.7f, textW, 22.f,
                     {0.61f, 0.82f, 1.f, 1.f});
    drawPrologueText(R, realm.briefing,
                     textX, panelY + 133.f, 1.5f, textW, 22.f,
                     {0.9f, 0.92f, 0.98f, 1.f});

    const float rowY = panelY + 199.f;
    R.rect(textX, rowY - 10.f, textW, 2.f, {0.28f, 0.4f, 0.58f, 0.8f});
    drawPrologueText(R, "YOUR MISSION", textX, rowY + 3.f, 1.5f, textW, 20.f,
                     {0.95f, 0.77f, 0.4f, 1.f});
    char kills[80], points[80];
    if (ENABLE_AIS)
        std::snprintf(kills, sizeof kills, "1. DEFEAT %d ENEMIES", requiredKillCount());
    else
        std::snprintf(kills, sizeof kills, "1. SURVIVE THE CLIMB");
    std::snprintf(points, sizeof points, "2. EARN %d POINTS", requiredPointCount());
    drawPrologueText(R, kills, textX, rowY + 38.f, 1.45f, textW, 20.f,
                     {0.88f, 0.93f, 1.f, 1.f});
    drawPrologueText(R, points, textX, rowY + 65.f, 1.45f, textW, 20.f,
                     {0.88f, 0.93f, 1.f, 1.f});
    drawPrologueText(R, "3. REACH THE GOLDEN GATE", textX, rowY + 92.f, 1.45f, textW, 20.f,
                     {0.88f, 0.93f, 1.f, 1.f});
    drawPrologueText(R, "Use your powers when surrounded. Gather coins and gems; checkpoints save your progress.",
                     textX, rowY + 131.f, 1.2f, textW, 18.f,
                     {0.68f, 0.77f, 0.9f, 1.f});
    char relicVow[96];
    if (level <= static_cast<int>(MythicCampaign::realms.size()))
        std::snprintf(relicVow, sizeof relicVow,
                      "OPTIONAL: Recover shrine memory shard (%d/10 found)",
                      mythicRelicsRecovered);
    else
        std::snprintf(relicVow, sizeof relicVow,
                      "MEMORY ARCHIVE COMPLETE (%d/10 restored)",
                      std::clamp(mythicRelicsRecovered, 0, 10));
    drawPrologueText(R, relicVow, textX, rowY + 160.f, 1.15f, textW, 18.f,
                     {0.72f, 0.84f, 0.98f, 1.f});
    if (level == 1)
        drawPrologueText(R, "SIDE VOW: Free the chained shade. Its borrowed breath will ward one fall.",
                         textX, rowY + 185.f, 1.1f, textW, 18.f,
                         {0.72f, 0.84f, 0.98f, 1.f});
    const PlayerRoster::Profile& pilgrim = PlayerRoster::get(selectedCharacter);
    drawPrologueText(R, "CHOOSE YOUR PILGRIM  ·  LEFT / RIGHT",
                     textX, rowY + 218.f, 1.15f, textW, 17.f,
                     {0.95f, 0.77f, 0.4f, 1.f});
    drawPrologueText(R, pilgrim.name, textX, rowY + 244.f,
                     1.35f, textW * 0.28f, 19.f,
                     {pilgrim.armorTop.r, pilgrim.armorTop.g, pilgrim.armorTop.b, 1.f});
    drawPrologueText(R, pilgrim.epithet, textX + textW * 0.3f, rowY + 245.f,
                     1.05f, textW * 0.68f, 16.f, {0.82f, 0.88f, 0.96f, 1.f});
    drawPrologueText(R, pilgrim.passive, textX, rowY + 270.f,
                     1.05f, textW, 16.f, {0.63f, 0.81f, 0.9f, 1.f});
    drawPrologueText(R, "PRESS ENTER OR SPACE TO ACCEPT", textX, panelY + panelH - 45.f,
                     1.5f, textW, 20.f, {0.57f, 0.86f, 1.f, 1.f});
}

void Game::Impl::drawMythicJournal(Renderer& R) const {
    const float marginX = std::max(40.f, W * 0.075f);
    const float marginY = std::max(30.f, H * 0.075f);
    const float panelX = marginX, panelY = marginY;
    const float panelW = W - 2.f * marginX, panelH = H - 2.f * marginY;
    const float railW = std::min(242.f, panelW * 0.29f);
    const float detailX = panelX + railW + 28.f;
    const float detailW = panelX + panelW - detailX - 28.f;
    const MythicCodex::Realm& region = MythicCodex::at(level);
    const MythicCampaign::Realm& chapter = MythicCampaign::forLevel(level);
    const MythicBestiary::RealmEncounter& encounter = MythicBestiary::forRealm(level - 1);
    const MythicQuestArchive::RealmQuests& quests = MythicQuestArchive::realms[
        static_cast<std::size_t>(std::clamp(level - 1, 0, 9))];
    const MythicQuestArchive::PlayableContract& contract = MythicQuestArchive::contract(level);
    const float progress = std::clamp(
        (pl.x - ISLAND_W) / std::max(1.f, worldW - 2.f * ISLAND_W), 0.f, 0.999f);
    const int routeIndex = std::clamp(static_cast<int>(progress * 4.f), 0, 3);
    const MythicCodex::RouteBeat& beat = region.route[routeIndex];
    const MythicBestiary::Doctrine& champion = encounter.foes[3];

    R.rect(0.f, 0.f, W, H, {0.006f, 0.01f, 0.025f, 0.86f});
    R.rect(panelX, panelY, panelW, panelH, {0.014f, 0.027f, 0.065f, 0.99f});
    R.rect(panelX, panelY, panelW, 4.f, {0.91f, 0.71f, 0.33f, 1.f});
    R.rect(panelX + railW, panelY + 64.f, 2.f, panelH - 116.f,
           {0.25f, 0.38f, 0.55f, 0.8f});
    drawPrologueText(R, "THE PILGRIM'S JOURNAL", panelX + 28.f, panelY + 19.f,
                     2.15f, panelW - 56.f, 28.f, {0.95f, 0.79f, 0.48f, 1.f});

    drawPrologueText(R, "TEN REALMS", panelX + 24.f, panelY + 66.f, 1.25f,
                     railW - 45.f, 17.f, {0.58f, 0.75f, 0.96f, 1.f});
    for (std::size_t i = 0; i < MythicCodex::realms.size(); ++i) {
        const float rowY = panelY + 93.f + static_cast<float>(i) * 32.f;
        const bool current = static_cast<int>(i) == std::clamp(level - 1, 0, 9);
        const bool recovered = mythicRelicsByRealm[i];
        const Color rowColor = current ? Color{0.15f, 0.22f, 0.35f, 0.94f}
                                       : Color{0.025f, 0.045f, 0.085f, 0.88f};
        R.rect(panelX + 18.f, rowY - 3.f, railW - 35.f, 26.f, rowColor);
        if (current)
            R.rect(panelX + 18.f, rowY - 3.f, 3.f, 26.f,
                   {0.94f, 0.72f, 0.34f, 1.f});
        const Color sealColor = recovered ? Color{0.35f, 0.91f, 0.66f, 1.f}
                                          : Color{0.28f, 0.35f, 0.47f, 0.9f};
        R.rect(panelX + 29.f, rowY + 4.f, 12.f, 12.f, sealColor);
        R.rect(panelX + 32.f, rowY + 7.f, 6.f, 6.f,
               recovered ? Color{0.9f, 1.f, 0.87f, 1.f}
                         : Color{0.075f, 0.11f, 0.18f, 1.f});
        char realmLabel[48];
        std::snprintf(realmLabel, sizeof realmLabel, "%02d  %s",
                      static_cast<int>(i + 1), MythicCampaign::realms[i].title);
        drawPrologueText(R, realmLabel, panelX + 49.f, rowY + 2.f, 0.95f,
                         railW - 75.f, 14.f,
                         current ? Color{0.98f, 0.95f, 0.86f, 1.f}
                                 : Color{0.68f, 0.76f, 0.87f, 1.f});
    }

    char status[112];
    std::snprintf(status, sizeof status, "MEMORIES RECOVERED  %d / 10",
                  std::clamp(mythicRelicsRecovered, 0, 10));
    drawPrologueText(R, status, panelX + 25.f, panelY + panelH - 75.f,
                     1.1f, railW - 45.f, 15.f,
                     {0.72f, 0.87f, 1.f, 1.f});
    std::snprintf(status, sizeof status, "SHADE VOWS  %d / 10",
                  static_cast<int>(std::count(mythicShadesFreed.begin(),
                                              mythicShadesFreed.end(), true)));
    drawPrologueText(R, status, panelX + 25.f, panelY + panelH - 49.f,
                     1.1f, railW - 45.f, 15.f,
                     {0.7f, 0.8f, 0.95f, 0.95f});
    std::snprintf(status, sizeof status, "ARCHIVE VOWS  %d / 10",
                  static_cast<int>(std::count(mythicVowsCompleted.begin(),
                                              mythicVowsCompleted.end(), true)));
    drawPrologueText(R, status, panelX + 25.f, panelY + panelH - 98.f,
                     1.0f, railW - 45.f, 14.f,
                     {0.91f, 0.77f, 0.49f, 0.95f});
    char bondStatus[80];
    std::snprintf(bondStatus, sizeof bondStatus, "SHADE BOND  %s  %u / 9",
                  MythicMemoryBond::stateName(MythicMemoryBond::state(mythicBond)).data(),
                  static_cast<unsigned>(mythicBond.trust));
    drawPrologueText(R, bondStatus, panelX + 25.f, panelY + panelH - 24.f,
                     0.95f, railW - 45.f, 13.f, {0.63f, 0.85f, 0.91f, 0.95f});

    char heading[128];
    std::snprintf(heading, sizeof heading, "REALM %d  /  %s", level, chapter.title);
    drawPrologueText(R, heading, detailX, panelY + 66.f, 1.65f, detailW, 24.f,
                     {0.98f, 0.83f, 0.5f, 1.f});
    drawPrologueText(R, region.tradition, detailX, panelY + 96.f,
                     1.05f, detailW, 15.f, {0.56f, 0.73f, 0.91f, 1.f});
    drawPrologueText(R, region.arrival, detailX, panelY + 120.f,
                     1.05f, detailW, 16.f, {0.87f, 0.9f, 0.96f, 1.f});
    const MythicMemoryBond::Reaction& companion = MythicMemoryBond::reaction(
        level, mythicBond, mythicBondLastEvent);
    drawPrologueText(R, companion.behavior, detailX, panelY + 139.f,
                     0.84f, detailW, 12.f, {0.56f, 0.78f, 0.77f, 0.95f});

    R.rect(detailX, panelY + 155.f, detailW, 2.f, {0.24f, 0.38f, 0.57f, 0.8f});
    drawPrologueText(R, "THE ROAD AHEAD", detailX, panelY + 165.f,
                     1.2f, detailW, 16.f, {0.94f, 0.75f, 0.39f, 1.f});
    drawPrologueText(R, beat.name, detailX, panelY + 189.f,
                     1.15f, detailW, 17.f, {0.85f, 0.92f, 1.f, 1.f});
    drawPrologueText(R, beat.traversal, detailX, panelY + 212.f,
                     1.0f, detailW, 15.f, {0.78f, 0.85f, 0.94f, 1.f});
    drawPrologueText(R, "THREAT  ·  TELL  ·  COUNTERPLAY", detailX, panelY + 244.f,
                     0.95f, detailW, 14.f, {0.57f, 0.73f, 0.93f, 1.f});
    drawPrologueText(R, beat.threat, detailX, panelY + 263.f,
                     0.98f, detailW, 14.f, {0.88f, 0.72f, 0.7f, 1.f});
    drawPrologueText(R, beat.tell, detailX, panelY + 282.f,
                     0.98f, detailW, 14.f, {0.82f, 0.87f, 0.95f, 1.f});
    drawPrologueText(R, beat.counterplay, detailX, panelY + 301.f,
                     0.98f, detailW, 14.f, {0.58f, 0.91f, 0.75f, 1.f});

    const float objectiveY = panelY + 340.f;
    const Color done = {0.39f, 0.9f, 0.65f, 1.f};
    const Color pending = {0.73f, 0.78f, 0.87f, 1.f};
    std::snprintf(status, sizeof status, "%s ENEMIES  %d / %d",
                  levelKills >= requiredKillCount() ? "[DONE]" : "[TODO]",
                  levelKills, requiredKillCount());
    drawPrologueText(R, status, detailX, objectiveY, 1.05f, detailW * 0.48f,
                     15.f, levelKills >= requiredKillCount() ? done : pending);
    std::snprintf(status, sizeof status, "%s POINTS  %d / %d",
                  currentLevelPoints() >= requiredPointCount() ? "[DONE]" : "[TODO]",
                  currentLevelPoints(), requiredPointCount());
    drawPrologueText(R, status, detailX + detailW * 0.5f, objectiveY, 1.05f,
                     detailW * 0.48f, 15.f,
                     currentLevelPoints() >= requiredPointCount() ? done : pending);

    const float subquestY = panelY + 370.f;
    const char* shadeStatus = mythicShadesFreed[static_cast<std::size_t>(std::clamp(level - 1, 0, 9))]
        ? "SHADE FREED — borrowed breath granted"
        : "SHADE BOUND — break the warden's hold";
    drawPrologueText(R, shadeStatus, detailX, subquestY, 1.0f,
                     detailW * 0.49f, 14.f,
                     prisonerFreed ? done : Color{0.83f, 0.83f, 0.9f, 1.f});
    const char* huntStatus = rivalDefeatedThisLevel ? "WRAITH DEFEATED — vow recorded"
        : rivalSpawnedThisLevel ? "WRAITH HUNTING — learn its tell"
                                : "WRAITH UNSEEN — its omen may come";
    drawPrologueText(R, huntStatus, detailX + detailW * 0.5f, subquestY,
                     1.0f, detailW * 0.48f, 14.f,
                     rivalDefeatedThisLevel ? done : pending);

    drawPrologueText(R, "OPTIONAL VOW", detailX, panelY + 398.f,
                     1.05f, detailW, 15.f, {0.94f, 0.75f, 0.39f, 1.f});
    drawPrologueText(R, region.trial.vow, detailX + 104.f, panelY + 398.f,
                     0.96f, detailW - 110.f, 14.f,
                     {0.88f, 0.91f, 0.96f, 1.f});
    drawPrologueText(R, region.trial.condition, detailX, panelY + 418.f,
                     0.96f, detailW, 14.f, {0.74f, 0.81f, 0.91f, 1.f});
    drawPrologueText(R, region.trial.consequence, detailX, panelY + 437.f,
                     0.96f, detailW, 14.f, {0.61f, 0.88f, 0.75f, 1.f});

    drawPrologueText(R, "REALM GUARDIAN  ·  READ ITS TELL", detailX, panelY + 466.f,
                     0.96f, detailW, 14.f, {0.57f, 0.73f, 0.93f, 1.f});
    drawPrologueText(R, champion.name, detailX, panelY + 484.f,
                     1.0f, detailW * 0.45f, 14.f, {0.9f, 0.85f, 0.75f, 1.f});
    drawPrologueText(R, champion.weakness, detailX + detailW * 0.46f,
                     panelY + 484.f, 0.94f, detailW * 0.53f, 13.f,
                     {0.63f, 0.91f, 0.78f, 1.f});

    const bool vowComplete = mythicVowsCompleted[
        static_cast<std::size_t>(std::clamp(level - 1, 0, 9))];
    drawPrologueText(R, vowComplete ? "VOW KEPT  ·  " : "ARCHIVE VOW  ·  ",
                     detailX, panelY + 512.f,
                     0.96f, 106.f, 13.f, {0.94f, 0.75f, 0.39f, 1.f});
    drawPrologueText(R, quests.vows[0].title, detailX + 112.f, panelY + 512.f,
                     0.96f, detailW - 112.f, 13.f, {0.91f, 0.9f, 0.84f, 1.f});
    drawPrologueText(R, vowComplete ? quests.vows[0].consequence
                                    : quests.vows[0].instruction,
                     detailX, panelY + 531.f, 0.89f, detailW, 12.f,
                     vowComplete ? done : Color{0.69f, 0.79f, 0.91f, 1.f});

    const unsigned char contractStage = mythicContractStages[
        static_cast<std::size_t>(std::clamp(level - 1, 0, 9))];
    char contractHeading[180];
    std::snprintf(contractHeading, sizeof contractHeading, "PILGRIMAGE CONTRACT  %s  %u / 3",
                  contract.title.data(), static_cast<unsigned>(contractStage));
    drawPrologueText(R, contractHeading, detailX, panelY + 551.f,
                     0.97f, detailW, 13.f,
                     mythicContractsCompleted[static_cast<std::size_t>(std::clamp(level - 1, 0, 9))]
                         ? done : Color{0.85f, 0.78f, 0.6f, 1.f});
    for (std::size_t i = 0; i < contract.steps.size(); ++i) {
        const bool complete = contractStage > i;
        std::snprintf(status, sizeof status, "%s %s", complete ? "[DONE]" : "[     ]",
                      contract.steps[i].action.data());
        drawPrologueText(R, status, detailX + 8.f, panelY + 570.f +
                         static_cast<float>(i) * 17.f, 0.84f, detailW - 12.f, 12.f,
                         complete ? done : pending);
    }
    const MythicQuestArchive::Secret& secret = quests.secrets[
        static_cast<std::size_t>(routeIndex % static_cast<int>(quests.secrets.size()))];
    std::snprintf(status, sizeof status, "SECRET  %s  ·  %s",
                  secret.title.data(), secret.clue.data());
    drawPrologueText(R, status, detailX, panelY + 620.f, 0.76f, detailW, 11.f,
                     {0.59f, 0.82f, 0.81f, 1.f});

    drawPrologueText(R, "J / ENTER / ESC  —  CLOSE JOURNAL",
                     detailX, panelY + panelH - 17.f, 1.0f, detailW, 15.f,
                     {0.59f, 0.76f, 0.96f, 1.f});
}

void Game::Impl::drawMythicEnding(Renderer& R) const {
    R.rect(0.f, 0.f, W, H, {0.004f, 0.009f, 0.025f, 0.92f});
    const float panelW = W * 0.82f;
    const float panelX = (W - panelW) * 0.5f;
    const float panelY = 76.f;
    const float panelH = H - 152.f;
    R.rect(panelX, panelY, panelW, panelH, {0.017f, 0.035f, 0.077f, 0.99f});
    R.rect(panelX, panelY, panelW, 4.f, {0.92f, 0.71f, 0.34f, 1.f});
    drawPrologueText(R, mythicEndingResolved ? "THE LAST GATE REMEMBERS" : "A VOW AT THE LAST GATE",
                     panelX + 30.f, panelY + 24.f, 2.2f, panelW - 60.f, 28.f,
                     {0.97f, 0.81f, 0.5f, 1.f});

    if (mythicEndingResolved) {
        const auto choice = static_cast<MythicEnding::Choice>(mythicEndingChoice);
        const MythicEnding::Outcome& outcome = MythicEnding::outcome(choice);
        drawPrologueText(R, outcome.title, panelX + 42.f, panelY + 104.f,
                         1.8f, panelW - 84.f, 25.f, {0.92f, 0.94f, 1.f, 1.f});
        drawPrologueText(R, outcome.epilogue, panelX + 42.f, panelY + 148.f,
                         1.3f, panelW - 84.f, 21.f, {0.76f, 0.84f, 0.95f, 1.f});
        drawPrologueText(R, outcome.consequence, panelX + 42.f, panelY + 205.f,
                         1.15f, panelW - 84.f, 19.f, {0.62f, 0.88f, 0.79f, 1.f});
        if (choice == MythicEnding::Choice::ReturnOne) {
            const MythicEnding::RealmMemory& returned = MythicEnding::memory(
                static_cast<int>(mythicEndingMemory) + 1);
            drawPrologueText(R, returned.realm, panelX + 42.f, panelY + 266.f,
                             1.25f, panelW - 84.f, 20.f, {0.96f, 0.76f, 0.4f, 1.f});
            drawPrologueText(R, MythicEnding::callback(
                                 static_cast<int>(mythicEndingMemory) + 1, choice),
                             panelX + 42.f, panelY + 302.f, 1.05f,
                             panelW - 84.f, 17.f, {0.78f, 0.84f, 0.93f, 1.f});
        }
        drawPrologueText(R, "THE PILGRIMAGE IS COMPLETE", panelX + 42.f,
                         panelY + panelH - 78.f, 1.25f, panelW - 84.f, 20.f,
                         {0.95f, 0.78f, 0.43f, 1.f});
        drawPrologueText(R, "PRESS ENTER OR SPACE TO BEGIN ANOTHER JOURNEY",
                         panelX + 42.f, panelY + panelH - 42.f, 1.f,
                         panelW - 84.f, 16.f, {0.64f, 0.76f, 0.91f, 1.f});
        return;
    }

    const float cardGap = 16.f;
    const float cardW = (panelW - 64.f - cardGap * 2.f) / 3.f;
    for (std::size_t i = 0; i < MythicEnding::outcomes.size(); ++i) {
        const MythicEnding::Outcome& option = MythicEnding::outcomes[i];
        const bool selected = i == mythicEndingChoice;
        const float x = panelX + 32.f + static_cast<float>(i) * (cardW + cardGap);
        const float y = panelY + 100.f;
        R.rect(x, y, cardW, 356.f,
               selected ? Color{0.08f, 0.13f, 0.22f, 1.f}
                        : Color{0.025f, 0.047f, 0.09f, 0.96f});
        R.rect(x, y, cardW, selected ? 4.f : 2.f,
               selected ? Color{0.95f, 0.74f, 0.35f, 1.f}
                        : Color{0.24f, 0.35f, 0.5f, 0.85f});
        char optionNumber[24];
        std::snprintf(optionNumber, sizeof optionNumber, "VOW %u",
                      static_cast<unsigned>(i + 1));
        drawPrologueText(R, optionNumber, x + 18.f, y + 18.f, 0.95f,
                         cardW - 36.f, 14.f, {0.75f, 0.81f, 0.92f, 1.f});
        drawPrologueText(R, option.title, x + 18.f, y + 48.f, 1.3f,
                         cardW - 36.f, 20.f, {0.97f, 0.84f, 0.56f, 1.f});
        drawPrologueText(R, option.prompt, x + 18.f, y + 88.f, 1.05f,
                         cardW - 36.f, 17.f, {0.88f, 0.91f, 0.96f, 1.f});
        drawPrologueText(R, option.immediateLine, x + 18.f, y + 184.f,
                         0.98f, cardW - 36.f, 15.f,
                         selected ? Color{0.65f, 0.9f, 0.81f, 1.f}
                                  : Color{0.64f, 0.73f, 0.87f, 1.f});
    }
    const MythicEnding::Outcome& selected = MythicEnding::outcome(
        static_cast<MythicEnding::Choice>(mythicEndingChoice));
    drawPrologueText(R, selected.consequence, panelX + 38.f, panelY + 486.f,
                     1.08f, panelW - 76.f, 18.f, {0.67f, 0.86f, 0.79f, 1.f});
    if (mythicEndingChoice == static_cast<unsigned char>(MythicEnding::Choice::ReturnOne)) {
        const MythicEnding::RealmMemory& memory = MythicEnding::memory(
            static_cast<int>(mythicEndingMemory) + 1);
        char memoryLabel[96];
        std::snprintf(memoryLabel, sizeof memoryLabel, "RETURNED MEMORY  %02u  ·  %s",
                      static_cast<unsigned>(mythicEndingMemory + 1), memory.realm.data());
        drawPrologueText(R, memoryLabel, panelX + 38.f, panelY + 525.f,
                         1.05f, panelW - 76.f, 17.f, {0.96f, 0.75f, 0.39f, 1.f});
        drawPrologueText(R, "UP / DOWN CHANGES THE NAME TO RETURN",
                         panelX + 38.f, panelY + 552.f, 0.94f,
                         panelW - 76.f, 15.f, {0.68f, 0.78f, 0.91f, 1.f});
    }
    drawPrologueText(R, "LEFT / RIGHT CHOOSES  ·  ENTER / SPACE KEEPS THE VOW",
                     panelX + 38.f, panelY + panelH - 36.f,
                     1.f, panelW - 76.f, 16.f, {0.72f, 0.81f, 0.94f, 1.f});
}

void Game::Impl::drawExitLockedMessage(Renderer& R) const {
    const float alpha = std::min(1.f, exitMessageTimer);
    const float x = W * 0.5f - 310.f, y = H * 0.68f;
    R.rect(x, y, 620.f, 72.f, {0.025f, 0.02f, 0.08f, 0.9f * alpha});
    R.rect(x, y, 5.f, 72.f, {1.f, 0.55f, 0.2f, alpha});
    drawPrologueText(R, translate("EXIT LOCKED"), x + 24.f, y + 10.f, 1.7f, 572.f, 22.f,
                     {1.f, 0.72f, 0.32f, alpha});
    char requirement[80];
    if (languageTurkish && ENABLE_AIS) {
        std::snprintf(requirement, sizeof requirement, "%d DUSMANI YEN VE %d PUAN KAZAN",
                      requiredKillCount(), requiredPointCount());
    } else if (languageTurkish) {
        std::snprintf(requirement, sizeof requirement, "CIKISI ACMAK ICIN %d PUAN KAZAN",
                      requiredPointCount());
    } else if (ENABLE_AIS) {
        std::snprintf(requirement, sizeof requirement, "KILL %d AI AND EARN %d POINTS",
                      requiredKillCount(), requiredPointCount());
    } else {
        std::snprintf(requirement, sizeof requirement, "EARN %d POINTS TO UNLOCK EXIT",
                      requiredPointCount());
    }
    drawPrologueText(R, requirement, x + 24.f, y + 39.f, 1.4f, 572.f, 19.f,
                     {0.9f, 0.93f, 1.f, alpha});
}

void Game::Impl::drawSettingsMenu(Renderer& R) const {
    R.rect(0.f, 0.f, W, H, {0.008f, 0.014f, 0.035f, 0.78f});
    R.rect(SETTINGS_PANEL_X, SETTINGS_PANEL_Y, SETTINGS_PANEL_WIDTH,
           SETTINGS_PANEL_HEIGHT, {0.018f, 0.03f, 0.075f, 0.98f});
    R.rect(SETTINGS_PANEL_X, SETTINGS_PANEL_Y, SETTINGS_PANEL_WIDTH, 4.f,
           {0.3f, 0.78f, 1.f, 1.f});
    drawPrologueText(R, translate("SETTINGS"), SETTINGS_PANEL_X + 30.f, SETTINGS_PANEL_Y + 28.f,
                     3.f, SETTINGS_PANEL_WIDTH - 60.f, 26.f, {0.9f, 0.95f, 1.f, 1.f});
    drawPrologueText(R, translate("ESC TO RESUME"), SETTINGS_PANEL_X + 32.f, SETTINGS_PANEL_Y + 68.f,
                     1.4f, SETTINGS_PANEL_WIDTH - 64.f, 18.f, {0.58f, 0.7f, 0.84f, 1.f});

    static constexpr std::array<std::string_view, SETTINGS_ROW_COUNT> labels{{
        "DISPLAY MODE", "RESOLUTION", "FRAME LIMIT", "SHADERS",
        "SOUND", "MASTER VOLUME", "LANGUAGE", "WORLD THEME", "CONTROLS",
        "RESUME GAME", "QUIT GAME"
    }};
    static constexpr std::array<std::string_view, WORLD_ART_STYLE_COUNT> styleNames{{
        "FANTASY ADVENTURE", "ANCIENT CIVILIZATIONS", "STYLIZED NATURE",
        "DARK GOTHIC", "FUTURISTIC SCI-FI", "ARCANE DREAMSCAPE"
    }};
    for (int i = 0; i < SETTINGS_ROW_COUNT; ++i) {
        const float rowY = SETTINGS_ROWS_Y + i * (SETTINGS_ROW_HEIGHT + SETTINGS_ROW_GAP);
        const bool selected = i == settingsSelection;
        const Color rowColor = selected
            ? Color{0.12f, 0.25f, 0.4f, 0.98f}
            : Color{0.035f, 0.06f, 0.12f, 0.94f};
        const Color textColor = selected
            ? Color{0.94f, 0.98f, 1.f, 1.f}
            : Color{0.72f, 0.8f, 0.9f, 1.f};
        R.rect(SETTINGS_PANEL_X + 22.f, rowY, SETTINGS_PANEL_WIDTH - 44.f,
               SETTINGS_ROW_HEIGHT, rowColor);
        if (selected)
            R.rect(SETTINGS_PANEL_X + 22.f, rowY, 4.f, SETTINGS_ROW_HEIGHT,
                   {0.35f, 0.84f, 1.f, 1.f});
        drawPrologueText(R, translate(labels[i]), SETTINGS_PANEL_X + 42.f, rowY + 15.f,
                         1.8f, 330.f, 18.f, textColor);

        char value[48]{};
        switch (i) {
            case 0:
                {
                    const std::string_view text = translate(fullscreen ? "FULLSCREEN" : "WINDOWED");
                    std::snprintf(value, sizeof value, "%.*s", static_cast<int>(text.size()), text.data());
                }
                break;
            case 1:
                if (displayResolutionIndex < displayResolutions.size())
                    std::snprintf(value, sizeof value, "%d X %d",
                                  displayResolutions[displayResolutionIndex].width,
                                  displayResolutions[displayResolutionIndex].height);
                break;
            case 2:
                std::snprintf(value, sizeof value, "%d FPS", settingsFrameLimit);
                break;
            case 3:
                std::snprintf(value, sizeof value, "%s", shadersEnabled ? "ON" : "OFF");
                break;
            case 4:
                std::snprintf(value, sizeof value, "%s", audio.enabled() ? "ON" : "OFF");
                break;
            case 5: {
                const float sliderX = SETTINGS_PANEL_X + 470.f;
                const float sliderY = rowY + 20.f;
                const float sliderWidth = 142.f;
                R.rect(sliderX, sliderY, sliderWidth, 8.f, {0.f, 0.f, 0.f, 0.8f});
                R.rect(sliderX, sliderY, sliderWidth * audio.volume(), 8.f,
                       {0.35f, 0.85f, 1.f, 1.f});
                R.rect(sliderX + sliderWidth * audio.volume() - 4.f, sliderY - 4.f,
                       8.f, 16.f, {0.95f, 0.98f, 1.f, 1.f});
                std::snprintf(value, sizeof value, "%d",
                              static_cast<int>(std::lround(audio.volume() * 100.f)));
                break;
            }
            case 6: {
                const std::string_view text = translate(languageTurkish ? "TURKISH" : "ENGLISH");
                std::snprintf(value, sizeof value, "%.*s", static_cast<int>(text.size()), text.data());
                break;
            }
            case 7: {
                const std::string_view text =
                    translate(styleNames[static_cast<std::size_t>(worldArtStyle)]);
                std::snprintf(value, sizeof value, "%.*s", static_cast<int>(text.size()), text.data());
                break;
            }
            case 8:
                {
                    const std::string_view text = translate("EDIT");
                    std::snprintf(value, sizeof value, "%.*s", static_cast<int>(text.size()), text.data());
                }
                break;
            default:
                break;
        }
        if (value[0] != '\0')
            drawPrologueText(R, value, SETTINGS_PANEL_X + 430.f, rowY + 15.f,
                             1.8f, 238.f, 18.f, textColor);
    }
    drawPrologueText(R, translate("UP DOWN MOVE  LEFT RIGHT CHANGE  ENTER SELECT  ESC CLOSE"),
                     SETTINGS_PANEL_X + 28.f, SETTINGS_PANEL_Y + SETTINGS_PANEL_HEIGHT - 32.f,
                     1.25f, SETTINGS_PANEL_WIDTH - 56.f, 16.f,
                     {0.58f, 0.7f, 0.84f, 1.f});
}

void Game::Impl::drawControlsMenu(Renderer& R) const {
    const float panelX = W * 0.5f - 350.f;
    const float panelY = 48.f;
    const float panelW = 700.f;
    const float panelH = 620.f;
    R.rect(0.f, 0.f, W, H, {0.006f, 0.012f, 0.03f, 0.9f});
    R.rect(panelX, panelY, panelW, panelH, {0.018f, 0.03f, 0.075f, 0.99f});
    R.rect(panelX, panelY, panelW, 4.f, {0.3f, 0.78f, 1.f, 1.f});
    drawPrologueText(R, translate("CONTROL BINDINGS"), panelX + 28.f, panelY + 22.f,
                     2.4f, panelW - 56.f, 26.f, {0.9f, 0.95f, 1.f, 1.f});

    for (std::size_t i = 0; i < KEY_ACTION_COUNT; ++i) {
        const float rowY = panelY + 70.f + static_cast<float>(i) * 31.f;
        const bool selected = static_cast<int>(i) == controlsSelection;
        R.rect(panelX + 20.f, rowY, panelW - 40.f, 27.f,
               selected ? Color{0.12f, 0.25f, 0.4f, 0.98f}
                        : Color{0.035f, 0.06f, 0.12f, 0.92f});
        if (selected)
            R.rect(panelX + 20.f, rowY, 4.f, 27.f, {0.35f, 0.84f, 1.f, 1.f});
        drawPrologueText(R, translate(KEY_ACTION_LABELS[i]), panelX + 38.f, rowY + 8.f,
                         1.25f, 350.f, 14.f,
                         selected ? Color{0.94f, 0.98f, 1.f, 1.f}
                                  : Color{0.72f, 0.8f, 0.9f, 1.f});
        const std::string binding = waitingForBinding && selected
            ? std::string(translate("PRESS A KEY")) : keyName(keyBindings[i]);
        drawPrologueText(R, binding, panelX + 470.f, rowY + 8.f, 1.25f, 190.f, 14.f,
                         selected ? Color{0.35f, 0.9f, 1.f, 1.f}
                                  : Color{0.8f, 0.87f, 0.96f, 1.f});
    }
    const std::string_view instructions =
        translate("ARROWS / W S SELECT  ENTER / SPACE REBIND  BACKSPACE DEFAULT  ESC BACK");
    drawPrologueText(R, instructions, panelX + 24.f, panelY + panelH - 34.f,
                     1.0f, panelW - 48.f, 14.f,
                     {0.58f, 0.7f, 0.84f, 1.f});
    if (waitingForBinding && bindingRejected)
        drawPrologueText(R, translate("KEY IN USE / RESERVED"),
                         panelX + 190.f, panelY + panelH - 61.f, 1.f, 320.f, 14.f,
                         {1.f, 0.66f, 0.34f, 1.f});
}

#ifdef __ANDROID__
    void Game::Impl::drawMobileFps(Renderer& R) {
    using Clock = std::chrono::steady_clock;
    const auto now = Clock::now();
    ++fpsFrameCount;
    const float elapsed = std::chrono::duration<float>(now - fpsSampleStart).count();
    if (elapsed >= 0.5f) {
        displayedFps = static_cast<int>(std::lround(fpsFrameCount / elapsed));
        fpsFrameCount = 0;
        fpsSampleStart = now;
    }

    constexpr float width = 82.f, height = 28.f;
    const float x = W - width - 18.f, y = 110.f;
    R.rect(x - 2.f, y - 2.f, width + 4.f, height + 4.f, {0.02f, 0.08f, 0.12f, 0.58f});
    R.quad(x, y, width, height, {0.035f, 0.13f, 0.18f, 0.94f},
           {0.015f, 0.035f, 0.075f, 0.94f});
    R.rect(x, y, 3.f, height, {0.2f, 0.92f, 0.78f, 0.95f});
    drawPrologueText(R, "FPS", x + 10.f, y + 9.f, 1.f, 28.f, 10.f,
                     {0.56f, 0.78f, 0.83f, 1.f});
    char value[8];
    std::snprintf(value, sizeof(value), "%d", displayedFps);
    drawPrologueText(R, value, x + 45.f, y + 8.f, 1.2f, 32.f, 12.f,
                     {0.42f, 1.f, 0.76f, 1.f});
}

void Game::Impl::drawMobileButton(Renderer& R, float x, float y, float w, float h,
                          std::string_view title, std::string_view binding, int key,
                          Color accent, bool disabled, float phase, int charges) const {
    const bool pressed = glfwGetKey(win, key) == GLFW_PRESS;
    const float pulse = 0.5f + 0.5f * std::sin(time * 3.2f + phase);
    const float pressOffset = pressed ? 3.f : 0.f;
    const float top = y + pressOffset;
    const float accentAlpha = disabled ? 0.22f : (pressed ? 1.f : 0.52f + pulse * 0.18f);
    if (!disabled && !pressed)
        R.rect(x - 2.f, top - 2.f, w + 4.f, h + 4.f,
               {accent.r, accent.g, accent.b, 0.08f + pulse * 0.08f});

    R.rect(x, top + 5.f, w, h, {0.008f, 0.015f, 0.035f, 0.78f});
    R.quad(x, top, w, h,
           {0.11f, 0.17f, 0.25f, disabled ? 0.73f : 0.9f},
           {0.025f, 0.045f, 0.085f, disabled ? 0.78f : 0.94f});
    R.rect(x, top, w, 3.f, {accent.r, accent.g, accent.b, accentAlpha});
    R.rect(x, top + 3.f, 2.f, h - 6.f,
           {accent.r * 0.72f, accent.g * 0.72f, accent.b * 0.72f, accentAlpha * 0.64f});
    R.rect(x + 2.f, top + h - 3.f, w - 2.f, 3.f,
           {0.008f, 0.015f, 0.03f, 0.94f});
    const float sweep = std::fmod(time * 0.38f + phase * 0.17f, 1.f);
    R.rect(x + 5.f + (w - 12.f) * sweep, top + 7.f, 2.f, h - 15.f,
           {accent.r, accent.g, accent.b, disabled ? 0.04f : 0.09f});

    const Color textColor = disabled ? Color{0.48f, 0.54f, 0.63f, 0.86f}
                                     : Color{0.91f, 0.96f, 1.f, 1.f};
    const float scale = w < 60.f ? 0.82f : 1.45f;
    const float titleWidth = R.measureText(title, scale * 0.4f * 24.f);
    drawPrologueText(R, title, x + (w - titleWidth) * 0.5f,
                     top + h * 0.43f - scale * 3.5f, scale, w - 6.f,
                     scale * 8.f, textColor);
    if (charges >= 0) {
        const float badgeX = x + w - 17.f;
        R.rect(badgeX - 1.f, top + 5.f, 14.f, 13.f, {0.005f, 0.015f, 0.035f, 0.92f});
        char count[2]{static_cast<char>('0' + std::clamp(charges, 0, 9)), '\0'};
        drawPrologueText(R, count, badgeX + 3.f, top + 7.f, 0.8f, 10.f, 9.f,
                         disabled ? Color{0.5f, 0.56f, 0.64f, 1.f} : accent);
    }
    const float bindingScale = w < 60.f ? 0.62f : 0.9f;
    const float bindingWidth = R.measureText(binding, bindingScale * 0.4f * 24.f);
    drawPrologueText(R, binding,
                     x + (w - bindingWidth) * 0.5f,
                     top + h - bindingScale * 8.f - 7.f, bindingScale,
                     w - 6.f, bindingScale * 8.f,
                     {accent.r, accent.g, accent.b, disabled ? 0.5f : 0.95f});
}

void Game::Impl::drawMobileControls(Renderer& R) const {
    const float padY = H - 148.f;
    const Color movement{0.15f, 0.69f, 1.f, 1.f};
    const Color action{0.18f, 0.87f, 0.83f, 1.f};
    drawMobileButton(R, 18.f, padY, 112.f, 112.f, translate("MOVE"),
                     keyName(boundKey(KeyAction::LEFT)), boundKey(KeyAction::LEFT),
                     movement, false, 0.f);
    drawMobileButton(R, 144.f, padY, 112.f, 112.f, translate("MOVE"),
                     keyName(boundKey(KeyAction::RIGHT)), boundKey(KeyAction::RIGHT),
                     movement, false, 0.8f);
    drawMobileButton(R, 18.f, H - 270.f, 238.f, 90.f, translate("DROP"),
                     keyName(boundKey(KeyAction::DROP)), boundKey(KeyAction::DROP),
                     {1.f, 0.65f, 0.16f, 1.f}, false, 1.2f);
    drawMobileButton(R, W - 292.f, H - 270.f, 122.f, 105.f, translate("SABER"),
                     keyName(boundKey(KeyAction::SABER)), boundKey(KeyAction::SABER),
                     {0.25f, 0.91f, 1.f, 1.f}, false, 2.f);
    drawMobileButton(R, W - 158.f, H - 158.f, 140.f, 122.f, translate("JUMP"),
                     keyName(boundKey(KeyAction::JUMP)), boundKey(KeyAction::JUMP),
                     {0.23f, 0.95f, 0.74f, 1.f}, false, 2.8f);

    static constexpr std::array<std::string_view, 10> labels{{
        "CAR", "FIRE", "NET", "CAT", "TYPE", "PULL", "BRIDGE", "ROCKET", "FLAME", "SLOW"
    }};
    static constexpr std::array<KeyAction, 10> actions{{
        KeyAction::CAR, KeyAction::FIRE, KeyAction::NET, KeyAction::CATAPULT,
        KeyAction::PLATFORM, KeyAction::PULL, KeyAction::BRIDGE,
        KeyAction::ROCKET, KeyAction::FLAME, KeyAction::SLOW
    }};
    static constexpr std::array<Color, 10> accents{{
        {0.2f, 0.78f, 1.f, 1.f}, {1.f, 0.43f, 0.18f, 1.f},
        {0.22f, 0.91f, 0.83f, 1.f}, {1.f, 0.74f, 0.24f, 1.f},
        {0.38f, 0.94f, 0.55f, 1.f}, {1.f, 0.82f, 0.3f, 1.f},
        {0.3f, 0.72f, 1.f, 1.f}, {1.f, 0.43f, 0.28f, 1.f},
        {1.f, 0.52f, 0.16f, 1.f}, {0.72f, 0.55f, 1.f, 1.f}
    }};
    const std::array<int, 10> charges{{
        carCharges, -1, netCharges, catapultCharges, platformTypeCharges,
        platformPullCharges, bridgeCharges, rocketCharges, flamethrowerCharges, slowTimeCharges
    }};
    const float actionRowY = H - ANDROID_ACTION_ROW_BOTTOM_OFFSET -
                             ANDROID_ACTION_ROW_HEIGHT;
    for (std::size_t i = 0; i < labels.size(); ++i) {
        drawMobileButton(R,
            ANDROID_ACTION_ROW_X + static_cast<float>(i) * ANDROID_ACTION_BUTTON_STEP,
            actionRowY, ANDROID_ACTION_BUTTON_WIDTH, ANDROID_ACTION_ROW_HEIGHT,
            translate(labels[i]), keyName(boundKey(actions[i])), boundKey(actions[i]), accents[i],
            charges[i] == 0, static_cast<float>(i) * 0.47f, charges[i]);
    }
}

#endif

    void Game::Impl::drawHUD(Renderer& R) {
    const int elapsedSeconds = static_cast<int>(levelElapsedTime);
    char timerLabel[24];
    const std::string_view timeText = translate("TIME");
    std::snprintf(timerLabel, sizeof timerLabel, "%.*s %02d:%02d",
                  static_cast<int>(timeText.size()), timeText.data(),
                  elapsedSeconds / 60, elapsedSeconds % 60);
    drawPrologueText(R, timerLabel, W * 0.5f - 39.f, 3.f, 1.3f, 100.f, 15.f,
                     {0.92f, 0.95f, 1.f, 1.f});
    char collectibleLabel[40];
    const std::string_view coinsText = translate("COINS");
    const std::string_view gemsText = translate("GEMS");
    std::snprintf(collectibleLabel, sizeof collectibleLabel, "%.*s %d  %.*s %d",
                  static_cast<int>(coinsText.size()), coinsText.data(), totalCoins,
                  static_cast<int>(gemsText.size()), gemsText.data(), totalGems);
    drawPrologueText(R, collectibleLabel, W * 0.5f - 74.f, 37.f, 1.1f, 190.f, 14.f,
                     {0.62f, 0.93f, 1.f, 1.f});
    char levelLabel[24];
    const std::string_view levelText = translate("LEVEL");
    std::snprintf(levelLabel, sizeof levelLabel, "%.*s %d",
                  static_cast<int>(levelText.size()), levelText.data(), level);
    drawPrologueText(R, levelLabel, 16.f, 21.f, 1.3f, 65.f, 15.f,
                     {1.f, 0.85f, 0.2f, 1.f});
    const PlayerRoster::Profile& pilgrim = PlayerRoster::get(selectedCharacter);
    drawPrologueText(R, pilgrim.name, 18.f, 43.f, 0.9f, 150.f, 12.f,
                     {pilgrim.armorTop.r, pilgrim.armorTop.g, pilgrim.armorTop.b, 1.f});
    for (int i = 0; i < level && i < 20; i++)
        R.rect(84 + i * 14, 16, 10, 20, {1.f, 0.85f, 0.2f, 0.95f});
    for (int i = 0; i < lives; i++)
        R.rect(W - 16.f - 20.f - i * 26.f, 16, 20, 20, {0.95f, 0.2f, 0.3f, 1.f});
    const float healthRatio = std::clamp(health / maxPlayerHealth(), 0.f, 1.f);
    const Color healthColor{1.f - healthRatio * 0.72f, 0.18f + healthRatio * 0.65f, 0.12f, 1.f};
    const float healthBarX = W - 162.f;
    const float healthIconX = healthBarX - 22.f;
    R.rect(healthIconX, 51, 5, 5, healthColor);
    R.rect(healthIconX + 8, 51, 5, 5, healthColor);
    R.rect(healthIconX, 56, 13, 5, healthColor);
    R.rect(healthIconX + 3, 61, 7, 4, healthColor);
    R.rect(healthIconX + 5, 65, 3, 2, healthColor);
    R.rect(healthBarX, 49, 140, 14, {0.f, 0.f, 0.f, 0.72f});
    R.rect(healthBarX + 2, 51, 136, 10, {0.22f, 0.08f, 0.1f, 0.92f});
    R.rect(healthBarX + 2, 51, 136 * healthRatio, 10, healthColor);
    const std::size_t paceRecord = static_cast<std::size_t>(std::max(0, level - 1));
    if (paceRecord < bestLevelTimes.size() && bestLevelTimes[paceRecord] > 0.f) {
        const float paceDelta = levelElapsedTime - bestLevelTimes[paceRecord];
        const int deltaAbs = std::max(0, static_cast<int>(std::fabs(paceDelta)));
        const int bestWhole = std::max(0, static_cast<int>(bestLevelTimes[paceRecord]));
        char paceLabel[64];
        std::snprintf(paceLabel, sizeof paceLabel, "BEST %02d:%02d  %c%d:%02d",
                      bestWhole / 60, bestWhole % 60,
                      paceDelta <= 0.f ? '-' : '+', deltaAbs / 60, deltaAbs % 60);
        const Color paceColor = paceDelta <= 0.f ? Color{0.42f, 1.f, 0.68f, 1.f}
                                                 : Color{1.f, 0.58f, 0.48f, 1.f};
        drawPrologueText(R, paceLabel, W - 416.f, 69.f, 0.95f, 230.f, 13.f, paceColor);
    }
    if (adrenalineActive()) {
        const float pulse = 0.62f + 0.38f * std::sin(time * 10.f);
        drawPrologueText(R, "ADRENALINE  KILLS x1.25", W - 416.f, 88.f, 0.95f,
                         230.f, 13.f, {1.f, 0.32f, 0.28f, pulse});
    }
    // journey bar: you (blue), Jumpers (red), destination (gold)
    float barX = W * 0.5f - 250, barW = 500, goal = plats[1].x + plats[1].w * 0.5f;
    R.rect(barX, 24, barW, 8, {0, 0, 0, 0.5f});
    R.rect(barX, 24, barW * std::clamp(pl.x / goal, 0.f, 1.f), 8, {0.4f, 1.f, 0.5f, 0.9f});
    if (checkpointPlatform >= 0) {
        float cx = barX + barW * std::clamp(plats[checkpointPlatform].x / goal, 0.f, 1.f);
        R.rect(cx - 2, 15, 4, 26, {0.2f, 1.f, 0.72f, 1});
    }
    for (auto& j : jumpers) {
        if (j.dead) continue;
        if (j.guardian && !prisonGuardAlive) continue;
        if (j.delay > 0) continue;
        const float markerX = barX + barW * std::clamp(j.a.x / goal, 0.f, 1.f);
        if (j.rival) {
            R.rect(markerX - 5, 17, 10, 20, {0.92f, 0.18f, 0.42f, 1});
            R.rect(markerX - 7, 14, 14, 4, {1.f, 0.72f, 0.24f, 1});
        } else {
            R.rect(markerX - 3, 20, 6, 16, {1.f, 0.25f, 0.3f, 1});
        }
    }
    R.rect(barX + barW * std::clamp(pl.x / goal, 0.f, 1.f) - 4, 18, 8, 20, {0.3f, 0.7f, 1.f, 1});
    R.rect(barX + barW - 4, 16, 8, 24, {1.f, 0.85f, 0.2f, 1});
    // Split the HUD across the top corners and leave the playfield unobscured.
    const float leftHudY = std::max(82.f, H - 200.f);
    const float rightHudY = std::max(82.f, H - 387.f);
    const float leftX = 20.f;
    const float leftW = W * 0.43f;
    const float rightW = 293.f;
    const float rightX = std::max(20.f, W - rightW - 20.f);
    drawPrologueText(R, "ACTIVE BUFFS", leftX, leftHudY, 1.08f, leftW, 16.f,
                     {0.82f, 0.91f, 1.f, 1.f});
    drawPrologueText(R, "POWER & GEAR", rightX, rightHudY, 1.08f, rightW, 16.f,
                     {0.82f, 0.91f, 1.f, 1.f});

    const auto drawGlyph = [&](int glyph, float x, float y, Color color) {
        const auto pixel = [&](float px, float py, float pw, float ph, Color c) {
            constexpr float scale = 1.4f;
            R.rect(x + px * scale, y + py * scale, pw * scale, ph * scale, c);
        };
        pixel(0.f, 0.f, 14.f, 14.f, {color.r * 0.2f, color.g * 0.2f,
                                   color.b * 0.2f, 0.9f});
        pixel(0.f, 0.f, 14.f, 2.f, color);
        switch (glyph) {
        case 0: // shield
            pixel(3.f, 3.f, 8.f, 8.f, color);
            pixel(5.f, 11.f, 4.f, 2.f, color);
            break;
        case 1: // speed
            pixel(2.f, 4.f, 8.f, 2.f, color);
            pixel(1.f, 7.f, 10.f, 2.f, color);
            pixel(4.f, 10.f, 7.f, 2.f, color);
            break;
        case 2: // jump
            pixel(6.f, 3.f, 3.f, 8.f, color);
            pixel(3.f, 4.f, 3.f, 3.f, color);
            pixel(9.f, 4.f, 3.f, 3.f, color);
            break;
        case 3: // parachute
            pixel(2.f, 3.f, 10.f, 3.f, color);
            pixel(4.f, 6.f, 2.f, 5.f, color);
            pixel(9.f, 6.f, 2.f, 5.f, color);
            break;
        case 4: // shade
            pixel(4.f, 3.f, 6.f, 6.f, color);
            pixel(3.f, 9.f, 8.f, 3.f, color);
            break;
        case 5: // car
            pixel(2.f, 5.f, 10.f, 5.f, color);
            pixel(4.f, 3.f, 6.f, 3.f, color);
            pixel(3.f, 10.f, 3.f, 2.f, color);
            pixel(9.f, 10.f, 3.f, 2.f, color);
            break;
        case 6: // fire
            pixel(5.f, 3.f, 5.f, 5.f, color);
            pixel(3.f, 7.f, 8.f, 5.f, color);
            break;
        case 7: // net
            pixel(2.f, 3.f, 10.f, 2.f, color);
            pixel(2.f, 7.f, 10.f, 2.f, color);
            pixel(2.f, 11.f, 10.f, 2.f, color);
            break;
        case 8: // catapult
            pixel(2.f, 10.f, 10.f, 2.f, color);
            pixel(4.f, 5.f, 2.f, 6.f, color);
            pixel(8.f, 4.f, 2.f, 7.f, color);
            break;
        case 9: // platform type
            pixel(3.f, 4.f, 8.f, 7.f, color);
            pixel(5.f, 6.f, 4.f, 3.f,
                   {0.015f, 0.025f, 0.05f, 1.f});
            break;
        case 10: // pull
            pixel(3.f, 3.f, 2.f, 9.f, color);
            pixel(4.f, 3.f, 7.f, 2.f, color);
            pixel(9.f, 5.f, 2.f, 4.f, color);
            break;
        case 11: // bridge
            pixel(2.f, 6.f, 10.f, 3.f, color);
            pixel(3.f, 9.f, 2.f, 3.f, color);
            pixel(9.f, 9.f, 2.f, 3.f, color);
            break;
        case 12: // rocket
            pixel(5.f, 3.f, 5.f, 8.f, color);
            pixel(6.f, 1.f, 3.f, 3.f, color);
            pixel(3.f, 8.f, 2.f, 4.f, color);
            pixel(10.f, 8.f, 2.f, 4.f, color);
            break;
        case 13: // flame
            pixel(3.f, 8.f, 3.f, 5.f, color);
            pixel(6.f, 4.f, 3.f, 9.f, color);
            pixel(9.f, 7.f, 3.f, 6.f, color);
            break;
        case 14: // slow time
            pixel(3.f, 3.f, 8.f, 2.f, color);
            pixel(5.f, 5.f, 4.f, 4.f, color);
            pixel(3.f, 10.f, 8.f, 2.f, color);
            break;
        case 15: // saber
            pixel(6.f, 2.f, 2.f, 8.f, color);
            pixel(3.f, 9.f, 8.f, 2.f, color);
            pixel(6.f, 11.f, 2.f, 2.f, color);
            break;
        }
    };

    struct TimedPowerHud { const char* label; float remaining; float duration; Color color; int glyph; };
    const std::array<TimedPowerHud, 5> timedPowers{{
        {"WARD", shieldTimer, 10.f, {0.25f, 0.85f, 1.f, 1.f}, 0},
        {"SPEED", speedTimer, 8.f, {1.f, 0.52f, 0.12f, 1.f}, 1},
        {"JUMP", jumpTimer, 8.f, {0.78f, 0.38f, 1.f, 1.f}, 2},
        {"FALL", parachuteTimer, 8.f, {0.25f, 1.f, 0.55f, 1.f}, 3},
        {"SHADE", ghostLifeTimer, GHOST_LIFE_DURATION, {0.55f, 0.9f, 1.f, 1.f}, 4}
    }};
    const float buffY = leftHudY + 30.f;
    for (std::size_t i = 0; i < timedPowers.size(); ++i) {
        const TimedPowerHud& power = timedPowers[i];
        const float y = buffY + static_cast<float>(i) * 31.f;
        const bool active = power.remaining > 0.f;
        const Color tint = active ? power.color : Color{0.25f, 0.31f, 0.4f, 0.72f};
        drawGlyph(power.glyph, leftX, y, tint);
        drawPrologueText(R, power.label, leftX + 30.f, y + 2.f, 0.9f,
                         72.f, 14.f, active ? Color{0.9f, 0.95f, 1.f, 1.f}
                                             : Color{0.48f, 0.55f, 0.67f, 0.82f});
        const float barX = leftX + 116.f;
        const float barW = std::min(160.f, leftW - 122.f);
        R.rect(barX, y + 4.f, barW, 16.f, {0.015f, 0.025f, 0.05f, 0.7f});
        if (active)
            R.rect(barX + 1.f, y + 5.f, (barW - 2.f) *
                       std::clamp(power.remaining / power.duration, 0.f, 1.f),
                   14.f, tint);
    }

    drawPrologueText(R, "THREE CHARGES  |  FIRE UNLIMITED",
                     rightX, rightHudY + 20.f, 0.76f, rightW,
                     11.f, {0.66f, 0.76f, 0.9f, 1.f});
    struct ChargePowerHud { const char* label; int charges; Color color; int glyph; };
    const std::array<ChargePowerHud, 11> chargedPowers{{
        {"CAR", carCharges, {0.35f, 0.85f, 1.f, 1.f}, 5},
        {"FIRE", -1, {1.f, 0.48f, 0.1f, 1.f}, 6},
        {"NET", netCharges, {0.72f, 0.92f, 1.f, 1.f}, 7},
        {"CAT", catapultCharges, {0.88f, 0.55f, 0.18f, 1.f}, 8},
        {"TYPE", platformTypeCharges, {0.35f, 0.9f, 0.65f, 1.f}, 9},
        {"PULL", platformPullCharges, {0.95f, 0.75f, 0.3f, 1.f}, 10},
        {"BRIDGE", bridgeCharges, {0.3f, 0.85f, 1.f, 1.f}, 11},
        {"ROCKET", rocketCharges, {0.92f, 0.34f, 0.2f, 1.f}, 12},
        {"FLAME", flamethrowerCharges, {1.f, 0.3f, 0.05f, 1.f}, 13},
        {"SLOW", slowTimeCharges, {0.7f, 0.58f, 1.f, 1.f}, 14},
        {"SABER", saberSlashCooldown <= 0.f ? 3 :
             static_cast<int>(std::floor((1.f - std::clamp(saberSlashCooldown / 0.52f,
                                                          0.f, 1.f)) * 3.f)),
             {0.35f, 0.85f, 1.f, 1.f}, 15}
    }};
    const float gearY = rightHudY + 43.f;
    for (std::size_t i = 0; i < chargedPowers.size(); ++i) {
        const ChargePowerHud& power = chargedPowers[i];
        const float y = gearY + static_cast<float>(i) * 30.f;
        drawGlyph(power.glyph, rightX, y, power.color);
        drawPrologueText(R, power.label, rightX + 30.f, y + 2.f, 0.9f,
                         76.f, 14.f, {0.93f, 0.95f, 1.f, 1.f});
        const float barX = rightX + 116.f;
        const float segmentW = 34.f;
        const float gap = 5.f;
        for (int segment = 0; segment < FEATURE_CHARGES_PER_LEVEL; ++segment) {
            const bool available = power.charges < 0 || segment < power.charges;
            const Color fill = available ? power.color : Color{0.17f, 0.22f, 0.31f, 1.f};
            R.rect(barX + static_cast<float>(segment) * (segmentW + gap), y + 4.f,
                   segmentW, 13.f, {0.015f, 0.025f, 0.05f, 0.72f});
            R.rect(barX + static_cast<float>(segment) * (segmentW + gap) + 1.f,
                   y + 5.f, segmentW - 2.f, 11.f, fill);
        }
        char count[8];
        if (power.charges < 0) std::snprintf(count, sizeof count, "INF");
        else std::snprintf(count, sizeof count, "%d/3", std::clamp(power.charges, 0, 3));
        drawPrologueText(R, count, rightX + 245.f, y + 2.f, 0.9f,
                         48.f, 13.f,
                         power.charges == 0 ? Color{0.5f, 0.56f, 0.65f, 1.f} : power.color);
    }
    R.rect(1000, 55, 5, 8, {0.9f, 0.92f, 1.f, 1.f});
    R.rect(1005, 51, 6, 16, {0.9f, 0.92f, 1.f, 1.f});
    const Color volumeIcon = audio.enabled() && audio.volume() > 0.f
        ? Color{0.9f, 0.92f, 1.f, 1.f} : Color{0.35f, 0.38f, 0.46f, 1.f};
    R.rect(1014, 53, 2, 12, volumeIcon);
    R.rect(1020, 55, 2, 8, volumeIcon);
    R.rect(VOLUME_SLIDER_X, 54, VOLUME_SLIDER_W, 8, {0.f, 0.f, 0.f, 0.65f});
    R.rect(VOLUME_SLIDER_X, 54, VOLUME_SLIDER_W * audio.volume(), 8, {0.35f, 0.85f, 1.f, 1.f});
    R.rect(VOLUME_SLIDER_X + VOLUME_SLIDER_W * audio.volume() - 4, 50, 8, 16, {1.f, 1.f, 1.f, 1.f});
    const bool shaderButtonHovered =
        selectionCursorX >= SHADER_BUTTON_X && selectionCursorX <= SHADER_BUTTON_X + SHADER_BUTTON_W &&
        selectionCursorY >= SHADER_BUTTON_Y && selectionCursorY <= SHADER_BUTTON_Y + SHADER_BUTTON_H;
    const Color shaderButtonColor = shadersEnabled
        ? (shaderButtonHovered ? Color{0.25f, 0.9f, 0.62f, 1.f} : Color{0.15f, 0.62f, 0.42f, 1.f})
        : (shaderButtonHovered ? Color{0.72f, 0.78f, 0.9f, 1.f} : Color{0.42f, 0.46f, 0.55f, 1.f});
    R.rect(SHADER_BUTTON_X, SHADER_BUTTON_Y, SHADER_BUTTON_W, SHADER_BUTTON_H,
           {0.015f, 0.025f, 0.08f, 0.88f});
    R.rect(SHADER_BUTTON_X, SHADER_BUTTON_Y, SHADER_BUTTON_W, 2.f, shaderButtonColor);
    R.rect(SHADER_BUTTON_X, SHADER_BUTTON_Y + SHADER_BUTTON_H - 2.f,
           SHADER_BUTTON_W, 2.f, shaderButtonColor);
    drawPrologueText(R, translate(shadersEnabled ? "SHADERS ON" : "SHADERS OFF"),
                     SHADER_BUTTON_X + 9.f, SHADER_BUTTON_Y + 8.f, 1.2f,
                     SHADER_BUTTON_W - 16.f, 15.f, shaderButtonColor);
    auto objectiveIndicator = [&](float y, const char* label, int current, int target,
                                  Color baseColor, int iconType) {
        const Color color = current >= target
            ? Color{0.25f, 0.85f, 0.55f, 1.f} : baseColor;
        if (iconType == 1) {
            R.rect(20.f, y + 1.f, 12.f, 14.f, color);
            R.rect(24.f, y + 4.f, 4.f, 8.f, {0.12f, 0.1f, 0.06f, 0.9f});
            R.rect(25.f, y + 5.f, 2.f, 6.f, {1.f, 0.88f, 0.42f, 1.f});
        } else if (iconType == 2) {
            R.rect(24.f, y + 1.f, 7.f, 4.f, color);
            R.rect(21.f, y + 5.f, 13.f, 6.f, color);
            R.rect(24.f, y + 11.f, 7.f, 4.f, color);
            R.rect(27.f, y + 5.f, 2.f, 6.f, {0.93f, 0.98f, 1.f, 0.85f});
        } else {
            R.rect(21.f, y + 1.f, 10.f, 5.f, color);
            R.rect(18.f, y + 6.f, 16.f, 7.f, color);
            R.rect(20.f, y + 13.f, 4.f, 3.f, color);
            R.rect(28.f, y + 13.f, 4.f, 3.f, color);
            R.rect(23.f, y + 7.f, 2.f, 2.f, {0.08f, 0.08f, 0.12f, 1.f});
            R.rect(28.f, y + 7.f, 2.f, 2.f, {0.08f, 0.08f, 0.12f, 1.f});
        }
        drawPrologueText(R, translate(label), 42.f, y + 1.f, 1.25f, 52.f, 14.f, color);
        char count[32];
        std::snprintf(count, sizeof count, "%d/%d", current, target);
        drawPrologueText(R, count, 96.f, y + 1.f, 1.25f, 90.f, 14.f,
                         {0.94f, 0.96f, 1.f, 1.f});
        R.rect(42.f, y + 14.f, 145.f, 4.f, {0.f, 0.f, 0.f, 0.65f});
        const float progress = std::clamp(current / static_cast<float>(std::max(1, target)),
                                          0.f, 1.f);
        R.rect(42.f, y + 14.f, 145.f * progress, 4.f, color);
    };
    if (ENABLE_AIS) {
        objectiveIndicator(77.f, "KILLS", levelKills, requiredKillCount(),
                           {1.f, 0.3f, 0.38f, 1.f}, false);
    }
    objectiveIndicator(101.f, "POINTS", currentLevelPoints(), requiredPointCount(),
                       {1.f, 0.75f, 0.22f, 1.f}, true);
    if (level <= static_cast<int>(MythicCampaign::realms.size()))
        objectiveIndicator(125.f, "SHARD", realmRelicFound ? 1 : 0, 1,
                           realmRelicFound ? Color{0.25f, 0.85f, 0.55f, 1.f}
                                           : Color{0.48f, 0.72f, 1.f, 1.f}, 2);
    char memoryArchive[32];
    std::snprintf(memoryArchive, sizeof memoryArchive, "MEMORY ARCHIVE  %d/10",
                  std::clamp(mythicRelicsRecovered, 0, 10));
    drawPrologueText(R, memoryArchive, 42.f, 151.f, 0.95f, 145.f, 13.f,
                     {0.68f, 0.82f, 0.98f, 0.9f});
    // Flow meter: builds through movement and kills, grants a kill-score
    // surge when full, and breaks partially when the player is hurt.
    {
        const float flowBarW = 320.f;
        const float flowBarX = W * 0.5f - flowBarW * 0.5f;
        const float flowBarY = H - 40.f;
        const bool surging = flowSurgeTimer > 0.f;
        const float wave = 0.5f + 0.5f * std::sin(time * (surging ? 14.f : 6.f));
        const Color flowColor = surging
            ? Color{1.f, 0.78f + 0.16f * wave, 0.22f, 1.f}
            : (adrenalineActive() ? Color{1.f, 0.32f, 0.3f, 1.f}
                                  : Color{0.25f, 0.85f, 1.f, 1.f});
        if (flowPulse > 0.f) {
            const float glow = 0.35f * flowPulse;
            R.rect(flowBarX - 4.f, flowBarY - 4.f, flowBarW + 8.f, 26.f,
                   {flowColor.r, flowColor.g, flowColor.b, glow});
        }
        const float flowRatio = std::clamp(flow / FLOW_MAX, 0.f, 1.f);
        R.rect(flowBarX, flowBarY, flowBarW, 18.f, {0.015f, 0.025f, 0.05f, 0.8f});
        R.rect(flowBarX + 2.f, flowBarY + 2.f, (flowBarW - 4.f) * flowRatio, 14.f,
               {flowColor.r, flowColor.g, flowColor.b,
                surging ? 1.f : 0.88f});
        char flowLabel[48];
        if (surging) {
            std::snprintf(flowLabel, sizeof flowLabel, "FLOW SURGE  KILLS x1.5  %.1fs",
                          flowSurgeTimer);
        } else {
            std::snprintf(flowLabel, sizeof flowLabel, "FLOW  %d%%",
                          static_cast<int>(std::lround(flow)));
        }
        drawPrologueText(R, flowLabel, flowBarX, flowBarY - 17.f, 1.05f,
                         flowBarW, 14.f, flowColor);
    }
    // arrow to destination when it is off-screen to the right
    if (plats[1].x - camX > W && std::fmod(time, 0.8f) < 0.55f) {
        float ax = W - 50, ay = H * 0.5f;
        R.rect(ax, ay - 4, 28, 8, {1.f, 0.9f, 0.3f, 0.85f});
        R.rect(ax + 20, ay - 12, 6, 24, {1.f, 0.9f, 0.3f, 0.85f});
        R.rect(ax + 26, ay - 6, 6, 12, {1.f, 0.9f, 0.3f, 0.85f});
    }
    // off-screen Jumper warnings (edges)
    for (auto& j : jumpers) {
        if (j.dead) continue;
        if (j.guardian && !prisonGuardAlive) continue;
        if (j.delay > 0) continue;
        float sx = j.a.x - camX, sy = SY(j.a.y + 20);
        if (sx < 0) R.rect(0, std::clamp(sy, 40.f, H - 40.f) - 5, 8, 10, {1.f, 0.25f, 0.3f, 0.9f});
        else if (sx > W) R.rect(W - 8, std::clamp(sy, 40.f, H - 40.f) - 5, 8, 10, {1.f, 0.25f, 0.3f, 0.9f});
    }
}

void Game::Impl::drawCheckpointNotification(Renderer& R) const {
    const float alpha = std::clamp(checkpointNotifyTimer / 0.35f, 0.f, 1.f);
    const float x = W * 0.5f - 155.f;
    // Keep this separate from the narrator card above it when a checkpoint
    // triggers a realm-specific voice line.
    const float y = H * 0.29f;
    R.rect(x, y, 310.f, 36.f, {0.015f, 0.055f, 0.065f, 0.82f * alpha});
    R.rect(x, y, 4.f, 36.f, {0.25f, 1.f, 0.78f, alpha});
    drawPrologueText(R, translate("CHECKPOINT SAVED"), x + 24.f, y + 10.f, 1.5f, 275.f, 18.f,
                     {0.55f, 1.f, 0.84f, alpha});
}

void Game::Impl::drawChestNotification(Renderer& R) const {
    const float alpha = std::clamp(chestNotifyTimer / 0.4f, 0.f, 1.f);
    const float x = W * 0.5f - 170.f;
    const float y = H * 0.23f;
    R.rect(x, y, 340.f, 52.f, {0.08f, 0.045f, 0.015f, 0.88f * alpha});
    R.rect(x, y, 5.f, 52.f, {1.f, 0.68f, 0.12f, alpha});
    drawPrologueText(R, translate("TREASURE FOUND"), x + 24.f, y + 7.f, 1.35f, 298.f, 16.f,
                     {1.f, 0.88f, 0.48f, alpha});

    char reward[64]{};
    switch (chestNotifyReward) {
        case ChestRewardType::COINS:
            std::snprintf(reward, sizeof(reward), "+%d %s", chestNotifyAmount,
                          languageTurkish ? "ALTIN" : "COINS");
            break;
        case ChestRewardType::GEMS:
            std::snprintf(reward, sizeof(reward), "+%d %s", chestNotifyAmount,
                          languageTurkish ? "CEVHER" : "GEMS");
            break;
        case ChestRewardType::POWERUP:
            std::snprintf(reward, sizeof(reward), "%.*s",
                          static_cast<int>(translate("POWER-UP ACQUIRED").size()),
                          translate("POWER-UP ACQUIRED").data());
            break;
        case ChestRewardType::EXTRA_LIFE:
            std::snprintf(reward, sizeof(reward), "%.*s",
                          static_cast<int>(translate("EXTRA LIFE").size()),
                          translate("EXTRA LIFE").data());
            break;
    }
    drawPrologueText(R, reward, x + 24.f, y + 29.f, 1.25f, 298.f, 15.f,
                     {1.f, 1.f, 0.82f, alpha});
}

void Game::Impl::drawKillCombo(Renderer& R) const {
    const auto easeOutCubic = [](float value) {
        value = std::clamp(value, 0.f, 1.f);
        const float inverse = 1.f - value;
        return 1.f - inverse * inverse * inverse;
    };
    const auto easeOutBack = [](float value) {
        value = std::clamp(value, 0.f, 1.f);
        constexpr float overshoot = 1.70158f;
        constexpr float overshoot2 = overshoot + 1.f;
        const float shifted = value - 1.f;
        return 1.f + overshoot2 * shifted * shifted * shifted +
               overshoot * shifted * shifted;
    };
    const auto accentFor = [](int combo) -> Color {
        if (combo >= 5) return {1.f, 0.45f, 0.82f, 1.f};
        if (combo >= 3) return {1.f, 0.72f, 0.22f, 1.f};
        if (combo == 2) return {0.42f, 0.94f, 1.f, 1.f};
        return {1.f, 0.93f, 0.7f, 1.f};
    };
    const auto taglineFor = [](int combo) -> const char* {
        if (combo == 2) return "COMBO";
        if (combo == 3) return "PERFECT TIMING";
        if (combo == 4) return "UNRELENTING";
        if (combo == 5) return "MYTHIC STREAK";
        if (combo > 5) return "LEGENDARY";
        return "";
    };
    const auto brighten = [](Color color, float amount) -> Color {
        return {std::min(1.f, color.r + amount),
                std::min(1.f, color.g + amount),
                std::min(1.f, color.b + amount),
                color.a};
    };

    for (const KillComboPopup& popup : killComboPopups) {
        if (popup.age >= popup.duration) continue;
        const float progress = std::clamp(popup.age / popup.duration, 0.f, 1.f);
        const float alpha = std::clamp((popup.duration - popup.age) /
                                           (popup.duration * 0.34f), 0.f, 1.f);

        const Color accent = accentFor(popup.combo);
        const float intro = std::clamp(popup.age / 0.17f, 0.f, 1.f);
        const float pop = 0.42f + 0.58f * easeOutBack(intro);
        const float mainBase = popup.combo >= 3
            ? 44.f + static_cast<float>(std::min(popup.combo - 3, 4)) * 2.4f
            : (popup.combo == 2 ? 37.f : 31.f);
        const float mainSize = mainBase * pop;
        const float subBase = popup.combo >= 2 ? 15.f : 14.f;
        const float subSize = subBase * (0.82f + 0.18f * pop);

        char mainText[16];
        std::snprintf(mainText, sizeof mainText, "×%d", popup.combo);
        char subText[72];
        const char* tagline = taglineFor(popup.combo);
        if (tagline[0] != '\0')
            std::snprintf(subText, sizeof subText, "%s · +%d", tagline, popup.points);
        else
            std::snprintf(subText, sizeof subText, "+%d", popup.points);

        const float mainWidth = R.measureText(mainText, mainSize);
        const float subWidth = R.measureText(subText, subSize);
        const float contentWidth = std::max(mainWidth, subWidth);
        const float mainCap = mainSize * 0.72f;
        const float subCap = subSize * 0.72f;
        const float lineGap = popup.combo >= 3 ? 5.f : 4.f;
        const float totalHeight = mainCap + lineGap + subCap;
        // Keep kills from thrown enemies, distant shots, or edge kills
        // readable: pin them beside the player instead of clipping them or
        // covering the HUD panels.
        const float rawCx = popup.x - camX;
        const float rawBaseCy = SY(popup.y) - 10.f;
        const float rise = easeOutCubic(progress) * (popup.combo >= 3 ? 66.f : 48.f);
        const float horizontalMargin = contentWidth * 0.5f + 58.f;
        const bool pinToPlayer = rawCx < 120.f || rawCx > W - 340.f ||
                                 rawBaseCy < 108.f || rawBaseCy > H - 88.f;
        float cx = std::clamp(rawCx, horizontalMargin, W - horizontalMargin);
        float rawCenterY = rawBaseCy - rise;
        if (pinToPlayer) {
            const float playerCx = pl.x - camX;
            const float side = rawCx >= playerCx ? 1.f : -1.f;
            cx = std::clamp(playerCx + side * 108.f,
                            horizontalMargin + 8.f, W - horizontalMargin - 8.f);
            rawCenterY = SY(pl.y + pl.h * 0.65f) - 86.f;
        }
        const float minCenterY = popup.combo >= 3 ? 126.f : 104.f;
        const float maxCenterY = H - (popup.combo >= 3 ? 104.f : 78.f);
        const float centerY = std::clamp(rawCenterY, minCenterY, maxCenterY);
        const float mainTop = centerY - totalHeight * 0.5f;
        const float subTop = mainTop + mainCap + lineGap;

        const float burstTime = std::clamp(
            popup.age / (popup.combo >= 3 ? 0.46f : 0.30f), 0.f, 1.f);
        const float burst = easeOutCubic(burstTime);
        const float burstFade = (1.f - burstTime) * (1.f - burstTime);

        if (popup.combo >= 2) {
            const int rayCount = popup.combo >= 3 ? 12 : 8;
            const float innerRadius =
                contentWidth * 0.38f + 10.f + burst * 26.f;
            const float rayLength =
                (popup.combo >= 3 ? 28.f : 18.f) * (0.65f + 0.35f * (1.f - burst));
            const float rayThickness = popup.combo >= 3 ? 3.f : 2.5f;
            const float spin = popup.combo >= 3 ? popup.age * 2.6f : popup.age * 1.3f;
            for (int i = 0; i < rayCount; ++i) {
                const float angle = spin + 2.f * PI_F * static_cast<float>(i) /
                                                static_cast<float>(rayCount);
                R.setLocalRotation(cx, centerY, angle);
                R.rect(cx + innerRadius, centerY - rayThickness * 0.5f,
                       rayLength, rayThickness,
                       {accent.r, accent.g, accent.b, 0.68f * burstFade});
                R.rect(cx + innerRadius, centerY - 1.f,
                       rayLength * 0.5f, 2.f,
                       {1.f, 1.f, 0.94f, 0.55f * burstFade});
            }
            R.clearLocalRotation();

            const float halfSide =
                (popup.combo >= 3 ? 54.f : 37.f) * (0.72f + 0.36f * burst) *
                (0.75f + 0.25f * pop);
            const float frameThickness = popup.combo >= 3 ? 2.5f : 2.f;
            const float frameAlpha = alpha * (0.55f + 0.35f * burstFade);
            const Color frameColor{accent.r, accent.g, accent.b, frameAlpha};
            R.setLocalRotation(cx, centerY, PI_F * 0.25f);
            R.rect(cx - halfSide, centerY - halfSide, halfSide * 2.f,
                   frameThickness, frameColor);
            R.rect(cx - halfSide, centerY + halfSide - frameThickness,
                   halfSide * 2.f, frameThickness, frameColor);
            R.rect(cx - halfSide, centerY - halfSide, frameThickness,
                   halfSide * 2.f, frameColor);
            R.rect(cx + halfSide - frameThickness, centerY - halfSide,
                   frameThickness, halfSide * 2.f, frameColor);
            if (popup.combo >= 3) {
                R.setLocalRotation(cx, centerY, -PI_F * 0.25f + popup.age * 0.8f);
                const float outerSide = halfSide * 1.28f;
                const Color outerColor{accent.r, accent.g, accent.b,
                                       frameAlpha * 0.62f};
                R.rect(cx - outerSide, centerY - outerSide, outerSide * 2.f,
                       frameThickness, outerColor);
                R.rect(cx - outerSide, centerY + outerSide - frameThickness,
                       outerSide * 2.f, frameThickness, outerColor);
                R.rect(cx - outerSide, centerY - outerSide, frameThickness,
                       outerSide * 2.f, outerColor);
                R.rect(cx + outerSide - frameThickness, centerY - outerSide,
                       frameThickness, outerSide * 2.f, outerColor);
            }
            R.clearLocalRotation();
        } else {
            const float reach = contentWidth * 0.5f + 10.f + burst * 22.f;
            const float glintLength = 14.f + 12.f * (1.f - burst);
            const float glintAlpha = alpha * (0.35f + 0.45f * burstFade);
            const Color glintColor{accent.r, accent.g, accent.b, glintAlpha};
            R.rect(cx - reach - glintLength, centerY - 1.25f,
                   glintLength, 2.5f, glintColor);
            R.rect(cx + reach, centerY - 1.25f,
                   glintLength, 2.5f, glintColor);
            R.rect(cx - 1.25f, centerY - reach * 0.48f - glintLength * 0.5f,
                   2.5f, glintLength * 0.5f, glintColor);
            R.rect(cx - 1.25f, centerY + reach * 0.48f,
                   2.5f, glintLength * 0.5f, glintColor);
        }

        const float plateScale =
            0.72f + 0.28f * easeOutCubic(std::clamp(popup.age / 0.13f, 0.f, 1.f));
        const float plateWidth = (contentWidth + 36.f) * plateScale;
        const float plateHeight = totalHeight + 16.f;
        const float plateX = cx - plateWidth * 0.5f;
        const float plateY = centerY - plateHeight * 0.5f;
        if (popup.combo >= 2) {
            R.rect(plateX - 3.f, plateY - 3.f, plateWidth + 6.f, plateHeight + 6.f,
                   {accent.r, accent.g, accent.b, 0.14f * alpha});
        }
        R.quad(plateX, plateY, plateWidth, plateHeight,
               {0.018f, 0.024f, 0.05f, 0.74f * alpha},
               {0.006f, 0.01f, 0.026f, 0.56f * alpha});
        R.rect(plateX, plateY, plateWidth, 2.f,
               {accent.r, accent.g, accent.b, 0.68f * alpha});
        R.rect(plateX, plateY + plateHeight - 2.f, plateWidth, 2.f,
               {accent.r, accent.g, accent.b, 0.45f * alpha});
        if (popup.combo >= 2) {
            R.rect(plateX, plateY, 3.f, plateHeight,
                   {accent.r, accent.g, accent.b, 0.85f * alpha});
            R.rect(plateX + plateWidth - 3.f, plateY, 3.f, plateHeight,
                   {accent.r, accent.g, accent.b, 0.85f * alpha});
        }

        const float mainX = cx - mainWidth * 0.5f;
        const float subX = cx - subWidth * 0.5f;
        const float mainShadow = std::max(2.f, mainSize * 0.055f);
        Color mainColor = brighten(accent, 0.10f);
        mainColor.a = alpha;
        const Color subColor{0.96f, 0.97f, 1.f, alpha * 0.95f};
        const Color shadowColor{0.005f, 0.008f, 0.018f, alpha * 0.92f};
        R.drawText(mainText, mainX + mainShadow, mainTop + mainShadow, mainSize,
                   0.f, mainSize * 1.2f, shadowColor);
        R.drawText(mainText, mainX, mainTop, mainSize, 0.f, mainSize * 1.2f,
                   mainColor);
        R.drawText(subText, subX + 1.5f, subTop + 1.5f, subSize,
                   0.f, subSize * 1.2f, shadowColor);
        R.drawText(subText, subX, subTop, subSize, 0.f, subSize * 1.2f,
                   subColor);
    }

    if (killCombo < 2 || killComboTimer <= 0.f) return;
    const Color accent = accentFor(killCombo);
    const float pulse = killComboPulse;
    const float pulseEase = pulse * pulse;
    const float remaining = std::clamp(killComboTimer / KILL_COMBO_WINDOW, 0.f, 1.f);
    const float lowBlink = remaining < 0.32f
        ? 0.68f + 0.32f * std::abs(std::sin(time * 16.f)) : 1.f;
    const float chipWidth = 214.f +
        std::min(24.f, static_cast<float>(killCombo - 2) * 5.f);
    const float chipHeight = 34.f + 6.f * pulseEase;
    const float chipX = W * 0.5f - chipWidth * 0.5f;
    const float chipY = 58.f - 3.f * pulseEase;

    if (pulseEase > 0.01f) {
        R.rect(chipX - 4.f, chipY - 4.f, chipWidth + 8.f, chipHeight + 8.f,
               {accent.r, accent.g, accent.b, 0.22f * pulseEase});
    }
    R.quad(chipX, chipY, chipWidth, chipHeight,
           {0.02f, 0.03f, 0.065f, 0.88f},
           {0.008f, 0.014f, 0.032f, 0.82f});
    R.rect(chipX, chipY, 4.f, chipHeight,
           {accent.r, accent.g, accent.b, lowBlink});
    R.rect(chipX, chipY, chipWidth, 1.5f,
           {accent.r, accent.g, accent.b, 0.55f * lowBlink});
    R.rect(chipX, chipY + chipHeight - 1.5f, chipWidth, 1.5f,
           {accent.r, accent.g, accent.b, 0.40f * lowBlink});

    char mult[16];
    std::snprintf(mult, sizeof mult, "×%d", killCombo);
    const float multSize = 26.f + 6.f * pulseEase;
    const float multWidth = R.measureText(mult, multSize);
    const float multLeft = chipX + 16.f;
    const float multTop = chipY + (chipHeight - multSize * 0.72f) * 0.5f;
    const Color multColor = brighten(accent, 0.10f);
    R.drawText(mult, multLeft + 2.f, multTop + 2.f, multSize,
               0.f, multSize * 1.2f, {0.005f, 0.008f, 0.018f, 0.9f});
    R.drawText(mult, multLeft, multTop, multSize, 0.f, multSize * 1.2f,
               multColor);

    const float rightX = chipX + std::max(82.f, 30.f + multWidth);
    const float barWidth = chipX + chipWidth - rightX - 16.f;
    R.drawText("COMBO", rightX, chipY + 6.f, 13.f, 0.f, 15.f,
               {0.86f, 0.9f, 0.98f, 0.95f});
    const float barY = chipY + chipHeight - 10.5f;
    R.rect(rightX, barY, barWidth, 4.5f, {0.01f, 0.015f, 0.03f, 0.85f});
    R.rect(rightX, barY, barWidth * remaining, 4.5f,
           {accent.r, accent.g, accent.b, 0.95f * lowBlink});
}

void Game::Impl::drawResultsOverlay(Renderer& R) const {
    const bool completed = arrived;
    const std::size_t record = static_cast<std::size_t>(std::max(0, level - 1));
    const bool hasBest = record < bestLevelScores.size() && bestLevelScores[record] > 0;
    const float shownTime = completed ? resultTime : levelElapsedTime;
    const int shownPoints = completed ? resultPoints : currentLevelPoints();
    const int shownCoins = completed ? resultCoins : totalCoins - levelCoinsStart;
    const int shownGems = completed ? resultGems : totalGems - levelGemsStart;
    const int shownKills = completed ? resultKills : levelKills;
    const float shownDamage = completed ? resultDamage : levelDamageTaken;
    const int medal = completed ? resultMedal
        : (shownGems > 0 || shownDamage <= 35.f ? 2 : 1);
    const char* medalText = medal >= 3 ? "GOLD MEDAL"
                          : medal == 2 ? "SILVER MEDAL" : "BRONZE MEDAL";
    const Color medalColor = medal >= 3 ? Color{1.f, 0.78f, 0.24f, 1.f}
                           : medal == 2 ? Color{0.78f, 0.9f, 1.f, 1.f}
                                        : Color{0.92f, 0.57f, 0.3f, 1.f};
    const float panelX = W * 0.5f - 300.f;
    const float panelY = H * 0.5f - 205.f;
    R.rect(0.f, 0.f, W, H, {0.008f, 0.018f, 0.035f, 0.78f});
    R.rect(panelX, panelY, 600.f, 410.f, {0.025f, 0.055f, 0.09f, 0.98f});
    R.rect(panelX, panelY, 600.f, 4.f, completed
        ? Color{0.25f, 0.95f, 0.65f, 1.f} : Color{1.f, 0.25f, 0.28f, 1.f});
    drawPrologueText(R, translate(completed ? "LEVEL COMPLETE" : "RUN OVER"),
                     panelX + 34.f, panelY + 22.f, 2.2f, 535.f, 28.f,
                     {0.94f, 0.97f, 1.f, 1.f});
    drawPrologueText(R, translate(medalText), panelX + 36.f, panelY + 68.f, 1.7f, 530.f, 22.f,
                     medalColor);

    char timeText[32];
    const int elapsed = std::max(0, static_cast<int>(shownTime));
    const std::string_view timeLabel = translate("TIME");
    std::snprintf(timeText, sizeof timeText, "%.*s %02d:%02d",
                  static_cast<int>(timeLabel.size()), timeLabel.data(),
                  elapsed / 60, elapsed % 60);
    char pointsText[32];
    const std::string_view pointsLabel = translate("POINTS");
    std::snprintf(pointsText, sizeof pointsText, "%.*s %d",
                  static_cast<int>(pointsLabel.size()), pointsLabel.data(), shownPoints);
    char coinsText[32];
    const std::string_view coinsLabel = translate("COINS");
    std::snprintf(coinsText, sizeof coinsText, "%.*s +%d",
                  static_cast<int>(coinsLabel.size()), coinsLabel.data(), shownCoins);
    char gemsText[32];
    const std::string_view gemsLabel = translate("GEMS");
    std::snprintf(gemsText, sizeof gemsText, "%.*s +%d",
                  static_cast<int>(gemsLabel.size()), gemsLabel.data(), shownGems);
    char damageText[32];
    const std::string_view damageLabel = translate("DAMAGE");
    std::snprintf(damageText, sizeof damageText, "%.*s %d",
                  static_cast<int>(damageLabel.size()), damageLabel.data(),
                  static_cast<int>(std::lround(shownDamage)));
    char killsText[32];
    const std::string_view killsLabel = translate("KILLS");
    std::snprintf(killsText, sizeof killsText, "%.*s %d/%d",
                  static_cast<int>(killsLabel.size()), killsLabel.data(),
                  shownKills, requiredKillCount());
    drawPrologueText(R, timeText, panelX + 38.f, panelY + 118.f, 1.5f, 245.f, 20.f,
                     {0.82f, 0.9f, 1.f, 1.f});
    drawPrologueText(R, pointsText, panelX + 315.f, panelY + 118.f, 1.5f, 245.f, 20.f,
                     {1.f, 0.84f, 0.34f, 1.f});
    drawPrologueText(R, coinsText, panelX + 38.f, panelY + 158.f, 1.5f, 245.f, 20.f,
                     {1.f, 0.85f, 0.25f, 1.f});
    drawPrologueText(R, gemsText, panelX + 315.f, panelY + 158.f, 1.5f, 245.f, 20.f,
                     {0.32f, 0.92f, 1.f, 1.f});
    drawPrologueText(R, damageText, panelX + 38.f, panelY + 198.f, 1.5f, 245.f, 20.f,
                     {1.f, 0.55f, 0.48f, 1.f});
    if (ENABLE_AIS)
        drawPrologueText(R, killsText, panelX + 315.f, panelY + 198.f, 1.5f, 245.f, 20.f,
                         {1.f, 0.58f, 0.62f, 1.f});

    if (hasBest) {
        char bestText[64];
        const int bestSeconds = std::max(0, static_cast<int>(bestLevelTimes[record]));
        const std::string_view bestLabel = translate("BEST");
        std::snprintf(bestText, sizeof bestText, "%.*s %d PTS  %02d:%02d",
                      static_cast<int>(bestLabel.size()), bestLabel.data(),
                      bestLevelScores[record], bestSeconds / 60, bestSeconds % 60);
        drawPrologueText(R, bestText, panelX + 38.f, panelY + 245.f, 1.35f, 520.f, 18.f,
                         {0.63f, 0.78f, 0.91f, 1.f});
    }
    if (completed && resultNewBest) {
        const char* bestBanner = resultNewBestScore && resultNewBestTime
            ? "NEW BEST SCORE & TIME"
            : resultNewBestTime ? "NEW BEST TIME" : "NEW BEST SCORE";
        drawPrologueText(R, translate(bestBanner), panelX + 38.f, panelY + 278.f,
                         1.45f, 520.f, 20.f, {0.38f, 1.f, 0.68f, 1.f});
    }
    drawPrologueText(R, translate(completed ? "ENTER / SPACE / JUMP TO CONTINUE"
                                            : "ENTER TO RETRY"),
                     panelX + 38.f, panelY + 345.f, 1.35f, 530.f, 18.f,
                     {0.92f, 0.95f, 1.f, 1.f});
}
