#include "game_impl.h"

void Game::Impl::drawKeyBadge(Renderer& R, float centerX, KeyAction action) const {
    std::string label = keyName(boundKey(action));
    if (boundKey(action) == GLFW_KEY_SPACE) label = "SP";
    else if (label.size() > 2) label.resize(2);
    R.rect(centerX - 9, 72, 18, 18, {0.f, 0.f, 0.f, 0.7f});
    drawPrologueText(R, label, centerX - static_cast<float>(label.size()) * 2.4f,
                     76.f, 0.8f, 18.f, 9.f, {1.f, 1.f, 1.f, 1.f});
}

std::array<unsigned char, 7> Game::Impl::prologueGlyph(char c) {
    static constexpr unsigned char lowercase[26][7] = {
        {0, 0, 14, 1, 15, 17, 15}, {16, 16, 30, 17, 17, 17, 30},
        {0, 0, 14, 16, 16, 17, 14}, {1, 1, 15, 17, 17, 17, 15},
        {0, 0, 14, 17, 31, 16, 14}, {6, 9, 8, 28, 8, 8, 8},
        {0, 0, 15, 17, 15, 1, 14}, {16, 16, 30, 17, 17, 17, 17},
        {4, 0, 12, 4, 4, 4, 14}, {2, 0, 6, 2, 2, 18, 12},
        {16, 16, 18, 20, 24, 20, 18}, {12, 4, 4, 4, 4, 4, 14},
        {0, 0, 26, 21, 21, 21, 21}, {0, 0, 30, 17, 17, 17, 17},
        {0, 0, 14, 17, 17, 17, 14}, {0, 0, 30, 17, 30, 16, 16},
        {0, 0, 15, 17, 15, 1, 1}, {0, 0, 22, 25, 16, 16, 16},
        {0, 0, 15, 16, 14, 1, 30}, {8, 8, 28, 8, 8, 9, 6},
        {0, 0, 17, 17, 17, 19, 13}, {0, 0, 17, 17, 17, 10, 4},
        {0, 0, 17, 17, 21, 21, 10}, {0, 0, 17, 10, 4, 10, 17},
        {0, 0, 17, 17, 15, 1, 14}, {0, 0, 31, 2, 4, 8, 31}
    };
    static constexpr unsigned char alphabet[26][7] = {
        {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30},
        {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30},
        {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
        {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17},
        {31, 4, 4, 4, 4, 4, 31}, {7, 2, 2, 2, 18, 18, 12},
        {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
        {17, 27, 21, 21, 17, 17, 17}, {17, 25, 21, 19, 17, 17, 17},
        {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16},
        {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
        {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4},
        {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},
        {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
        {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31}
    };
    if (c >= 'a' && c <= 'z') {
        std::array<unsigned char, 7> rows{};
        std::copy_n(lowercase[c - 'a'], rows.size(), rows.begin());
        return rows;
    }
    if (c >= 'A' && c <= 'Z') {
        std::array<unsigned char, 7> rows{};
        std::copy_n(alphabet[c - 'A'], rows.size(), rows.begin());
        return rows;
    }
    switch (c) {
        case '0': return {14, 17, 19, 21, 25, 17, 14};
        case '1': return {4, 12, 4, 4, 4, 4, 14};
        case '2': return {14, 17, 1, 2, 4, 8, 31};
        case '3': return {30, 1, 1, 14, 1, 1, 30};
        case '4': return {2, 6, 10, 18, 31, 2, 2};
        case '5': return {31, 16, 16, 30, 1, 1, 30};
        case '6': return {14, 16, 16, 30, 17, 17, 14};
        case '7': return {31, 1, 2, 4, 8, 8, 8};
        case '8': return {14, 17, 17, 14, 17, 17, 14};
        case '9': return {14, 17, 17, 15, 1, 1, 14};
        case ',': return {0, 0, 0, 0, 0, 4, 8};
        case '.': return {0, 0, 0, 0, 0, 6, 6};
        case '-': return {0, 0, 0, 31, 0, 0, 0};
        case ':': return {0, 6, 6, 0, 6, 6, 0};
        case ';': return {0, 6, 6, 0, 6, 4, 8};
        case '?': return {14, 17, 1, 2, 4, 0, 4};
        default: return {};
    }
}

void Game::Impl::drawPrologueText(Renderer& R, std::string_view text, float x, float y,
                          float scale, float maxWidth, float lineHeight, Color color) const {
    const float advance = scale * 6.f;
    float cx = x, cy = y;
    size_t pos = 0;
    while (pos < text.size()) {
        if (text[pos] == '\n') {
            cx = x;
            cy += lineHeight;
            pos++;
            continue;
        }
        if (text[pos] == ' ') {
            cx += advance;
            pos++;
            continue;
        }
        size_t end = text.find_first_of(" \n", pos);
        if (end == std::string_view::npos) end = text.size();
        const float wordWidth = static_cast<float>(end - pos) * advance;
        if (cx > x && cx + wordWidth > x + maxWidth) {
            cx = x;
            cy += lineHeight;
        }
        while (pos < end) {
            if (pos + 2 < end && text[pos] == '\xE2' && text[pos + 1] == '\x80' && text[pos + 2] == '\x94') {
                R.rect(cx, cy + 3.f * scale, advance * 1.5f, scale, color);
                cx += advance * 1.6f;
                pos += 3;
                continue;
            }
            const auto rows = prologueGlyph(text[pos]);
            for (int row = 0; row < 7; row++)
                for (int col = 0; col < 5; col++)
                    if (rows[row] & (1 << (4 - col)))
                        R.rect(cx + col * scale, cy + row * scale, scale - 0.2f, scale - 0.2f, color);
            cx += advance;
            pos++;
        }
    }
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
    const float titleWidth = static_cast<float>(title.size()) * scale * 6.f;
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
    const float bindingWidth = static_cast<float>(binding.size()) * bindingScale * 6.f;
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
        carCharges, fireCharges, netCharges, catapultCharges, platformTypeCharges,
        platformPullCharges, bridgeCharges, rocketCharges, flamethrowerCharges, slowTimeCharges
    }};
    const float actionRowY = H - ANDROID_ACTION_ROW_BOTTOM_OFFSET -
                             ANDROID_ACTION_ROW_HEIGHT;
    for (std::size_t i = 0; i < labels.size(); ++i) {
        drawMobileButton(R,
            ANDROID_ACTION_ROW_X + static_cast<float>(i) * ANDROID_ACTION_BUTTON_STEP,
            actionRowY, ANDROID_ACTION_BUTTON_WIDTH, ANDROID_ACTION_ROW_HEIGHT,
            translate(labels[i]), keyName(boundKey(actions[i])), boundKey(actions[i]), accents[i],
            charges[i] <= 0, static_cast<float>(i) * 0.47f, charges[i]);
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
    for (int i = 0; i < level && i < 20; i++)
        R.rect(84 + i * 14, 16, 10, 20, {1.f, 0.85f, 0.2f, 0.95f});
    for (int i = 0; i < lives; i++)
        R.rect(W - 16.f - 20.f - i * 26.f, 16, 20, 20, {0.95f, 0.2f, 0.3f, 1.f});
    const float healthRatio = std::clamp(health / MAX_PLAYER_HEALTH, 0.f, 1.f);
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
    auto timerBar = [&](float x, float remaining, float duration, Color color) {
        if (remaining <= 0) return;
        R.rect(x - 12, 49, 8, 10, color);
        R.rect(x, 51, 72, 6, {0.f, 0.f, 0.f, 0.55f});
        R.rect(x, 51, 72 * std::clamp(remaining / duration, 0.f, 1.f), 6, color);
    };
    timerBar(92, shieldTimer, 10.f, {0.25f, 0.85f, 1.f, 1});
    timerBar(178, speedTimer, 8.f, {1.f, 0.52f, 0.12f, 1});
    timerBar(264, jumpTimer, 8.f, {0.78f, 0.38f, 1.f, 1});
    timerBar(350, parachuteTimer, 8.f, {0.25f, 1.f, 0.55f, 1});
    timerBar(526, ghostLifeTimer, GHOST_LIFE_DURATION, {0.55f, 0.9f, 1.f, 1});
    Color carColor = carCharges <= 0 ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.35f, 0.85f, 1.f, 1};
    R.rect(440, 51, 30, 8, carColor);
    R.rect(447, 46, 14, 6, carColor);
    R.rect(444, 58, 6, 4, {0.85f, 0.9f, 1.f, 1});
    R.rect(461, 58, 6, 4, {0.85f, 0.9f, 1.f, 1});
    Color fireColor = fireActive ? Color{1.f, 0.78f, 0.08f, 1} :
                      fireCharges <= 0 ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{1.f, 0.38f, 0.06f, 1};
    R.rect(620, 53, 12, 10, fireColor);
    R.rect(623, 47, 7, 8, fireColor);
    R.rect(624, 56, 4, 4, {1.f, 0.9f, 0.28f, 1});
    Color netColor = netCharges <= 0 ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.72f, 0.92f, 1.f, 1};
    R.rect(666, 48, 3, 17, netColor);
    R.rect(656, 51, 23, 3, netColor);
    R.rect(659, 57, 17, 3, netColor);
    Color catapultColor = catapultCharges <= 0 ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.88f, 0.55f, 0.18f, 1};
    R.rect(704, 53, 26, 5, catapultColor);
    R.rect(708, 58, 5, 8, catapultColor);
    R.rect(721, 58, 5, 8, catapultColor);
    R.rect(713, 48, 7, 7, catapultColor);
    Color transformColor = platformTypeCharges <= 0 ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.35f, 0.9f, 0.65f, 1};
    R.rect(744, 57, 30, 5, transformColor);
    R.rect(748, 50, 4, 8, transformColor);
    R.rect(766, 50, 4, 8, transformColor);
    R.rect(756, 46, 9, 8, transformColor);
    Color pullColor = platformPullCharges <= 0 ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.95f, 0.75f, 0.3f, 1};
    R.rect(790, 48, 3, 16, pullColor);
    R.rect(790, 48, 12, 3, pullColor);
    R.rect(800, 48, 3, 9, pullColor);
    R.rect(798, 55, 7, 3, pullColor);
    Color bridgeColor = bridgeCharges <= 0 ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.3f, 0.85f, 1.f, 1};
    R.rect(816, 50, 25, 5, bridgeColor);
    R.rect(819, 55, 4, 9, bridgeColor);
    R.rect(834, 55, 4, 9, bridgeColor);
    Color rocketColor = rocketCharges <= 0 ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.92f, 0.34f, 0.2f, 1};
    R.rect(854, 48, 12, 17, rocketColor);
    R.rect(857, 43, 6, 6, {0.82f, 0.88f, 0.94f, 1});
    R.rect(857, 64, 6, 5, {1.f, 0.68f, 0.18f, rocketCharges <= 0 ? 0.45f : 1});
    Color flamethrowerColor = flamethrowerActive ? Color{1.f, 0.78f, 0.08f, 1} :
                              flamethrowerCharges <= 0 ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{1.f, 0.3f, 0.05f, 1};
    R.rect(882, 59, 12, 5, flamethrowerColor);
    R.rect(886, 53, 5, 6, flamethrowerColor);
    R.rect(884, 47, 8, 8, flamethrowerColor);
    R.rect(886, 44, 4, 5, {1.f, 0.88f, 0.28f, flamethrowerActive ? 1.f : 0.85f});
    const Color slowTimeColor = slowTimeTimer > 0.f ? Color{0.52f, 0.82f, 1.f, 1.f} :
                                slowTimeCharges <= 0 ? Color{0.35f, 0.38f, 0.46f, 0.8f} :
                                               Color{0.7f, 0.58f, 1.f, 1.f};
    R.rect(949, 47, 22, 4, slowTimeColor);
    R.rect(958, 51, 4, 5, slowTimeColor);
    R.rect(949, 56, 22, 4, slowTimeColor);
    R.rect(952, 51, 5, 5, slowTimeColor);
    R.rect(954, 62, 18, 3, {0.f, 0.f, 0.f, 0.65f});
    R.rect(954, 62, 18 * std::clamp(slowTimeTimer / SLOW_TIME_DURATION, 0.f, 1.f), 3, slowTimeColor);
    const std::array<int, 10> remainingCharges{{
        carCharges, fireCharges, netCharges, catapultCharges, platformTypeCharges,
        platformPullCharges, bridgeCharges, rocketCharges, flamethrowerCharges,
        slowTimeCharges
    }};
    const std::array<float, 10> chargeCenters{{455.f, 626.f, 667.f, 717.f, 759.f,
                                                798.f, 829.f, 860.f, 888.f, 960.f}};
    const std::array<Color, 10> chargeColors{{
        {0.35f, 0.85f, 1.f, 1.f}, {1.f, 0.38f, 0.06f, 1.f},
        {0.72f, 0.92f, 1.f, 1.f}, {0.88f, 0.55f, 0.18f, 1.f},
        {0.35f, 0.9f, 0.65f, 1.f}, {0.95f, 0.75f, 0.3f, 1.f},
        {0.3f, 0.85f, 1.f, 1.f}, {0.92f, 0.34f, 0.2f, 1.f},
        {1.f, 0.3f, 0.05f, 1.f}, {0.7f, 0.58f, 1.f, 1.f}
    }};
    for (std::size_t ability = 0; ability < remainingCharges.size(); ++ability) {
        for (int charge = 0; charge < FEATURE_CHARGES_PER_LEVEL; ++charge) {
            const bool available = charge < remainingCharges[ability];
            const Color color = available
                ? chargeColors[ability]
                : Color{0.22f, 0.26f, 0.33f, 0.95f};
            R.rect(chargeCenters[ability] - 4.f + charge * 4.f, 68.f, 3.f, 2.5f, color);
        }
    }
    const Color saberColor = saberSlashCooldown <= 0.f
        ? Color{0.35f, 0.85f, 1.f, 1.f} : Color{0.35f, 0.42f, 0.52f, 0.85f};
    R.rect(979, 57, 19, 3, saberColor);
    R.rect(984, 52, 4, 13, {1.f, 0.78f, 0.28f, 1.f});
    R.rect(982, 56, 8, 3, {0.8f, 0.88f, 1.f, 1.f});
    drawKeyBadge(R, 455, KeyAction::CAR);
    drawKeyBadge(R, 626, KeyAction::FIRE);
    drawKeyBadge(R, 667, KeyAction::NET);
    drawKeyBadge(R, 717, KeyAction::CATAPULT);
    drawKeyBadge(R, 759, KeyAction::PLATFORM);
    drawKeyBadge(R, 798, KeyAction::PULL);
    drawKeyBadge(R, 829, KeyAction::BRIDGE);
    drawKeyBadge(R, 860, KeyAction::ROCKET);
    drawKeyBadge(R, 888, KeyAction::FLAME);
    drawKeyBadge(R, 960, KeyAction::SLOW);
    drawKeyBadge(R, 989, KeyAction::SABER);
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
                                  Color baseColor, bool pointIcon) {
        const Color color = current >= target
            ? Color{0.25f, 0.85f, 0.55f, 1.f} : baseColor;
        if (pointIcon) {
            R.rect(20.f, y + 1.f, 12.f, 14.f, color);
            R.rect(24.f, y + 4.f, 4.f, 8.f, {0.12f, 0.1f, 0.06f, 0.9f});
            R.rect(25.f, y + 5.f, 2.f, 6.f, {1.f, 0.88f, 0.42f, 1.f});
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
    const float y = H * 0.19f;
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
    if (completed && resultNewBest)
        drawPrologueText(R, translate("NEW PERSONAL BEST"), panelX + 38.f, panelY + 278.f,
                         1.45f, 520.f, 20.f, {0.38f, 1.f, 0.68f, 1.f});
    drawPrologueText(R, translate(completed ? "ENTER / SPACE / JUMP TO CONTINUE"
                                            : "ENTER TO RETRY"),
                     panelX + 38.f, panelY + 345.f, 1.35f, 530.f, 18.f,
                     {0.92f, 0.95f, 1.f, 1.f});
}
