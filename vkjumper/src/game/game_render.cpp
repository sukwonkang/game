#include "game_impl.h"

void Game::Impl::draw(Renderer& R) {
    R.setShadersEnabled(shadersEnabled);
    R.setPlayerLight(0.f, 0.f, 0.f);
    R.setAmbientLighting(1.f);
    R.setScreenTransform(0.f, 0.f, 1.f, 0.f);
    if (showPrologue) {
        drawPrologue(R);
#ifdef __ANDROID__
        drawMobileFps(R);
        if (!settingsMenuOpen) drawMobileControls(R);
#endif
        if (settingsMenuOpen) drawSettingsMenu(R);
        if (controlsMenuOpen) drawControlsMenu(R);
        return;
    }
    R.setScreenTransform(shakeX, shakeY, 1.f + zoomPunch, cameraRoll);
    const BackgroundTheme& theme = backgroundThemeForStyle(worldArtStyle);
#ifndef __ANDROID__
    const float cycle = std::fmod(time / 90.f + 0.15f, 1.f);
    const float sunHeight = std::sin(cycle * 2.f * PI_F);
    const float daylightLinear = std::clamp((sunHeight + 0.18f) / 0.36f, 0.f, 1.f);
    const float daylight = daylightLinear * daylightLinear * (3.f - 2.f * daylightLinear);
    BackgroundTheme currentTheme = theme;
    const float night = 1.f - daylight;
    currentTheme.skyTop = mixColor(theme.skyTop, {0.012f, 0.018f, 0.068f, 1.f}, night);
    currentTheme.skyBottom = mixColor(theme.skyBottom, {0.045f, 0.075f, 0.16f, 1.f}, night);
    currentTheme.farMountain = mixColor(theme.farMountain, {0.025f, 0.045f, 0.10f, 1.f}, night);
    currentTheme.nearMountain = mixColor(theme.nearMountain, {0.018f, 0.030f, 0.075f, 1.f}, night);
    const WeatherState weather = currentWeather();
    const float storm = std::max(weather.rain, weather.snow);
    currentTheme.skyTop = mixColor(currentTheme.skyTop, {0.13f, 0.17f, 0.22f, 1.f}, storm * 0.38f);
    currentTheme.skyBottom = mixColor(currentTheme.skyBottom, {0.22f, 0.27f, 0.30f, 1.f}, storm * 0.24f);
    currentTheme.cloud.a *= 0.2f + 0.8f * daylight;
    currentTheme.star.a *= 0.12f + 0.88f * night;
    currentTheme.moon.a *= 0.25f + 0.75f * night;
    R.setDayNight(daylight);
    R.background(currentTheme.skyTop, currentTheme.skyBottom, time);
    drawCelestialBackdrop(R, currentTheme, daylight);
    drawBackgroundClouds(R, currentTheme);
    drawAmbientWildlife(R, daylight);
    drawDistantMountains(R, currentTheme);
    R.setAmbientLighting(0.48f + 0.52f * daylight);
#else
    R.background(theme.skyTop, theme.skyBottom, time);
    drawCelestialBackdrop(R, theme, 1.f);
    drawBackgroundClouds(R, theme);
    drawDistantMountains(R, theme);
#endif
    float flashlightStrength = 0.f;
#ifndef __ANDROID__
    flashlightStrength = std::pow(1.f - daylight, 1.5f);
#endif
    R.setPlayerLight(pl.x - camX, SY(pl.y + pl.h * 0.68f), flashlightStrength);
    // rising lines show the world is moving up
    //float off = std::fmod(scroll, 90.f);
    //for (int i = -2; i < 14; i++) R.rect(0, SY(i * 90.f + off), W, 2, {1, 1, 1, 0.05f});

    // world edges
    if (camX < 0) R.rect(0, 0, -camX, H, {0, 0, 0, 1});
    float rightEdge = worldW - camX;
    if (rightEdge < W) R.rect(rightEdge, 0, W - rightEdge, H, {0.02f, 0.02f, 0.05f, 1});

    // destination beacon
    const Platform& d = plats[1];
    float bx = d.x + d.w * 0.5f - camX;
    if (bx > -100 && bx < W + 100) R.quad(bx - 30, 0, 60, H, {1.f, 0.9f, 0.3f, 0.0f}, {1.f, 0.9f, 0.3f, 0.22f});

    drawPrisoner(R);
    for (auto& p : plats) drawPlatform(R, p);
    for (const Platform& p : plats) drawPlatformAction(R, p);
    for (const Platform& p : plats) drawTreasureChest(R, p);
    drawPursuitZone(R);
    drawCheckpointCue(R);
    for (auto& p : plats) {
        if (!p.coin || !p.solid) continue;
        float cx = p.x + p.w * 0.5f - camX, cy = SY(p.y + 55.f);
        if (cx < -20 || cx > W + 20 || cy < -20 || cy > H + 20) continue;
        float s = 7.f + 2.f * std::sin(time * 6.f + p.x);
        R.rect(cx - s, cy - 9, s * 2, 18, {1.f, 0.85f, 0.15f, 1});
        R.rect(cx - s * 0.5f, cy - 5, s, 10, {1.f, 0.96f, 0.6f, 1});
    }
    for (const Platform& p : plats) {
        if (!p.gem || !p.solid) continue;
        const float cx = p.x + p.w * 0.5f - camX;
        const float cy = SY(p.y + 78.f);
        if (cx < -20.f || cx > W + 20.f || cy < -20.f || cy > H + 20.f) continue;
        const float pulse = 0.9f + 0.1f * std::sin(time * 4.f + p.x);
        R.rect(cx - 4.f * pulse, cy - 10.f * pulse, 8.f * pulse, 20.f * pulse,
               {0.15f, 0.88f, 1.f, 1.f});
        R.rect(cx - 9.f * pulse, cy - 4.f * pulse, 18.f * pulse, 8.f * pulse,
               {0.15f, 0.88f, 1.f, 1.f});
        R.rect(cx - 2.f, cy - 7.f, 4.f, 14.f, {0.86f, 1.f, 1.f, 1.f});
    }
    for (const Platform& p : plats) drawPowerup(R, p);
    // flag
    float gx = bx, gy = SY(d.y);
    R.rect(gx - 2, gy - 100, 4, 100, {0.95f, 0.95f, 0.95f, 1});
    R.rect(gx + 2, gy - 100, 40 + std::sin(time * 5.f) * 3.f, 26, {1.f, 0.82f, 0.1f, 1});

    for (const Hazard& h : hazards) drawHazard(R, h);
    for (auto& j : jumpers) {
        if (j.rival && j.rivalMode == RivalMode::WINDUP) drawRivalTarget(R, j);
        drawJumper(R, j);
    }
    for (const PatrolEnemy& enemy : patrolEnemies) drawPatrolEnemy(R, enemy);
    for (const EnemyProjectile& projectile : enemyProjectiles) drawEnemyProjectile(R, projectile);
    drawFallingObjects(R);
    if (carRiding) drawSpacecar(R);
    if (netActive || netEnemyHeld) drawNetGrapple(R);
    if (platformPullActive) drawPlatformPullRope(R);
    if (catapultActive) drawCatapult(R);
    if (fireActive) drawFireball(R);
    for (const Fireball& shot : playerFireShots) drawFireball(R, shot);
    for (const Fireball& flame : flameShots) drawFlamethrower(R, flame);
    if (ghostLifeTimer > 0) drawGhost(R);
    drawDoubleJumpThrust(R);
    drawPlatformParticles(R);
    drawPlayer(R);
    if (rocketRiding) drawRocket(R);
    drawBloodParticles(R);
    drawAetherMotes(R);

    // ceiling spikes + danger glow
    float cy0 = SY(WH);
    if (cy0 > -30) {
        float x0 = std::floor(camX / 40.f) * 40.f;
        for (float x = x0; x < camX + W + 40; x += 40.f) {
            float sx = x - camX;
            Color c{0.85f, 0.88f, 0.95f, 1};
            R.rect(sx + 2, cy0 - 40, 36, 40, {0.2f, 0.2f, 0.28f, 1});
            R.rect(sx + 2, cy0, 36, 5, c); R.rect(sx + 8, cy0 + 5, 24, 5, c);
            R.rect(sx + 14, cy0 + 10, 12, 5, c); R.rect(sx + 18, cy0 + 15, 4, 4, c);
        }
        R.rect(0, 0, W, std::max(0.f, cy0), {0.2f, 0.2f, 0.28f, 1});
    }
    float danger = std::clamp((pl.y + pl.h - (WH - 170.f)) / 170.f, 0.f, 1.f);
    if (danger > 0) R.quad(0, std::max(0.f, cy0), W, 170, {1.f, 0.1f, 0.1f, 0.5f * danger}, {1.f, 0.1f, 0.1f, 0.f});
    // lava
    float ly = SY(LAVA_Y) + std::sin(time * 4.f) * 3.f;
    Color dangerColor{1.f, 0.42f, 0.08f, 0.96f};
    SurfaceMaterial dangerMaterial = SurfaceMaterial::Lava;
    switch (worldArtStyle) {
        case 1:
            dangerColor = {0.92f, 0.52f, 0.16f, 0.96f};
            dangerMaterial = SurfaceMaterial::Stone;
            break;
        case 2:
            dangerColor = {0.12f, 0.58f, 0.30f, 0.96f};
            dangerMaterial = SurfaceMaterial::Water;
            break;
        case 3:
            dangerColor = {0.68f, 0.12f, 0.31f, 0.96f};
            dangerMaterial = SurfaceMaterial::Lava;
            break;
        case 4:
            dangerColor = {0.06f, 0.72f, 1.f, 0.96f};
            dangerMaterial = SurfaceMaterial::Energy;
            break;
        case 5:
            dangerColor = {0.58f, 0.23f, 0.94f, 0.96f};
            dangerMaterial = SurfaceMaterial::Energy;
            break;
        default:
            break;
    }
#ifndef __ANDROID__
    if (ly < H)
        R.materialRect(0, ly - 34, W, H - ly + 34, dangerColor, dangerMaterial);
#else
    if (ly < H)
        R.quad(0, ly - 14, W, H - ly + 14, dangerColor,
               {dangerColor.r * 0.62f, dangerColor.g * 0.24f,
                dangerColor.b * 0.21f, 1.f});
#endif

#ifndef __ANDROID__
    drawEnvironmentAtmosphere(R, daylight);
#endif
    drawImpactEffects(R);
    R.setScreenTransform(0.f, 0.f, 1.f, 0.f);
    R.setAmbientLighting(1.f);
    drawHUD(R);
    drawKillCombo(R);
    drawComboOverdrive(R);
    drawMythicSceneCue(R);
    if (openingMessageTimer > 0) drawOpeningMessage(R);
    if (exitMessageTimer > 0) drawExitLockedMessage(R);
    if (rivalMessageTimer > 0 && !arrived) drawRivalMessage(R);
    if (checkpointNotifyTimer > 0.f && !arrived && !over)
        drawCheckpointNotification(R);
    if (chestNotifyTimer > 0.f && !arrived && !over)
        drawChestNotification(R);
    drawPursuitZoneNotification(R);
    if (over) {
        R.rect(0, 0, W, H, {0.6f, 0.05f, 0.05f, 0.45f});
        for (int i = 0; i < 5; i++) R.rect(W / 2 - 150 + i * 64, H / 2 - 20, 40, 40, {1, 1, 1, 0.9f});
    }
    if (arrived) R.rect(0, 0, W, H, {0.2f, 1.f, 0.4f, 0.15f});
    if (levelFlash > 0) R.rect(0, 0, W, H, {1, 1, 1, 0.25f * levelFlash});
    if (platformSelectMode) drawPlatformSelectionOverlay(R);
    if (settingsMenuOpen) drawSettingsMenu(R);
    if (controlsMenuOpen) drawControlsMenu(R);
    if (arrived || over) drawResultsOverlay(R);
    if (arrived && rivalMessageTimer > 0.f) drawRivalMessage(R);
    if (missionJournalOpen) drawMythicJournal(R);
    if (mythicEndingChoiceOpen || mythicEndingResolved) drawMythicEnding(R);
    if (missionBriefingActive) drawGodMissionBriefing(R);
#ifdef __ANDROID__
    else if (!settingsMenuOpen) drawMobileControls(R);
    drawMobileFps(R);
#endif
}

void Game::Impl::drawMythicSceneCue(Renderer& R) const {
    if (activeMythicVisual == MythicScene::VisualCue::None || activeMythicVisualTimer <= 0.f)
        return;
    const float alpha = std::clamp(activeMythicVisualTimer / 1.25f, 0.f, 1.f);
    const float pulse = 0.82f + 0.18f * std::sin(time * 7.f);
    const float x = std::clamp(pl.x - camX, 44.f, W - 44.f);
    const float y = std::clamp(SY(pl.y + pl.h + 34.f), 70.f, H - 95.f);
    Color glow = {0.68f, 0.83f, 1.f, alpha * 0.7f};
    switch (activeMythicVisual) {
    case MythicScene::VisualCue::HaloPulse: glow = {1.f, 0.69f, 0.3f, alpha}; break;
    case MythicScene::VisualCue::WaterRipple: glow = {0.24f, 0.79f, 1.f, alpha}; break;
    case MythicScene::VisualCue::EmberRise: glow = {1.f, 0.43f, 0.19f, alpha}; break;
    case MythicScene::VisualCue::StarDisk: glow = {0.64f, 0.76f, 1.f, alpha}; break;
    case MythicScene::VisualCue::ScaleTilt: glow = {0.94f, 0.81f, 0.47f, alpha}; break;
    case MythicScene::VisualCue::RootGlow: glow = {0.48f, 0.9f, 0.49f, alpha}; break;
    case MythicScene::VisualCue::FogPart: glow = {0.71f, 0.78f, 0.91f, alpha}; break;
    case MythicScene::VisualCue::RedGust: glow = {1.f, 0.25f, 0.24f, alpha}; break;
    case MythicScene::VisualCue::SigilSequence: glow = {0.93f, 0.63f, 1.f, alpha}; break;
    case MythicScene::VisualCue::MemoryFlare: glow = {0.38f, 0.93f, 0.9f, alpha}; break;
    case MythicScene::VisualCue::None: return;
    }
    const float radius = 12.f * pulse;
    R.rect(x - radius, y - 2.f, radius * 2.f, 4.f, glow);
    R.rect(x - 2.f, y - radius, 4.f, radius * 2.f, glow);
    R.rect(x - radius * 0.55f, y - radius * 0.55f, radius * 1.1f, radius * 1.1f,
           {glow.r, glow.g, glow.b, glow.a * 0.72f});
    if (activeMythicVisual == MythicScene::VisualCue::WaterRipple ||
        activeMythicVisual == MythicScene::VisualCue::ScaleTilt ||
        activeMythicVisual == MythicScene::VisualCue::SigilSequence) {
        const float spread = (1.4f - activeMythicVisualTimer) * 24.f;
        R.rect(x - radius - spread, y - radius - spread * 0.25f,
               radius * 2.f + spread * 2.f, 2.f, glow);
        R.rect(x - radius - spread, y + radius + spread * 0.25f,
               radius * 2.f + spread * 2.f, 2.f, glow);
    }
}

void Game::Impl::drawDoubleJumpThrust(Renderer& R) const {
    for (const BoostParticle& particle : doubleJumpParticles) {
        const float x = particle.x - camX;
        const float y = SY(particle.y);
        if (x < -28.f || x > W + 28.f || y < -32.f || y > H + 32.f) continue;
        const float progress = std::clamp(particle.age / particle.lifetime, 0.f, 1.f);
        const float fade = 1.f - progress;
        if (particle.smoke) {
            const float puff = particle.size * (0.75f + progress * 0.8f);
            const Color smoke{0.53f, 0.64f, 0.77f, 0.32f * fade};
            R.rect(x - puff, y - puff * 0.38f, puff * 2.f, puff * 0.76f, smoke);
            R.rect(x - puff * 0.58f, y - puff * 0.6f, puff * 1.16f, puff * 1.2f,
                   {0.62f, 0.69f, 0.78f, 0.18f * fade});
            continue;
        }
        const float length = particle.size * (1.5f + progress * 2.5f);
        const float width = particle.size * (0.45f + fade * 0.55f);
        const Color outer{1.f, 0.22f + fade * 0.3f, 0.045f, 0.78f * fade};
        const Color inner{1.f, 0.83f, 0.32f, 0.9f * fade};
        R.rect(x - width, y - length * 0.15f, width * 2.f, length, outer);
        R.rect(x - width * 0.38f, y, width * 0.76f, length * 0.62f, inner);
    }
}

void Game::Impl::drawPlatformParticles(Renderer& R) const {
    for (const PlatformParticle& particle : platformParticles) {
        const float x = particle.x - camX;
        const float y = SY(particle.y);
        if (x < -20.f || x > W + 20.f || y < -20.f || y > H + 20.f) continue;
        const float progress = std::clamp(particle.age / particle.lifetime, 0.f, 1.f);
        const float fade = 1.f - progress;
        const float size = particle.size * (0.55f + 0.45f * fade);
        const Color color{particle.color.r, particle.color.g, particle.color.b,
                          particle.color.a * fade};
        if (particle.streak) {
            const float length = size * (2.4f + progress * 2.0f);
            R.rect(x - size * 0.55f, y - length * 0.5f,
                   size * 1.1f, length,
                   {color.r, color.g, color.b, color.a * 0.28f});
            R.rect(x - size * 0.32f, y - length * 0.5f,
                   size * 0.64f, length, color);
            R.rect(x - size * 0.14f, y - length * 0.22f,
                   size * 0.28f, length * 0.5f,
                   {1.f, 1.f, 1.f, color.a * 0.65f});
            R.rect(x - size * 0.6f, y - size * 0.22f,
                   size * 1.2f, size * 0.44f,
                   {color.r, color.g, color.b, color.a * 0.7f});
        } else {
            R.rect(x - size * 0.78f, y - size * 0.78f,
                   size * 1.56f, size * 1.56f,
                   {color.r, color.g, color.b, color.a * 0.22f});
            R.rect(x - size * 0.5f, y - size * 0.5f, size, size, color);
            R.rect(x - size * 0.24f, y - size * 0.24f,
                   size * 0.48f, size * 0.48f,
                   {1.f, 0.98f, 0.92f, color.a * 0.62f});
        }
    }
}

void Game::Impl::drawPlatformSelectionOverlay(Renderer& R) const {
    R.rect(0, 0, W, H, {0.015f, 0.02f, 0.06f, 0.55f});
    int index = hoveredPlatformIndex();
    if (index < 0) return;
    const Platform& p = plats[index];
    float sx = p.x - camX, sy = SY(p.y);
    float platformHeight = 6.f + (p.fixed ? 40.f : 12.f);
    Color highlight{1.f, 0.9f, 0.25f, 1.f};
    R.rect(sx - 3, sy - 3, p.w + 6, 3, highlight);
    R.rect(sx - 3, sy + platformHeight, p.w + 6, 3, highlight);
    R.rect(sx - 3, sy, 3, platformHeight, highlight);
    R.rect(sx + p.w, sy, 3, platformHeight, highlight);
}

void Game::Impl::drawBloodParticles(Renderer& R) const {
    for (const BloodParticle& particle : bloodParticles) {
        const float x = particle.x - camX;
        const float y = SY(particle.y);
        if (x < -8.f || x > W + 8.f || y < -8.f || y > H + 8.f) continue;
        const float alpha = std::clamp(particle.life / particle.maxLife, 0.f, 1.f);
        R.rect(x - particle.size * 0.5f, y - particle.size,
               particle.size, particle.size * 1.6f,
               {particle.color.r, particle.color.g, particle.color.b, alpha});
    }
}

void Game::Impl::drawAetherMotes(Renderer& R) const {
    const Color cyan{0.42f, 0.95f, 1.f, 1.f};
    const Color gold{1.f, 0.85f, 0.36f, 1.f};
    const Color blue{0.22f, 0.62f, 1.f, 1.f};
    const Color warm{1.f, 0.60f, 0.22f, 1.f};
    const Color ivory{1.f, 0.98f, 0.9f, 1.f};
    for (const AetherMote& mote : aetherMotes) {
        const float sx = mote.x - camX;
        const float sy = SY(mote.y);
        if (sx < -26.f || sx > W + 26.f || sy < -26.f || sy > H + 26.f) continue;
        const float remaining = std::clamp(mote.lifetime - mote.age, 0.f, 1.5f) / 1.5f;
        const float twinkle = 0.5f + 0.5f * std::sin(mote.phase + mote.age * 7.5f);
        const float alpha = (0.28f + 0.72f * remaining) * (0.72f + 0.28f * twinkle);
        const bool rich = mote.value >= 2;
        const Color core = rich ? gold : cyan;
        const Color halo = rich ? warm : blue;
        const float size = (rich ? 6.4f : 5.2f) + 1.5f * twinkle;

        R.rect(sx - 12.f, sy - 12.f, 24.f, 24.f, {halo.r, halo.g, halo.b, 0.10f * alpha});
        R.rect(sx - 8.f, sy - 8.f, 16.f, 16.f, {halo.r, halo.g, halo.b, 0.20f * alpha});
        R.rect(sx - size, sy - 1.2f, size * 2.f, 2.4f, {core.r, core.g, core.b, 0.82f * alpha});
        R.rect(sx - 1.2f, sy - size, 2.4f, size * 2.f, {core.r, core.g, core.b, 0.82f * alpha});
        R.setLocalRotation(sx, sy, PI_F * 0.25f);
        R.rect(sx - size * 0.55f, sy - size * 0.55f, size * 1.1f, size * 1.1f,
               {core.r, core.g, core.b, 0.92f * alpha});
        R.rect(sx - size * 0.24f, sy - size * 0.24f, size * 0.48f, size * 0.48f,
               {ivory.r, ivory.g, ivory.b, alpha});
        R.clearLocalRotation();

        for (int i = 0; i < 2; ++i) {
            const float a = mote.phase * (i == 0 ? 1.f : -1.f) +
                            static_cast<float>(i) * PI_F;
            const float radius = 8.f + 2.f * twinkle;
            const Color spark = i == 0 ? ivory : core;
            R.rect(sx + std::cos(a) * radius - 1.5f,
                   sy + std::sin(a) * radius - 1.5f,
                   3.f, 3.f, {spark.r, spark.g, spark.b, 0.78f * alpha});
        }
        if (std::fabs(mote.vx) + std::fabs(mote.vy) > 30.f)
            R.rect(sx - mote.vx * 0.025f - 1.2f,
                   sy + mote.vy * 0.025f - 1.2f,
                   2.4f, 2.4f, {halo.r, halo.g, halo.b, 0.42f * alpha});
    }
}

void Game::Impl::drawCelestialBackdrop(Renderer& R, const BackgroundTheme& theme,
                               float daylight) const {
    for (const BackgroundStar& star : backgroundStars) {
        float x = star.x - camX * BACKGROUND_PARALLAX_X;
        float y = H - (star.y - camY * BACKGROUND_PARALLAX_Y);
        if (x < -3.f || x > W + 3.f || y < -3.f || y > H + 3.f) continue;
        R.rect(x, y, star.size, star.size, theme.star);
        if (star.size > 2.f)
            R.rect(x - 1.f, y + star.size * 0.5f, star.size + 2.f, 1.f,
                   {theme.star.r, theme.star.g, theme.star.b, theme.star.a * 0.45f});
    }

    for (std::size_t i = 0; i < celestialBodies.size(); i++) {
        const CelestialBody& body = celestialBodies[i];
        float x = body.x - camX * BACKGROUND_PARALLAX_X;
        float y = H - (body.y - camY * BACKGROUND_PARALLAX_Y);
        if (x < -body.radius * 3.f || x > W + body.radius * 3.f ||
            y < -body.radius * 3.f || y > H + body.radius * 3.f) continue;
        const Color surface = body.palette == 0 ? theme.moon
                              : body.palette == 1 ? theme.planet
                              : theme.accent;
        drawCelestialBody(R, x, y, body, surface, theme.accent);
    }
#ifndef __ANDROID__
    const float phase = std::fmod(time / 90.f + 0.15f, 1.f);
    if (phase < 0.5f) {
        const float progress = phase * 2.f;
        drawCycleOrb(R, W * progress, H * (0.75f - 0.46f * std::sin(progress * PI_F)),
                     25.f, {theme.moon.r, theme.moon.g, theme.moon.b, daylight},
                     {theme.accent.r, theme.accent.g, theme.accent.b, daylight});
    } else {
        const float progress = (phase - 0.5f) * 2.f;
        drawCycleOrb(R, W * progress, H * (0.75f - 0.42f * std::sin(progress * PI_F)),
                     20.f, {theme.moon.r, theme.moon.g, theme.moon.b, 1.f - daylight},
                     {theme.planet.r, theme.planet.g, theme.planet.b, 1.f - daylight});
    }
#endif
}

void Game::Impl::drawCycleOrb(Renderer& R, float cx, float cy, float radius,
                      Color surface, Color glow) const {
    for (int layer = 4; layer > 0; --layer) {
        const float rx = radius * (1.f + layer * 0.55f);
        const float ry = radius * (0.78f + layer * 0.45f);
        for (float dy = -ry; dy <= ry; dy += 6.f) {
            const float t = dy / ry;
            const float halfWidth = rx * std::sqrt(std::max(0.f, 1.f - t * t));
            R.rect(cx - halfWidth, cy + dy, halfWidth * 2.f, 6.f,
                   {glow.r, glow.g, glow.b, glow.a * 0.045f * (1.f - t * t)});
        }
    }
    for (float dy = -radius; dy <= radius; dy += 2.f) {
        const float t = dy / radius;
        const float halfWidth = radius * std::sqrt(std::max(0.f, 1.f - t * t));
        const float shade = 0.88f + 0.12f * (1.f - std::fabs(t));
        R.rect(cx - halfWidth, cy + dy, halfWidth * 2.f, 2.f,
               {surface.r * shade, surface.g * shade, surface.b * shade, surface.a});
    }
}

void Game::Impl::drawImpactEffects(Renderer& R) const {
    const auto drawRing = [&](float cx, float cy, float radius, float thickness,
                              float alpha, Color color) {
        const float innerRadius = std::max(0.f, radius - thickness);
        for (float dy = -radius; dy <= radius; dy += 4.f) {
            const float outerHalf = std::sqrt(std::max(0.f, radius * radius - dy * dy));
            const float innerHalf = std::fabs(dy) < innerRadius
                ? std::sqrt(std::max(0.f, innerRadius * innerRadius - dy * dy))
                : 0.f;
            const float width = outerHalf - innerHalf;
            if (width <= 0.f) continue;
            R.rect(cx - outerHalf, cy + dy, width, 4.f,
                   {color.r, color.g, color.b, alpha});
            R.rect(cx + innerHalf, cy + dy, width, 4.f,
                   {color.r, color.g, color.b, alpha});
        }
    };

    for (const ImpactShockwave& wave : impactShockwaves) {
        const float progress = std::clamp(wave.age / wave.duration, 0.f, 1.f);
        const float radius = 8.f + wave.maxRadius * progress;
        const float cx = wave.x - camX;
        const float cy = SY(wave.y);
        if (cx < -radius - 8.f || cx > W + radius + 8.f ||
            cy < -radius - 8.f || cy > H + radius + 8.f) continue;
        const float alpha = wave.strength * (1.f - progress) * 0.42f;
        const float thickness = 6.f * (1.f - progress) + 2.f;
        drawRing(cx, cy, radius, thickness, alpha, {0.55f, 0.86f, 1.f, alpha});
        drawRing(cx, cy, radius * 0.68f, thickness * 0.7f,
                 alpha * 0.42f, {0.92f, 0.98f, 1.f, alpha * 0.42f});
    }

    if (lightningTimer > 0.f) {
        const float elapsed = 0.11f - lightningTimer;
        float pulse = 0.f;
        if (elapsed < 0.028f) pulse = 1.f - elapsed / 0.028f;
        else if (elapsed >= 0.05f && elapsed < 0.078f)
            pulse = 1.f - (elapsed - 0.05f) / 0.028f;
        if (pulse > 0.f)
            R.rect(0.f, 0.f, W, H,
                   {0.82f, 0.91f, 1.f, 0.3f * lightningStrength * pulse});
    }
}

void Game::Impl::drawCheckpointCue(Renderer& R) const {
    if (checkpointPulseTimer <= 0.f) return;
    const float progress = 1.f - checkpointPulseTimer / 1.25f;
    const float radius = 8.f + progress * 34.f;
    const float alpha = 0.9f * (1.f - progress);
    const float cx = checkpointCueX - camX;
    const float cy = SY(checkpointCueY) - 8.f;
    if (cx < -radius || cx > W + radius || cy < -radius || cy > H + radius) return;
    for (int i = 0; i < 20; ++i) {
        const float angle = 2.f * PI_F * i / 20.f;
        R.rect(cx + std::cos(angle) * radius - 2.f,
               cy + std::sin(angle) * radius - 2.f, 4.f, 4.f,
               {0.25f, 1.f, 0.78f, alpha});
    }
}

void Game::Impl::drawLiquidPool(Renderer& R, float cx, float surfaceY, float width,
                        bool lava) const {
    constexpr int bands = 4;
    const float bandHeight = 4.f;
    for (int i = 0; i < bands; ++i) {
        const float t = (static_cast<float>(i) + 0.5f) / bands;
        const float shape = 0.66f + 0.34f * std::sin(t * PI_F);
        const float wave = std::sin(time * (lava ? 2.4f : 1.7f) +
                                    t * 5.f + cx * 0.025f) * 1.2f;
        Color upper = lava ? Color{1.f, 0.42f, 0.06f, 0.96f}
                           : Color{0.12f, 0.68f, 0.92f, 0.92f};
        Color lower = lava ? Color{0.58f, 0.07f, 0.015f, 1.f}
                           : Color{0.035f, 0.28f, 0.58f, 0.94f};
        switch (worldArtStyle) {
            case 1:
                upper = lava ? Color{1.f, 0.59f, 0.18f, 0.96f}
                             : Color{0.29f, 0.69f, 0.79f, 0.92f};
                lower = lava ? Color{0.60f, 0.18f, 0.035f, 1.f}
                             : Color{0.08f, 0.34f, 0.52f, 0.94f};
                break;
            case 2:
                upper = lava ? Color{0.97f, 0.38f, 0.07f, 0.96f}
                             : Color{0.18f, 0.72f, 0.42f, 0.92f};
                lower = lava ? Color{0.56f, 0.10f, 0.02f, 1.f}
                             : Color{0.045f, 0.34f, 0.20f, 0.94f};
                break;
            case 3:
                upper = lava ? Color{0.91f, 0.12f, 0.31f, 0.96f}
                             : Color{0.40f, 0.20f, 0.56f, 0.92f};
                lower = lava ? Color{0.39f, 0.025f, 0.10f, 1.f}
                             : Color{0.12f, 0.055f, 0.24f, 0.94f};
                break;
            case 4:
                upper = lava ? Color{1.f, 0.28f, 0.12f, 0.96f}
                             : Color{0.06f, 0.84f, 1.f, 0.92f};
                lower = lava ? Color{0.58f, 0.04f, 0.08f, 1.f}
                             : Color{0.025f, 0.28f, 0.57f, 0.94f};
                break;
            case 5:
                upper = lava ? Color{1.f, 0.35f, 0.34f, 0.96f}
                             : Color{0.46f, 0.42f, 0.98f, 0.92f};
                lower = lava ? Color{0.47f, 0.045f, 0.20f, 1.f}
                             : Color{0.14f, 0.12f, 0.54f, 0.94f};
                break;
            default:
                break;
        }
        R.materialQuad(cx - width * shape * 0.5f, surfaceY + i * bandHeight + wave,
                       width * shape, bandHeight + 1.f, upper, lower,
                       lava ? SurfaceMaterial::Lava : SurfaceMaterial::Water);
    }
}

void Game::Impl::drawFoliage(Renderer& R, const Platform& platform, float sx, float sy) const {
    if (platform.t != P_NORMAL || !platform.solid) return;
    const WeatherState weather = currentWeather();
    const float wind = std::sin(time * 0.65f + platform.x * 0.001f) * 0.32f +
                       weather.gust * std::sin(time * 0.9f + platform.x * 0.002f) * 0.42f;

    if (worldArtStyle != static_cast<int>(WorldArtStyle::AncientCivilizations) &&
        worldArtStyle != static_cast<int>(WorldArtStyle::FuturisticSciFi)) {
        Color grassDark{0.16f, 0.54f, 0.21f, 0.96f};
        Color grassLight{0.56f, 0.84f, 0.29f, 0.96f};
        if (worldArtStyle == static_cast<int>(WorldArtStyle::GothicFantasy)) {
            grassDark = {0.25f, 0.17f, 0.32f, 0.9f};
            grassLight = {0.58f, 0.34f, 0.54f, 0.9f};
        } else if (worldArtStyle == static_cast<int>(WorldArtStyle::ArcaneDreamscape)) {
            grassDark = {0.25f, 0.42f, 0.64f, 0.94f};
            grassLight = {0.56f, 0.88f, 1.f, 0.98f};
        }
        for (float offset = 6.f; offset < platform.w - 6.f; offset += 12.f) {
            const float worldX = platform.x + offset;
            if (grassIsCut(worldX, platform.y)) continue;
            const float seed = hash01(worldX * 0.017f +
                                      static_cast<float>(platform.seg + 1) * 0.031f);
            const float height = 9.f + seed * 9.f;
            const float distance = pl.x - worldX;
            const float playerInfluence = smooth01(1.f - std::fabs(distance) / 76.f);
            const float awayFromPlayer = distance >= 0.f ? -1.f : 1.f;
            const float sway = std::sin(time * 0.72f + worldX * 0.006f) * 1.1f +
                               wind * 3.f + awayFromPlayer * playerInfluence * 5.5f;
            for (int segment = 0; segment < 3; ++segment) {
                const float t0 = segment / 3.f;
                const float t1 = (segment + 1.f) / 3.f;
                const float x = sx + offset + sway * t0 * t0;
                const float y = sy - height * t1;
                const Color color = segment == 2 ? grassLight : grassDark;
                R.rect(x, y, segment == 2 ? 1.5f : 2.2f,
                       height / 3.f + 1.f, color);
            }
        }
    }

    const bool startIsland = !plats.empty() && &platform == &plats[0];
    const float platformSeed = platform.baseX * 0.013f + platform.w * 0.007f +
                               static_cast<float>(platform.seg + 1) * 17.17f;
    const float treeSeed = hash01(platformSeed);
    if (!startIsland && (platform.w < 110.f || treeSeed < 0.78f)) return;
    const float treeCenter = sx + (startIsland ? platform.w * 0.18f
                                                : platform.w * (0.25f + 0.5f * treeSeed));
    const float treeSizeSeed = hash01(platformSeed + 5.7f);
    const float treeHeight = startIsland ? 65.f : 42.f + treeSizeSeed * 30.f;
    const int treeFamily = static_cast<int>(
        hash01(platformSeed + 19.1f) * 4.f);
    const float crownY = sy - treeHeight;
    const bool birch = treeFamily == 2;
    Color trunkColor{0.39f, 0.23f, 0.11f, 1.f};
    if (worldArtStyle == static_cast<int>(WorldArtStyle::AncientCivilizations))
        trunkColor = {0.49f, 0.30f, 0.17f, 1.f};
    else if (worldArtStyle == static_cast<int>(WorldArtStyle::GothicFantasy))
        trunkColor = {0.16f, 0.10f, 0.18f, 1.f};
    else if (worldArtStyle == static_cast<int>(WorldArtStyle::FuturisticSciFi))
        trunkColor = {0.07f, 0.28f, 0.42f, 1.f};
    else if (worldArtStyle == static_cast<int>(WorldArtStyle::ArcaneDreamscape))
        trunkColor = {0.24f, 0.18f, 0.47f, 1.f};
    R.rect(treeCenter - (birch ? 1.5f : 2.f), crownY, birch ? 3.f : 4.f,
           treeHeight, birch && worldArtStyle < 2
               ? Color{0.76f, 0.72f, 0.57f, 1.f} : trunkColor);
    if (birch && worldArtStyle < 2) {
        for (float bandY = crownY + 13.f; bandY < sy; bandY += 17.f)
            R.rect(treeCenter - 1.5f, bandY, 3.f, 2.f, {0.29f, 0.24f, 0.18f, 1.f});
    }

    if (worldArtStyle == static_cast<int>(WorldArtStyle::AncientCivilizations)) {
        for (int frond = 0; frond < 5; ++frond) {
            const float direction = frond - 2.f;
            R.rect(treeCenter + direction * 3.f, crownY + 6.f + std::fabs(direction) * 3.f,
                   std::max(3.f, 12.f - std::fabs(direction) * 3.f), 3.f,
                   {0.40f, 0.48f, 0.19f, 1.f});
        }
        R.rect(treeCenter - 14.f, crownY + 14.f, 12.f, 3.f,
               {0.50f, 0.61f, 0.24f, 1.f});
        R.rect(treeCenter + 2.f, crownY + 13.f, 13.f, 3.f,
               {0.50f, 0.61f, 0.24f, 1.f});
    } else if (worldArtStyle == static_cast<int>(WorldArtStyle::GothicFantasy)) {
        for (int branch = 0; branch < 4; ++branch) {
            const float branchY = crownY + 13.f + branch * 12.f;
            const float reach = 10.f + (branch % 2) * 5.f;
            R.rect(treeCenter - reach, branchY, reach, 2.f,
                   {0.20f, 0.12f, 0.24f, 1.f});
            R.rect(treeCenter, branchY - 5.f, reach, 2.f,
                   {0.20f, 0.12f, 0.24f, 1.f});
            R.rect(treeCenter - reach, branchY - 4.f, 2.f, 6.f,
                   {0.35f, 0.16f, 0.27f, 1.f});
            R.rect(treeCenter + reach - 2.f, branchY - 6.f, 2.f, 7.f,
                   {0.35f, 0.16f, 0.27f, 1.f});
        }
    } else if (worldArtStyle == static_cast<int>(WorldArtStyle::FuturisticSciFi)) {
        R.rect(treeCenter - 6.f, crownY + 4.f, 12.f, 4.f,
               {0.08f, 0.48f, 0.63f, 1.f});
        R.rect(treeCenter - 10.f, crownY + 18.f, 20.f, 4.f,
               {0.06f, 0.39f, 0.58f, 1.f});
        R.rect(treeCenter - 13.f, crownY + 33.f, 26.f, 4.f,
               {0.04f, 0.30f, 0.47f, 1.f});
        for (float branchY = crownY + 5.f; branchY < sy - 5.f; branchY += 10.f)
            R.rect(treeCenter - 1.f, branchY, 2.f, 4.f,
                   {0.24f, 0.94f, 1.f, 1.f});
    } else if (worldArtStyle == static_cast<int>(WorldArtStyle::ArcaneDreamscape)) {
        R.rect(treeCenter - 16.f, crownY + 8.f, 32.f, 12.f,
               {0.27f, 0.22f, 0.62f, 1.f});
        R.rect(treeCenter - 11.f, crownY - 1.f, 22.f, 12.f,
               {0.43f, 0.30f, 0.78f, 1.f});
        R.rect(treeCenter - 7.f, crownY - 10.f, 14.f, 12.f,
               {0.63f, 0.52f, 0.92f, 1.f});
        R.rect(treeCenter - 2.f, crownY - 17.f, 4.f, 8.f,
               {0.62f, 0.96f, 1.f, 1.f});
    } else if (worldArtStyle == static_cast<int>(WorldArtStyle::StylizedNature)) {
        R.rect(treeCenter - 20.f, crownY + 2.f, 40.f, 15.f,
               {0.08f, 0.38f, 0.25f, 1.f});
        R.rect(treeCenter - 25.f, crownY - 3.f, 18.f, 13.f,
               {0.14f, 0.55f, 0.28f, 1.f});
        R.rect(treeCenter + 7.f, crownY - 3.f, 18.f, 13.f,
               {0.14f, 0.55f, 0.28f, 1.f});
        R.rect(treeCenter - 15.f, crownY - 12.f, 30.f, 14.f,
               {0.27f, 0.70f, 0.31f, 1.f});
        R.rect(treeCenter - 8.f, crownY - 20.f, 16.f, 11.f,
               {0.48f, 0.83f, 0.35f, 1.f});
        R.rect(treeCenter - 20.f, crownY + 13.f, 3.f, 3.f,
               {1.f, 0.72f, 0.35f, 1.f});
        R.rect(treeCenter + 15.f, crownY + 11.f, 3.f, 3.f,
               {0.88f, 0.42f, 0.54f, 1.f});
    } else if (treeFamily == 1) {
        const Color pineDark{0.08f, 0.34f, 0.18f, 1.f};
        const Color pineLight{0.16f, 0.49f, 0.23f, 1.f};
        R.rect(treeCenter - 13.f, crownY + 6.f, 26.f, 10.f, pineDark);
        R.rect(treeCenter - 10.f, crownY - 1.f, 20.f, 10.f, pineLight);
        R.rect(treeCenter - 7.f, crownY - 8.f, 14.f, 10.f, pineDark);
        R.rect(treeCenter - 4.f, crownY - 15.f, 8.f, 10.f, pineLight);
    } else if (birch) {
        R.rect(treeCenter - 11.f, crownY + 1.f, 22.f, 10.f, {0.28f, 0.55f, 0.22f, 1.f});
        R.rect(treeCenter - 8.f, crownY - 7.f, 16.f, 11.f, {0.43f, 0.69f, 0.28f, 1.f});
        R.rect(treeCenter - 5.f, crownY - 14.f, 10.f, 9.f, {0.58f, 0.77f, 0.34f, 1.f});
    } else if (treeFamily == 3) {
        R.rect(treeCenter - 14.f, crownY + 1.f, 28.f, 13.f, {0.71f, 0.29f, 0.09f, 1.f});
        R.rect(treeCenter - 18.f, crownY - 2.f, 12.f, 10.f, {0.84f, 0.43f, 0.09f, 1.f});
        R.rect(treeCenter + 6.f, crownY - 2.f, 12.f, 10.f, {0.84f, 0.43f, 0.09f, 1.f});
        R.rect(treeCenter - 10.f, crownY - 8.f, 20.f, 11.f, {0.91f, 0.57f, 0.12f, 1.f});
        R.rect(treeCenter - 6.f, crownY - 15.f, 12.f, 9.f, {0.71f, 0.29f, 0.09f, 1.f});
    } else {
        R.rect(treeCenter - 14.f, crownY + 1.f, 28.f, 13.f, {0.11f, 0.43f, 0.19f, 1.f});
        R.rect(treeCenter - 19.f, crownY - 1.f, 13.f, 10.f, {0.16f, 0.51f, 0.21f, 1.f});
        R.rect(treeCenter + 6.f, crownY - 1.f, 13.f, 10.f, {0.16f, 0.51f, 0.21f, 1.f});
        R.rect(treeCenter - 10.f, crownY - 8.f, 20.f, 12.f, {0.23f, 0.62f, 0.24f, 1.f});
        R.rect(treeCenter - 6.f, crownY - 15.f, 12.f, 10.f, {0.11f, 0.43f, 0.19f, 1.f});
    }
}

void Game::Impl::drawAmbientWildlife(Renderer& R, float daylight) const {
    const float birdsAlpha = std::clamp((daylight - 0.18f) / 0.65f, 0.f, 1.f);
    const BackgroundTheme& theme = backgroundThemeForStyle(worldArtStyle);
    if (worldArtStyle == static_cast<int>(WorldArtStyle::AncientCivilizations)) {
        for (int i = 0; i < 16; ++i) {
            const float seed = hash01(i * 8.31f + 4.f);
            const float x = std::fmod(seed * W + time * (8.f + seed * 12.f), W);
            const float y = H * (0.32f + seed * 0.48f) +
                            std::sin(time * 0.6f + i) * 8.f;
            R.rect(x, y, 9.f + seed * 11.f, 2.f,
                   {0.92f, 0.67f, 0.39f, 0.17f});
        }
        return;
    }
    if (worldArtStyle == static_cast<int>(WorldArtStyle::GothicFantasy)) {
        for (int flock = 0; flock < 4; ++flock) {
            const float x = std::fmod(time * (28.f + flock * 6.f) +
                                      flock * W * 0.31f, W + 50.f) - 25.f;
            const float y = H * (0.22f + flock * 0.11f) +
                            std::sin(time * 1.4f + flock) * 11.f;
            const float flap = std::sin(time * 9.f + flock) * 2.f;
            const Color bat{0.12f, 0.055f, 0.16f, birdsAlpha * 0.9f};
            R.rect(x - 7.f, y + flap, 7.f, 2.f, bat);
            R.rect(x + 1.f, y - flap, 7.f, 2.f, bat);
            R.rect(x - 1.f, y, 3.f, 4.f, bat);
        }
        return;
    }
    if (worldArtStyle == static_cast<int>(WorldArtStyle::FuturisticSciFi)) {
        for (int drone = 0; drone < 3; ++drone) {
            const float x = std::fmod(time * (45.f + drone * 13.f) +
                                      drone * W * 0.42f, W + 90.f) - 45.f;
            const float y = H * (0.19f + drone * 0.17f) +
                            std::sin(time * 1.2f + drone) * 9.f;
            R.rect(x - 9.f, y - 2.f, 18.f, 4.f,
                   {0.04f, 0.18f, 0.29f, 0.9f});
            R.rect(x - 5.f, y - 4.f, 10.f, 2.f, theme.accent);
            R.rect(x - 13.f, y, 4.f, 2.f, theme.accent);
            R.rect(x + 9.f, y, 4.f, 2.f, theme.accent);
        }
        return;
    }
    if (worldArtStyle == static_cast<int>(WorldArtStyle::ArcaneDreamscape)) {
        for (int wisp = 0; wisp < 12; ++wisp) {
            const float seed = hash01(wisp * 7.1f + 2.4f);
            const float x = std::fmod(seed * W + std::sin(time * 0.7f + wisp) * 30.f, W);
            const float y = H * seed + std::sin(time * 1.4f + wisp) * 8.f;
            const float pulse = 0.55f + 0.45f * std::sin(time * 2.f + wisp);
            R.rect(x - 5.f, y - 5.f, 10.f, 10.f,
                   {theme.accent.r, theme.accent.g, theme.accent.b, pulse * 0.15f});
            R.rect(x - 1.5f, y - 1.5f, 3.f, 3.f,
                   {0.72f, 1.f, 1.f, pulse * 0.9f});
        }
        return;
    }
    for (int flock = 0; flock < 3; ++flock) {
        const float x = std::fmod(time * (34.f + flock * 7.f) + flock * W * 0.39f,
                                  W + 90.f) - 45.f;
        const float y = H * (0.14f + flock * 0.075f) +
                        std::sin(time * 1.8f + flock * 2.3f) * 13.f;
        const float wing = std::sin(time * 10.f + flock) * 2.f;
        const Color bird = worldArtStyle == static_cast<int>(WorldArtStyle::StylizedNature)
            ? Color{0.06f, 0.19f, 0.13f, birdsAlpha * 0.85f}
            : Color{0.09f, 0.14f, 0.19f, birdsAlpha * 0.8f};
        for (int i = 0; i < 3; ++i) {
            const float birdX = x + i * 7.f;
            R.rect(birdX, y + wing, 4.f, 1.5f, bird);
            R.rect(birdX + 4.f, y - wing, 4.f, 1.5f, bird);
        }
    }

}

void Game::Impl::drawEnvironmentAtmosphere(Renderer& R, float daylight) const {
    const WeatherState weather = currentWeather();
    const BackgroundTheme& theme = backgroundThemeForStyle(worldArtStyle);
    const bool leafWorld = worldArtStyle == static_cast<int>(WorldArtStyle::FantasyAdventure) ||
                           worldArtStyle == static_cast<int>(WorldArtStyle::StylizedNature);
    if (leafWorld) {
        for (const FoliageParticle& leaf : foliageParticles) {
            const float x = leaf.x - camX;
            const float y = SY(leaf.y);
            if (x < -12.f || x > W + 12.f || y < -12.f || y > H + 12.f) continue;
            const float alpha = std::clamp(1.f - leaf.age / leaf.lifetime, 0.f, 1.f);
            const float flutter = std::sin(time * 7.f + leaf.x) * 1.5f;
            R.rect(x - leaf.size * 0.5f + flutter, y - leaf.size * 0.25f,
                   leaf.size, leaf.size * 0.55f,
                   {leaf.color.r, leaf.color.g, leaf.color.b, alpha});
        }
    }

    const float leafActivity = leafWorld ? daylight * (0.55f + weather.gust * 0.45f) : 0.f;
    if (leafActivity > 0.f) {
        for (int i = 0; i < 14; ++i) {
            const float seed = hash01(static_cast<float>(i) * 7.31f + 19.7f);
            const float fall = std::fmod(seed * H + time * (17.f + seed * 11.f), H);
            const float drift = std::sin(time * 1.1f + seed * 23.f) * 24.f +
                                weather.gust * 24.f * std::sin(time * 2.f + seed * 9.f);
            const float x = std::fmod(seed * W + drift + W, W);
            const float size = 3.f + seed * 3.f;
            const Color leaf = seed > 0.66f
                ? Color{0.84f, 0.57f, 0.2f, leafActivity * 0.8f}
                : Color{0.28f, 0.65f, 0.22f, leafActivity * 0.75f};
            R.rect(x, fall, size, size * 0.52f, leaf);
        }
    }

    const float night = 1.f - daylight;
    if (night >= 0.08f) {
        for (const Platform& platform : plats) {
            if (platform.t != P_NORMAL || !platform.solid) continue;
            const float sx = platform.x - camX;
            const float sy = SY(platform.y);
            if (sx > W + 20.f || sx + platform.w < -20.f ||
                sy < -35.f || sy > H + 20.f) continue;
            const float seed = hash01(platform.x * 0.021f + platform.y * 0.009f);
            if (seed < 0.58f) continue;
            const float x = sx + platform.w * (0.2f + 0.6f * seed);
            const float y = sy - 18.f + std::sin(time * 1.7f + seed * 23.f) * 10.f;
            const float pulse = 0.3f + 0.7f *
                (0.5f + 0.5f * std::sin(time * 2.4f + seed * 31.f));
            R.rect(x - 5.f, y - 5.f, 10.f, 10.f,
                   {theme.accent.r, theme.accent.g, theme.accent.b, night * pulse * 0.08f});
            R.rect(x - 1.5f, y - 1.5f, 3.f, 3.f,
                   {theme.accent.r, theme.accent.g, theme.accent.b, night * pulse * 0.92f});
        }
    }

    const int particleCount = static_cast<int>((weather.rain + weather.snow) * 100.f);
    const float wind = std::sin(time * 0.8f) * 35.f + weather.gust * 80.f;
    for (int i = 0; i < particleCount; ++i) {
        const float seed = hash01(static_cast<float>(i) * 13.7f + level * 4.f);
        const float speed = weather.snow > 0.f ? 95.f : 480.f;
        float x = std::fmod(seed * W + time * wind, W);
        if (x < 0.f) x += W;
        const float y = std::fmod(hash01(seed * 91.f + 3.f) * H + time * speed, H);
        if (weather.snow > 0.f)
            R.rect(x, y, 3.f, 3.f, {0.88f, 0.95f, 1.f, weather.snow * 0.8f});
        else
            R.rect(x, y, 2.f, 13.f,
                   {theme.accent.r, theme.accent.g, theme.accent.b, weather.rain * 0.42f});
    }

    const float fog = 0.045f + weather.rain * 0.045f + weather.snow * 0.025f +
                      weather.gust * 0.025f;
    for (int layer = 0; layer < 3; ++layer) {
        const float y = H - 92.f + layer * 24.f +
                        std::sin(time * (0.35f + layer * 0.08f) + layer) * 9.f;
        const float alpha = fog * (0.55f + layer * 0.25f);
        const Color mist{theme.cloud.r, theme.cloud.g, theme.cloud.b, alpha};
        R.quad(-20.f, y, W + 40.f, 110.f,
               {mist.r, mist.g, mist.b, 0.f}, mist);
    }
}

void Game::Impl::drawCelestialBody(Renderer& R, float cx, float cy, const CelestialBody& body,
                           Color surface, Color ringColor) const {
    const float radius = body.radius;
    auto glow = [&](float rx, float ry, float strength) {
        for (int dy = -static_cast<int>(ry); dy <= static_cast<int>(ry); dy += 4) {
            float t = static_cast<float>(dy) / ry;
            float halfWidth = rx * std::sqrt(std::max(0.f, 1.f - t * t));
            R.rect(cx - halfWidth, cy + dy, halfWidth * 2.f, 4.f,
                   {ringColor.r, ringColor.g, ringColor.b, strength * (1.f - t * t)});
        }
    };
    glow(radius * 2.8f, radius * 1.8f, 0.025f);
    glow(radius * 2.1f, radius * 1.4f, 0.025f);

    if (body.ringed) {
        const int outerY = static_cast<int>(radius * 0.78f);
        const float outerX = radius * 2.4f;
        const float innerX = radius * 1.38f;
        const float innerY = radius * 0.38f;
        for (int dy = -outerY; dy <= outerY; dy += 2) {
            float t = static_cast<float>(dy) / outerY;
            float outer = outerX * std::sqrt(std::max(0.f, 1.f - t * t));
            float inner = std::fabs(dy) < innerY
                ? innerX * std::sqrt(std::max(0.f, 1.f - (dy * dy) / (innerY * innerY)))
                : 0.f;
            Color ring = ringColor;
            ring.a *= 1.f - std::fabs(t);
            R.rect(cx - outer, cy + dy, outer - inner, 2.f, ring);
            R.rect(cx + inner, cy + dy, outer - inner, 2.f, ring);
        }
    }

    for (int dy = -static_cast<int>(radius); dy <= static_cast<int>(radius); dy += 2) {
        float t = static_cast<float>(dy) / radius;
        float halfWidth = radius * std::sqrt(std::max(0.f, 1.f - t * t));
        float shade = 0.84f + 0.12f * (1.f - std::fabs(t));
        R.rect(cx - halfWidth, cy + dy, halfWidth * 2.f, 2.f,
               {surface.r * shade, surface.g * shade, surface.b * shade, surface.a});
    }

    auto crater = [&](float x, float y, float r) {
        for (int dy = -static_cast<int>(r); dy <= static_cast<int>(r); dy += 2) {
            float t = static_cast<float>(dy) / r;
            float halfWidth = r * std::sqrt(std::max(0.f, 1.f - t * t));
            R.rect(x - halfWidth, y + dy, halfWidth * 2.f, 2.f,
                   {0.2f, 0.25f, 0.4f, 0.2f});
        }
    };
    crater(cx - radius * 0.36f, cy - radius * 0.26f, radius * 0.16f);
    crater(cx + radius * 0.39f, cy + radius * 0.2f, radius * 0.1f);
}

void Game::Impl::drawBackgroundClouds(Renderer& R, const BackgroundTheme& theme) const {
    const Color cloudColor = theme.cloud;
    const Color glow{theme.accent.r, theme.accent.g, theme.accent.b, 0.06f};
    const Color highlight{theme.star.r, theme.star.g, theme.star.b, 0.24f};
    for (const Cloud& cloud : clouds) {
        float x = cloud.x - camX * BACKGROUND_PARALLAX_X;
        float y = H - (cloud.y - camY * BACKGROUND_PARALLAX_Y) - cloud.h * 0.5f;
        if (x > W + cloud.w || x + cloud.w < 0 || y > H + cloud.h || y + cloud.h < 0) continue;

        if (worldArtStyle == static_cast<int>(WorldArtStyle::AncientCivilizations)) {
            R.rect(x + cloud.w * 0.08f, y + cloud.h * 0.50f,
                   cloud.w * 0.84f, cloud.h * 0.34f, glow);
            R.rect(x + cloud.w * 0.02f, y + cloud.h * 0.62f,
                   cloud.w * 0.96f, cloud.h * 0.19f, cloudColor);
            R.rect(x + cloud.w * 0.18f, y + cloud.h * 0.56f,
                   cloud.w * 0.36f, cloud.h * 0.07f, highlight);
            continue;
        }
        if (worldArtStyle == static_cast<int>(WorldArtStyle::StylizedNature)) {
            R.rect(x + cloud.w * 0.08f, y + cloud.h * 0.35f,
                   cloud.w * 0.84f, cloud.h * 0.52f, glow);
            R.rect(x + cloud.w * 0.06f, y + cloud.h * 0.47f,
                   cloud.w * 0.88f, cloud.h * 0.40f, cloudColor);
            R.rect(x + cloud.w * 0.17f, y + cloud.h * 0.25f,
                   cloud.w * 0.24f, cloud.h * 0.53f, cloudColor);
            R.rect(x + cloud.w * 0.40f, y + cloud.h * 0.12f,
                   cloud.w * 0.28f, cloud.h * 0.65f, cloudColor);
            R.rect(x + cloud.w * 0.67f, y + cloud.h * 0.32f,
                   cloud.w * 0.18f, cloud.h * 0.47f, cloudColor);
            R.rect(x + cloud.w * 0.20f, y + cloud.h * 0.34f,
                   cloud.w * 0.15f, cloud.h * 0.06f, highlight);
            continue;
        }
        if (worldArtStyle == static_cast<int>(WorldArtStyle::GothicFantasy)) {
            R.rect(x + cloud.w * 0.04f, y + cloud.h * 0.28f,
                   cloud.w * 0.92f, cloud.h * 0.55f, glow);
            R.rect(x + cloud.w * 0.08f, y + cloud.h * 0.43f,
                   cloud.w * 0.84f, cloud.h * 0.43f, cloudColor);
            R.rect(x + cloud.w * 0.23f, y + cloud.h * 0.16f,
                   cloud.w * 0.16f, cloud.h * 0.64f, cloudColor);
            R.rect(x + cloud.w * 0.61f, y + cloud.h * 0.23f,
                   cloud.w * 0.13f, cloud.h * 0.57f, cloudColor);
            R.rect(x + cloud.w * 0.28f, y + cloud.h * 0.48f,
                   cloud.w * 0.1f, cloud.h * 0.06f, highlight);
            continue;
        }
        if (worldArtStyle == static_cast<int>(WorldArtStyle::FuturisticSciFi)) {
            R.rect(x + cloud.w * 0.06f, y + cloud.h * 0.43f,
                   cloud.w * 0.88f, cloud.h * 0.34f, glow);
            R.rect(x + cloud.w * 0.13f, y + cloud.h * 0.50f,
                   cloud.w * 0.74f, cloud.h * 0.17f, cloudColor);
            R.rect(x + cloud.w * 0.25f, y + cloud.h * 0.40f,
                   cloud.w * 0.50f, cloud.h * 0.04f, highlight);
            for (float light = 0.24f; light < 0.78f; light += 0.18f)
                R.rect(x + cloud.w * light, y + cloud.h * 0.56f,
                       cloud.w * 0.035f, cloud.h * 0.035f, theme.accent);
            continue;
        }
        if (worldArtStyle == static_cast<int>(WorldArtStyle::ArcaneDreamscape)) {
            R.rect(x + cloud.w * 0.08f, y + cloud.h * 0.42f,
                   cloud.w * 0.84f, cloud.h * 0.38f, glow);
            R.rect(x + cloud.w * 0.17f, y + cloud.h * 0.48f,
                   cloud.w * 0.66f, cloud.h * 0.21f, cloudColor);
            R.rect(x + cloud.w * 0.26f, y + cloud.h * 0.30f,
                   cloud.w * 0.17f, cloud.h * 0.43f, cloudColor);
            R.rect(x + cloud.w * 0.62f, y + cloud.h * 0.25f,
                   cloud.w * 0.13f, cloud.h * 0.43f, cloudColor);
            for (float rune = 0.30f; rune < 0.75f; rune += 0.22f)
                R.rect(x + cloud.w * rune, y + cloud.h * 0.54f,
                       cloud.w * 0.025f, cloud.h * 0.025f, highlight);
            continue;
        }

        float crownX = 0.30f + cloud.shape * 0.10f;
        float crownW = 0.30f + cloud.shape * 0.08f;
        R.rect(x + cloud.w * 0.10f, y + cloud.h * 0.24f, cloud.w * 0.80f, cloud.h * 0.62f, glow);
        R.rect(x + cloud.w * 0.08f, y + cloud.h * 0.48f, cloud.w * 0.84f, cloud.h * 0.42f, cloudColor);
        R.rect(x + cloud.w * 0.12f, y + cloud.h * 0.30f, cloud.w * 0.25f, cloud.h * 0.48f, cloudColor);
        R.rect(x + cloud.w * crownX, y + cloud.h * 0.10f, cloud.w * crownW, cloud.h * 0.72f, cloudColor);
        R.rect(x + cloud.w * 0.66f, y + cloud.h * 0.34f, cloud.w * 0.23f, cloud.h * 0.42f, cloudColor);
        R.rect(x + cloud.w * 0.16f, y + cloud.h * 0.31f, cloud.w * 0.16f, cloud.h * 0.08f, highlight);
        R.rect(x + cloud.w * (crownX + 0.06f), y + cloud.h * 0.13f, cloud.w * crownW * 0.62f, cloud.h * 0.08f, highlight);
        R.rect(x + cloud.w * 0.70f, y + cloud.h * 0.35f, cloud.w * 0.12f, cloud.h * 0.07f, highlight);
    }
}

void Game::Impl::drawDistantMountains(Renderer& R, const BackgroundTheme& theme) const {
    constexpr float stripWidth = 4.f;
    for (int layer = 0; layer < 2; layer++) {
        const float baseY = (layer == 0 ? H * 0.88f : H * 0.94f) +
                            camY * BACKGROUND_PARALLAX_Y;
        const float height = layer == 0 ? 115.f : 72.f;
        const Color color = layer == 0 ? theme.farMountain : theme.nearMountain;
        for (float x = 0; x < W; x += stripWidth) {
            float worldX = x + camX * BACKGROUND_PARALLAX_X;
            float t = worldX / backdropWidth;
            float ridge = 0.5f;
            switch (worldArtStyle) {
                case 1: {
                    const float step = std::fmod(t * 3.f + layer * 0.31f, 1.f);
                    ridge = 0.3f + 0.7f * (1.f - std::fabs(step - 0.5f) * 2.f);
                } break;
                case 2:
                    ridge = 0.48f
                        + 0.24f * std::sin(t * 2.f * PI_F * 2.f + layer * 1.3f)
                        + 0.19f * std::sin(t * 2.f * PI_F * 5.f + layer * 2.1f)
                        + 0.12f * std::sin(t * 2.f * PI_F * 11.f);
                    break;
                case 3: {
                    const float peak = std::fabs(std::sin(t * 2.f * PI_F * 3.f + layer));
                    ridge = 0.22f + 0.78f * (1.f - peak * peak);
                    ridge += 0.07f * std::sin(t * 2.f * PI_F * 13.f);
                } break;
                case 4: {
                    const int building = static_cast<int>(std::floor(worldX / 52.f));
                    ridge = 0.25f + 0.75f * hash01(building * 4.7f + layer * 13.f);
                } break;
                case 5:
                    ridge = 0.42f
                        + 0.30f * std::sin(t * 2.f * PI_F * 3.f + layer * 0.8f)
                        + 0.22f * std::sin(t * 2.f * PI_F * 7.f + layer * 1.7f)
                        + 0.13f * std::sin(t * 2.f * PI_F * 15.f);
                    break;
                default:
                    ridge = 0.5f
                        + 0.25f * std::sin(t * 2.f * PI_F * 2.f + layer * 1.3f)
                        + 0.16f * std::sin(t * 2.f * PI_F * 5.f + layer * 2.1f)
                        + 0.09f * std::sin(t * 2.f * PI_F * 11.f);
                    break;
            }
            ridge = std::clamp(ridge, 0.08f, 1.f);
            float top = baseY - height * ridge;
            R.rect(x, top, stripWidth + 1.f, H - top, color);
            if (worldArtStyle == 4) {
                const float localX = std::fmod(worldX + 52.f, 52.f);
                if (localX > 12.f && localX < 44.f &&
                    std::fmod(top + x, 22.f) < 5.f)
                    R.rect(x, top + 11.f, stripWidth + 1.f, 3.f,
                           {theme.accent.r, theme.accent.g, theme.accent.b, 0.45f});
            } else if (worldArtStyle == 3 && ridge > 0.79f &&
                       std::fmod(worldX + layer * 23.f, 67.f) < stripWidth) {
                R.rect(x, top - 18.f, stripWidth + 1.f, 20.f, color);
                R.rect(x - 4.f, top - 19.f, 10.f, 3.f, color);
            } else if (worldArtStyle == 1 &&
                       std::fmod(worldX + layer * 17.f, 86.f) < stripWidth) {
                R.rect(x - 12.f, top + 8.f, 27.f, 4.f, color);
            }
        }
    }
}

void Game::Impl::drawPowerup(Renderer& R, const Platform& p) const {
    if (p.power == POWER_NONE || !p.solid) return;
    float cx = p.x + p.w * 0.5f - camX;
    float cy = SY(p.y + 55.f);
    if (cx < -24 || cx > W + 24 || cy < -24 || cy > H + 24) return;
    float s = 8.f + 1.5f * std::sin(time * 5.f + p.x);
    Color color, shine{1.f, 1.f, 1.f, 0.9f};
    switch (p.power) {
        case POWER_SHIELD: color = {0.25f, 0.85f, 1.f, 1}; break;
        case POWER_SPEED: color = {1.f, 0.52f, 0.12f, 1}; break;
        case POWER_PARACHUTE: color = {0.25f, 1.f, 0.55f, 1}; break;
        case POWER_HEALTH: color = {1.f, 0.2f, 0.32f, 1.f}; break;
        default: color = {0.78f, 0.38f, 1.f, 1}; break;
    }
    if (p.power == POWER_HEALTH) {
        R.rect(cx - s, cy - s * 0.48f, s * 0.9f, s * 0.62f, color);
        R.rect(cx + s * 0.1f, cy - s * 0.48f, s * 0.9f, s * 0.62f, color);
        R.rect(cx - s, cy - s * 0.05f, s * 2.f, s * 0.7f, color);
        R.rect(cx - s * 0.72f, cy + s * 0.48f, s * 1.44f, s * 0.38f, color);
        R.rect(cx - s * 0.38f, cy + s * 0.82f, s * 0.76f, s * 0.3f, color);
        R.rect(cx - s * 0.62f, cy - s * 0.42f, s * 0.32f, s * 0.22f, shine);
        return;
    } else {
        R.rect(cx - s, cy - s, s * 2, s * 2, color);
    }
    if (p.power == POWER_SPEED) {
        R.rect(cx - s * 0.55f, cy - 3, s * 1.1f, 2, shine);
        R.rect(cx - s * 0.35f, cy + 2, s * 0.9f, 2, shine);
    } else if (p.power == POWER_JUMP) {
        R.rect(cx - 2, cy - s * 0.55f, 4, s * 1.1f, shine);
        R.rect(cx - s * 0.45f, cy - s * 0.5f, 3, 3, shine);
        R.rect(cx + s * 0.2f, cy - s * 0.5f, 3, 3, shine);
    } else if (p.power == POWER_PARACHUTE) {
        R.rect(cx - s * 0.55f, cy - s * 0.55f, s * 1.1f, 3, shine);
        R.rect(cx - s * 0.85f, cy - s * 0.2f, s * 1.7f, 3, shine);
        R.rect(cx - 1.5f, cy - s * 0.2f, 3, s * 0.9f, shine);
    } else {
        R.rect(cx - 1.5f, cy - s * 0.55f, 3, s * 1.1f, shine);
        R.rect(cx - s * 0.55f, cy - 1.5f, s * 1.1f, 3, shine);
    }
}

void Game::Impl::drawTreasureChest(Renderer& R, const Platform& p) const {
    if (!p.hasChest || !p.solid) return;
    const float cx = p.x + p.chestOffset - camX;
    const float baseY = SY(p.y);
    if (cx < -32.f || cx > W + 32.f || baseY < -48.f || baseY > H + 32.f)
        return;

    const float bob = p.chestOpened ? 0.f : std::sin(time * 2.4f + p.baseX) * 1.2f;
    const float y = baseY - bob;
    if (p.chestOpenTimer > 0.f) {
        const float glow = std::clamp(p.chestOpenTimer / 0.55f, 0.f, 1.f);
        R.rect(cx - 22.f, y - 43.f, 44.f, 40.f,
               {1.f, 0.66f, 0.12f, 0.24f * glow});
        R.rect(cx - 3.f, y - 42.f, 6.f, 6.f, {1.f, 0.95f, 0.58f, glow});
        R.rect(cx + 15.f, y - 32.f, 4.f, 4.f, {1.f, 0.95f, 0.58f, glow});
        R.rect(cx - 19.f, y - 29.f, 4.f, 4.f, {1.f, 0.95f, 0.58f, glow});
    }

    const Color wood{0.34f, 0.16f, 0.055f, 1.f};
    const Color woodLight{0.56f, 0.29f, 0.075f, 1.f};
    const Color gold{1.f, 0.68f, 0.12f, 1.f};
    const Color goldLight{1.f, 0.9f, 0.42f, 1.f};
    R.rect(cx - 15.f, y - 19.f, 30.f, 19.f, wood);
    R.rect(cx - 12.f, y - 17.f, 24.f, 14.f, woodLight);
    R.rect(cx - 15.f, y - 5.f, 30.f, 4.f, gold);
    if (p.chestOpened) {
        R.rect(cx - 11.f, y - 16.f, 22.f, 9.f, {0.08f, 0.045f, 0.02f, 1.f});
        R.rect(cx - 15.f, y - 33.f, 30.f, 6.f, gold);
        R.rect(cx - 12.f, y - 31.f, 24.f, 3.f, woodLight);
        R.rect(cx - 14.f, y - 28.f, 28.f, 2.f, goldLight);
    } else {
        R.rect(cx - 16.f, y - 25.f, 32.f, 7.f, gold);
        R.rect(cx - 13.f, y - 23.f, 26.f, 3.f, woodLight);
        R.rect(cx - 2.f, y - 17.f, 4.f, 8.f, goldLight);
        R.rect(cx - 1.f, y - 14.f, 2.f, 3.f, wood);
    }
}

void Game::Impl::drawFallingObjects(Renderer& R) const {
    for (const FallingObject& object : fallingObjects) {
        const float cx = object.x - camX;
        const float cy = SY(object.y);
        if (cx < -40.f || cx > W + 40.f || cy < -50.f || cy > H + 50.f) continue;

        if (object.type == FallingObjectType::POWERUP) {
            for (int trail = 2; trail >= 0; trail--) {
                const float alpha = 0.12f + (2 - trail) * 0.08f;
                const float offset = object.size * (0.55f + trail * 0.45f);
                R.rect(cx - 2.f, cy + offset, 4.f, 7.f,
                       {0.6f, 0.8f, 1.f, alpha});
            }
            Platform icon;
            icon.x = object.x - 60.f;
            icon.w = 120.f;
            icon.y = object.y - 55.f;
            icon.power = object.power;
            drawPowerup(R, icon);
            continue;
        }

        const float blink = 0.55f + 0.45f * std::sin(worldTime * 18.f + object.spin);
        R.rect(cx - 13.f, cy - 12.f, 26.f, 26.f, {1.f, 0.18f, 0.025f, 0.16f * blink});
        R.quad(cx - 9.f, cy - 9.f, 18.f, 18.f,
               {0.22f, 0.025f, 0.035f, 1.f}, {0.78f, 0.055f, 0.035f, 1.f});
        R.rect(cx - 5.f, cy - 6.f, 4.f, 3.f, {1.f, 0.45f, 0.25f, 0.9f});
        R.rect(cx + 2.f, cy + 6.f, 7.f, 3.f, {0.3f, 0.3f, 0.34f, 1.f});
        R.rect(cx + 6.f, cy + 8.f, 3.f, 6.f, {1.f, 0.75f, 0.18f, blink});
        if (object.landed && object.fuse < 0.45f && blink > 0.65f)
            R.rect(cx - 16.f, cy - 16.f, 32.f, 2.f, {1.f, 0.75f, 0.15f, blink});
    }

    for (const BlastEffect& blast : blastEffects) {
        const float progress = 1.f - std::clamp(blast.lifetime / 0.38f, 0.f, 1.f);
        const float radius = blast.radius * progress;
        const float cx = blast.x - camX;
        const float cy = SY(blast.y);
        const float alpha = 1.f - progress;
        if (cx < -radius - 20.f || cx > W + radius + 20.f ||
            cy < -radius - 20.f || cy > H + radius + 20.f) continue;
        R.rect(cx - radius, cy - 3.f, radius * 2.f, 6.f,
               {1.f, 0.32f, 0.035f, 0.42f * alpha});
        R.rect(cx - 3.f, cy - radius, 6.f, radius * 2.f,
               {1.f, 0.72f, 0.12f, 0.42f * alpha});
        for (int ray = 0; ray < 12; ray++) {
            const float angle = ray * (2.f * PI_F / 12.f);
            const float x = cx + std::cos(angle) * radius * 0.78f;
            const float y = cy - std::sin(angle) * radius * 0.78f;
            R.rect(x - 3.f, y - 3.f, 6.f, 6.f,
                   {1.f, ray % 2 ? 0.3f : 0.72f, 0.06f, alpha});
        }
    }
}

void Game::Impl::drawPlatformBuilding(Renderer& R, const Platform& p, float sx, float sy,
                              float alpha) const {
    if (!p.hasBuilding || p.t != P_NORMAL || p.fixed || !p.solid ||
        p.setpieceSlot > 0)
        return;

    const float seed = hash01(p.baseX * 0.013f +
                              static_cast<float>(p.seg + 1) * 11.31f);

    const BackgroundTheme& theme = backgroundThemeForStyle(worldArtStyle);
    const float width = 34.f + hash01(seed * 71.f + 3.f) * 24.f;
    const float height = 48.f + hash01(seed * 43.f + 9.f) * 22.f;
    const bool rightSide = hash01(seed * 29.f + 2.f) > 0.5f;
    const float x = sx + (rightSide ? p.w - width - 8.f : 8.f);
    const float y = sy - height;
    Color wall = mixColor(theme.nearMountain, theme.accent, 0.18f);
    Color trim = theme.accent;
    Color window = theme.moon;
    wall.a = alpha;
    trim.a = alpha;
    window.a *= alpha;

    R.rect(x - 3.f, sy - 4.f, width + 6.f, 4.f,
           {wall.r * 0.62f, wall.g * 0.62f, wall.b * 0.62f, alpha});
    R.rect(x, y, width, height, wall);
    R.rect(x + 3.f, y + 3.f, 3.f, height - 3.f,
           {wall.r * 0.62f, wall.g * 0.62f, wall.b * 0.62f, alpha});

    switch (worldArtStyle) {
        case 0:
            R.rect(x - 4.f, y, width + 8.f, 5.f, trim);
            R.rect(x + width * 0.25f, y - 5.f, width * 0.5f, 5.f, trim);
            R.rect(x + width * 0.38f, y - 9.f, width * 0.24f, 4.f, trim);
            break;
        case 1:
            R.rect(x - 4.f, y, width + 8.f, 6.f, trim);
            R.rect(x + width * 0.16f, y - 5.f, width * 0.68f, 5.f, wall);
            R.rect(x + width * 0.29f, y - 9.f, width * 0.42f, 4.f, trim);
            for (float band = y + 10.f; band < y + height; band += 15.f)
                R.rect(x - 2.f, band, width + 4.f, 2.f, trim);
            break;
        case 2:
            R.rect(x - 5.f, y + 1.f, width + 10.f, 5.f,
                   {0.26f, 0.48f, 0.25f, alpha});
            R.rect(x + 4.f, y + 8.f, 2.f, height - 10.f,
                   {0.42f, 0.29f, 0.15f, alpha});
            R.rect(x + width - 6.f, y + 8.f, 2.f, height - 10.f,
                   {0.42f, 0.29f, 0.15f, alpha});
            R.rect(x - 8.f, y - 2.f, width + 16.f, 4.f,
                   {0.23f, 0.55f, 0.26f, alpha});
            break;
        case 3:
            R.rect(x - 3.f, y, width + 6.f, 4.f, trim);
            R.rect(x + width * 0.36f, y - 10.f, width * 0.28f, 10.f, wall);
            R.rect(x + width * 0.43f, y - 16.f, width * 0.14f, 6.f, trim);
            R.rect(x + width * 0.47f, y - 22.f, width * 0.06f, 6.f, wall);
            break;
        case 4:
            R.rect(x - 3.f, y, width + 6.f, 5.f, trim);
            for (float floor = y + 13.f; floor < y + height; floor += 18.f) {
                R.rect(x + 3.f, floor, width - 6.f, 2.f, trim);
                R.rect(x + width * 0.5f - 2.f, floor + 3.f, 4.f, 5.f, window);
            }
            R.rect(x + width * 0.5f - 1.f, y - 16.f, 2.f, 16.f, trim);
            R.rect(x + width * 0.5f - 8.f, y - 12.f, 16.f, 2.f, trim);
            break;
        case 5:
            R.rect(x - 3.f, y + 1.f, width + 6.f, 4.f, trim);
            R.rect(x + width * 0.35f, y - 7.f, width * 0.3f, 8.f,
                   {0.39f, 0.30f, 0.72f, alpha});
            R.rect(x + width * 0.43f, y - 15.f, width * 0.14f, 8.f,
                   {0.56f, 0.92f, 1.f, alpha});
            R.rect(x + width * 0.47f, y - 22.f, width * 0.06f, 7.f,
                   {0.8f, 0.7f, 1.f, alpha});
            break;
        default:
            break;
    }

    for (float windowY = y + 14.f; windowY < sy - 8.f; windowY += 18.f) {
        R.rect(x + width * 0.25f - 3.f, windowY, 6.f, 8.f, window);
        R.rect(x + width * 0.70f - 3.f, windowY, 6.f, 8.f, window);
    }
}

void Game::Impl::drawPlatformUnderstructure(Renderer& R, const Platform& p, float sx,
                                            float sy, float bodyHeight, Color body,
                                            Color accent, float alpha) const {
    const int style = worldArtStyle;
    const BackgroundTheme& theme = backgroundThemeForStyle(style);
    const float seed = hash01(p.baseX * 0.017f + p.w * 0.011f +
                              static_cast<float>(p.seg + 3) * 7.31f +
                              static_cast<float>(p.t) * 1.71f);
    const float seedB = hash01(seed * 43.7f + 9.1f);
    const float bottom = sy + bodyHeight;
    const float pulse = std::clamp(p.landPulse, 0.f, 1.f);
    const float center = sx + p.w * 0.5f;

    const auto withAlpha = [&](Color c, float a) {
        c.a = std::clamp(a * alpha, 0.f, 1.f);
        return c;
    };
    const auto dim = [](Color c, float amount) {
        return Color{std::clamp(c.r * amount, 0.f, 1.f),
                     std::clamp(c.g * amount, 0.f, 1.f),
                     std::clamp(c.b * amount, 0.f, 1.f), c.a};
    };

    // The world falls away under every slab. A soft double shadow and a
    // light-catching lower rim make the playable top read as the nearest edge.
    R.rect(sx + 2.f, bottom + 3.f, p.w - 4.f, 8.f,
           {0.01f, 0.015f, 0.03f, 0.20f * alpha});
    R.rect(sx - 3.f, bottom + 2.f, p.w + 6.f, 4.f,
           {0.008f, 0.015f, 0.03f, 0.72f * alpha});
    if (pulse > 0.f) {
        R.rect(sx + 4.f, bottom + 1.f, p.w - 8.f, 3.f,
               {accent.r, accent.g, accent.b, 0.30f * pulse * alpha});
    }

    switch (style) {
        case 1: { // Ancient Civilizations: stepped ziggurat plinth.
            const Color stone = mixColor(body, theme.nearMountain, 0.45f);
            const Color stoneDark = dim(stone, 0.62f);
            const Color stoneDeep = dim(stone, 0.38f);
            const Color gold = withAlpha(mixColor({0.96f, 0.72f, 0.25f, 1.f},
                                                  accent, 0.30f), 0.9f);
            const Color lapis = withAlpha({0.12f, 0.54f, 0.66f, 1.f}, 0.9f);
            R.rect(sx + p.w * 0.10f, bottom + 1.f, p.w * 0.80f, 4.f,
                   withAlpha(stoneDark, 0.95f));
            R.rect(sx + p.w * 0.23f, bottom + 5.f, p.w * 0.54f, 4.f,
                   withAlpha(stoneDeep, 0.95f));
            R.rect(sx + p.w * 0.37f, bottom + 9.f, p.w * 0.26f, 3.f,
                   withAlpha(stoneDeep, 0.8f));
            R.rect(sx + p.w * 0.18f, bottom + 1.5f, p.w * 0.64f, 1.4f, gold);
            R.rect(center - 5.f, bottom + 5.5f, 10.f, 5.f, gold);
            R.rect(center - 3.f, bottom + 6.5f, 6.f, 3.f, lapis);
            for (float ratio : {0.055f, 0.945f}) {
                const float cordX = sx + p.w * ratio;
                const float sway = std::sin(time * 1.35f + seed * 8.f + ratio * 9.f) * 1.4f;
                R.rect(cordX, bottom + 1.f, 1.4f, 8.f,
                       withAlpha({0.66f, 0.48f, 0.22f, 1.f}, 0.9f));
                R.rect(cordX - 1.5f + sway, bottom + 9.f, 4.5f, 2.5f, gold);
            }
        } break;
        case 2: { // Stylized Nature: roots, tendrils and shelf mushrooms.
            const Color root = withAlpha({0.22f, 0.11f, 0.055f, 1.f}, 0.95f);
            const Color rootLight = withAlpha({0.42f, 0.25f, 0.12f, 1.f}, 0.9f);
            const Color leaf = withAlpha({0.28f, 0.60f, 0.25f, 1.f}, 0.9f);
            const Color cap = withAlpha({0.72f, 0.27f, 0.14f, 1.f}, 0.95f);
            const Color capLight = withAlpha({0.91f, 0.55f, 0.25f, 1.f}, 0.9f);
            const Color cream = withAlpha({0.88f, 0.82f, 0.62f, 1.f}, 0.9f);
            R.rect(sx + 6.f, bottom - 1.f, p.w - 12.f, 4.f, root);
            R.rect(sx + 10.f, bottom + 3.f, p.w - 20.f, 2.f, rootLight);
            for (int i = 0; i < 2; ++i) {
                const float ratio = i == 0 ? 0.18f + seed * 0.12f
                                           : 0.68f + seedB * 0.14f;
                float x = sx + p.w * ratio;
                const float length = 15.f + hash01(seed * 19.f + i * 7.7f) * 14.f;
                for (int k = 0; k < 4; ++k) {
                    const float t = (k + 1.f) / 4.f;
                    x += std::sin(time * 1.05f + seed * 7.f + k * 0.8f + i) * 1.8f;
                    R.rect(x - 2.f, bottom + 2.f + t * length,
                           4.f - k * 0.6f, length / 4.f + 1.f,
                           k == 3 ? rootLight : root);
                }
                R.rect(x - 2.f, bottom + length + 2.f, 5.f, 2.5f, leaf);
            }
            const float mushroomX = sx + p.w * (0.70f + 0.14f * seedB);
            R.rect(mushroomX - 2.f, bottom + 2.f, 4.f, 5.f, cream);
            R.rect(mushroomX - 7.f, bottom + 1.f, 14.f, 4.f, cap);
            R.rect(mushroomX - 4.f, bottom - 0.5f, 8.f, 2.f, capLight);
            R.rect(mushroomX - 3.f, bottom + 2.f, 2.f, 1.5f, cream);
            R.rect(mushroomX + 2.f, bottom + 2.5f, 1.5f, 1.5f, cream);
            for (int i = 0; i < 2; ++i) {
                const float glow = 0.45f + 0.55f *
                    (0.5f + 0.5f * std::sin(time * 2.2f + seed * 15.f + i * 4.1f));
                const float fx = sx + p.w * (0.12f + 0.76f * hash01(seed * 61.f + i * 9.3f));
                const float fy = bottom + 5.f + std::sin(time * 1.4f + i * 3.f + seed * 11.f) * 4.f;
                R.rect(fx - 3.f, fy - 3.f, 6.f, 6.f,
                       withAlpha({0.78f, 0.96f, 0.44f, 1.f}, 0.10f * glow));
                R.rect(fx - 1.f, fy - 1.f, 2.f, 2.f,
                       withAlpha({0.88f, 1.f, 0.58f, 1.f}, 0.85f * glow));
            }
        } break;
        case 3: { // Gothic Fantasy: pointed ribs and hanging lantern chains.
            const Color iron = withAlpha({0.055f, 0.045f, 0.08f, 1.f}, 0.95f);
            const Color ironLight = withAlpha({0.25f, 0.20f, 0.31f, 1.f}, 0.85f);
            const Color ember = withAlpha({1.f, 0.52f, 0.20f, 1.f}, 0.9f);
            for (int k = 0; k < 5; ++k) {
                const float y = bottom + 1.f + k * 3.2f;
                const float inset = k * 6.2f;
                const float width = 5.f - k * 0.65f;
                R.rect(center - 30.f + inset, y, width, 3.6f, iron);
                R.rect(center + 30.f - inset - width, y, width, 3.6f, iron);
                if (k == 2) {
                    R.rect(center - 24.f + inset, y + 1.f, 2.f, 1.5f,
                           withAlpha(accent, 0.8f));
                    R.rect(center + 23.f - inset, y + 1.f, 2.f, 1.5f,
                           withAlpha(accent, 0.8f));
                }
            }
            R.rect(center - 2.f, bottom + 16.f, 4.f, 7.f, iron);
            R.rect(center - 1.f, bottom + 18.f, 2.f, 4.f,
                   withAlpha(accent, 0.9f));
            for (int i = 0; i < 2; ++i) {
                const float ratio = i == 0 ? 0.19f + seed * 0.10f
                                           : 0.69f + seedB * 0.12f;
                const float x = sx + p.w * ratio;
                const float length = 15.f + hash01(seed * 23.f + i * 8.1f) * 12.f;
                const float sway = std::sin(time * 1.1f + seed * 9.f + i * 2.6f) * 2.0f;
                for (int k = 0; k < 4; ++k) {
                    R.rect(x + sway * k * 0.35f - 1.f,
                           bottom + 2.f + k * 4.f, 2.f, 4.f,
                           (k % 2) ? ironLight : iron);
                }
                const float lx = x + sway * 1.6f;
                const float ly = bottom + length + 2.f;
                const float flicker = 0.6f + 0.4f *
                    std::sin(time * 10.f + seed * 17.f + i * 5.f);
                R.rect(lx - 6.f, ly - 5.f, 12.f, 12.f,
                       withAlpha({0.95f, 0.35f, 0.18f, 1.f}, 0.08f * flicker));
                R.rect(lx - 3.f, ly, 6.f, 6.f, iron);
                R.rect(lx - 2.f, ly + 1.f, 4.f, 4.f, ember);
                R.rect(lx - 1.f, ly + 1.f, 2.f, 2.f,
                       withAlpha({1.f, 0.92f, 0.62f, 1.f}, 0.9f));
            }
        } break;
        case 4: { // Futuristic Sci-Fi: truss, hover pods and conduits.
            const Color metal = withAlpha({0.055f, 0.10f, 0.14f, 1.f}, 0.95f);
            const Color metalLight = withAlpha({0.15f, 0.27f, 0.33f, 1.f}, 0.9f);
            const Color neon = withAlpha(mixColor(accent, {0.48f, 0.96f, 1.f, 1.f}, 0.45f), 0.9f);
            R.rect(sx + 8.f, bottom + 1.f, p.w - 16.f, 4.f, metal);
            R.rect(sx + 12.f, bottom + 2.f, p.w - 24.f, 1.3f, metalLight);
            for (int k = 0; k < 4; ++k) {
                R.rect(center - 30.f + k * 5.f, bottom + 2.f + k * 2.2f,
                       5.f, 2.6f, metal);
                R.rect(center + 25.f - k * 5.f, bottom + 2.f + k * 2.2f,
                       5.f, 2.6f, metal);
            }
            R.rect(center - 17.f, bottom + 2.f, 34.f, 7.f, metal);
            R.rect(center - 11.f, bottom + 4.f, 22.f, 3.f,
                   withAlpha(neon, 0.55f));
            const float travel = std::fmod(time * 48.f + seed * 90.f,
                                           std::max(12.f, p.w - 24.f));
            R.rect(sx + 12.f + travel, bottom + 3.f, 9.f, 1.7f,
                   withAlpha({0.72f, 0.98f, 1.f, 1.f}, 0.9f));
            for (int i = 0; i < 2; ++i) {
                const float ratio = i == 0 ? 0.23f : 0.77f;
                const float px = sx + p.w * ratio;
                const float glow = 0.55f + 0.45f *
                    std::sin(time * 4.2f + seed * 9.f + i * 2.8f);
                R.rect(px - 10.f, bottom + 3.f, 20.f, 6.f, metal);
                R.rect(px - 7.f, bottom + 1.5f, 14.f, 2.f, metalLight);
                R.rect(px - 6.f, bottom + 9.f, 12.f, 3.f, metal);
                R.rect(px - 4.f, bottom + 12.f, 8.f, 5.f,
                       withAlpha(neon, 0.55f * glow));
                R.rect(px - 2.f, bottom + 16.f, 4.f, 7.f + glow * 4.f,
                       withAlpha(neon, 0.24f * glow));
            }
        } break;
        case 5: { // Arcane Dreamscape: suspended crystal shards and a rune halo.
            const Color shard = withAlpha(mixColor({0.38f, 0.28f, 0.78f, 1.f},
                                                   accent, 0.42f), 0.9f);
            const Color shardLight = withAlpha(mixColor({0.55f, 0.92f, 1.f, 1.f},
                                                        accent, 0.26f), 0.9f);
            const Color rock = withAlpha({0.15f, 0.12f, 0.28f, 1.f}, 0.9f);
            const Color glow = withAlpha(mixColor({0.52f, 0.86f, 1.f, 1.f},
                                                  accent, 0.35f), 0.9f);
            for (int i = 0; i < 3; ++i) {
                const float ratio = 0.24f + i * 0.25f + (seed - 0.5f) * 0.06f;
                const float x = sx + p.w * ratio;
                const float bob = std::sin(time * 1.35f + seed * 7.f + i * 1.9f) * 2.2f;
                const float length = 9.f + hash01(seed * 31.f + i * 6.3f) * 11.f;
                R.rect(x - 4.f, bottom + 1.f + bob, 8.f, 4.f, shard);
                R.rect(x - 3.f, bottom + 5.f + bob, 6.f, length * 0.4f,
                       shardLight);
                R.rect(x - 1.5f, bottom + 5.f + length * 0.4f + bob,
                       3.f, length * 0.35f, shard);
                R.rect(x - 0.75f, bottom + 5.f + length * 0.75f + bob,
                       1.5f, length * 0.25f, shardLight);
            }
            const float ringBob = std::sin(time * 1.1f + seed * 5.f) * 1.5f;
            R.rect(center - 32.f, bottom + 4.f + ringBob, 64.f, 1.4f,
                   withAlpha(glow, 0.32f));
            R.rect(center - 24.f, bottom + 6.f + ringBob, 48.f, 1.4f,
                   withAlpha(glow, 0.48f));
            R.rect(center - 16.f, bottom + 8.f + ringBob, 32.f, 1.2f,
                   withAlpha(glow, 0.62f));
            for (int i = 0; i < 2; ++i) {
                const float side = i == 0 ? -1.f : 1.f;
                const float fx = side < 0.f ? sx - 5.f : sx + p.w + 1.f;
                const float fy = bottom + 4.f +
                    std::sin(time * 1.7f + seed * 13.f + i * 2.f) * 3.f;
                R.rect(fx, fy, 5.f, 4.f, rock);
                R.rect(fx + 1.f, fy + 1.f, 3.f, 1.5f, shardLight);
            }
            for (int i = 0; i < 3; ++i) {
                const float fx = sx + p.w * (0.12f + 0.76f *
                    hash01(seed * 71.f + i * 5.9f));
                const float fy = bottom + 3.f +
                    std::sin(time * 1.5f + seed * 10.f + i * 3.1f) * 5.f;
                const float twinkle = 0.35f + 0.65f *
                    (0.5f + 0.5f * std::sin(time * 2.8f + i * 4.7f + seed * 8.f));
                R.rect(fx - 1.f, fy - 1.f, 2.f, 2.f,
                       withAlpha({0.85f, 0.96f, 1.f, 1.f}, 0.8f * twinkle));
            }
        } break;
        default: { // Fantasy Adventure: stone corbels and hanging vines.
            const Color stone = mixColor(body, theme.nearMountain, 0.48f);
            const Color stoneDark = dim(stone, 0.55f);
            const Color vine = withAlpha({0.11f, 0.28f, 0.15f, 1.f}, 0.9f);
            const Color leaf = withAlpha({0.30f, 0.56f, 0.25f, 1.f}, 0.9f);
            for (float ratio : {0.22f, 0.5f, 0.78f}) {
                const float cx = sx + p.w * ratio;
                const float width = ratio == 0.5f ? 22.f : 14.f;
                R.rect(cx - width * 0.5f, bottom - 1.f, width, 4.f,
                       withAlpha(stone, 0.95f));
                R.rect(cx - width * 0.32f, bottom + 3.f, width * 0.64f, 4.f,
                       withAlpha(stoneDark, 0.95f));
                R.rect(cx - 2.f, bottom + 6.f, 4.f, 3.f,
                       withAlpha(accent, 0.62f));
            }
            for (int v = 0; v < 2; ++v) {
                const float ratio = v == 0 ? 0.10f + seed * 0.15f
                                           : 0.68f + seedB * 0.20f;
                const float x = sx + p.w * ratio;
                const float length = 16.f + hash01(seed * 17.f + v * 9.1f) * 18.f;
                for (int k = 0; k < 4; ++k) {
                    const float t = (k + 1.f) / 4.f;
                    const float sway = std::sin(time * 1.2f + seed * 7.f +
                                                k * 0.7f + v * 2.f) *
                                       (1.2f + t * 2.5f);
                    R.rect(x + sway, bottom + t * length, 2.f,
                           length / 4.f + 1.f, vine);
                    if (k == 3)
                        R.rect(x + sway - 2.f, bottom + length + 1.f,
                               6.f, 2.5f, leaf);
                }
            }
            for (int i = 0; i < 3; ++i) {
                const float ratio = 0.14f + 0.72f * hash01(seed * 91.f + i * 7.3f);
                const float mx = sx + p.w * ratio;
                R.rect(mx, bottom + 1.f, 7.f, 2.2f,
                       withAlpha({0.22f, 0.45f, 0.23f, 1.f}, 0.8f));
            }
        } break;
    }
}

void Game::Impl::drawPlatformBiomeDressing(Renderer& R, const Platform& p, float sx,
                                           float sy, float bodyHeight, Color top,
                                           Color body, Color accent, float alpha,
                                           float seed) const {
    const int style = worldArtStyle;
    const BackgroundTheme& theme = backgroundThemeForStyle(style);
    const float seedB = hash01(seed * 43.7f + 9.1f);
    const float bottom = sy + bodyHeight;
    const float pulse = std::clamp(p.landPulse, 0.f, 1.f);
    const auto withAlpha = [&](Color c, float a) {
        c.a = std::clamp(a * alpha, 0.f, 1.f);
        return c;
    };
    const auto dim = [](Color c, float amount) {
        return Color{std::clamp(c.r * amount, 0.f, 1.f),
                     std::clamp(c.g * amount, 0.f, 1.f),
                     std::clamp(c.b * amount, 0.f, 1.f), c.a};
    };
    const Color dark = dim(body, 0.55f);
    const Color darkest = dim(body, 0.30f);

    switch (style) {
        case 1: { // Ancient Civilizations: sandstone courses, lapis and gold.
            const Color sandstone = mixColor(body, {0.45f, 0.29f, 0.15f, 1.f}, 0.30f);
            const Color gold = withAlpha(mixColor({0.96f, 0.72f, 0.25f, 1.f},
                                                  accent, 0.25f), 0.9f);
            const Color goldDark = withAlpha({0.63f, 0.42f, 0.13f, 1.f}, 0.9f);
            const Color lapis = withAlpha({0.12f, 0.56f, 0.68f, 1.f}, 0.95f);
            const Color lapisLight = withAlpha({0.38f, 0.86f, 0.86f, 1.f}, 0.9f);
            R.rect(sx - 2.f, sy + 5.f, 5.f, bodyHeight - 5.f,
                   withAlpha(sandstone, 0.95f));
            R.rect(sx + p.w - 3.f, sy + 5.f, 5.f, bodyHeight - 5.f,
                   withAlpha(sandstone, 0.95f));
            R.rect(sx - 2.f, sy + 5.f, 5.f, 1.5f, gold);
            R.rect(sx + p.w - 3.f, sy + 5.f, 5.f, 1.5f, gold);
            R.rect(sx + 4.f, sy + 6.5f, p.w - 8.f, 1.4f,
                   withAlpha(accent, 0.7f));
            R.rect(sx + 5.f, sy + 11.f, p.w - 10.f, 2.f, lapis);
            R.rect(sx + 4.f, bottom - 3.f, p.w - 8.f, 1.4f,
                   withAlpha(goldDark, 0.8f));
            const float jointOffset = std::fmod(seed * 17.f, 12.f);
            for (float x = sx + 14.f + jointOffset; x < sx + p.w - 10.f; x += 34.f) {
                R.rect(x, sy + 7.f, 1.2f, bodyHeight - 10.f,
                       withAlpha(darkest, 0.65f));
            }
            for (float x = sx + 26.f + std::fmod(seed * 31.f, 20.f);
                 x < sx + p.w - 16.f; x += 62.f) {
                R.rect(x - 1.f, sy + 9.f, 2.f, 6.f, lapisLight);
                R.rect(x - 3.f, sy + 10.5f, 6.f, 3.f, lapisLight);
                R.rect(x - 1.f, sy + 11.5f, 2.f, 1.f,
                       withAlpha({0.96f, 0.96f, 0.82f, 1.f}, 0.9f));
            }
            for (float ratio : {0.075f, 0.925f}) {
                const float gx = sx + p.w * ratio;
                R.rect(gx - 3.f, sy + 8.f, 6.f, 6.f, gold);
                R.rect(gx - 2.f, sy + 9.f, 4.f, 4.f, lapis);
                R.rect(gx - 1.f, sy + 10.f, 2.f, 2.f,
                       withAlpha({0.78f, 1.f, 1.f, 1.f}, 0.9f));
                const float sway = std::sin(time * 1.35f + seed * 8.f + ratio * 9.f) * 1.2f;
                R.rect(gx, bottom + 1.f, 1.4f, 7.f, goldDark);
                R.rect(gx - 1.5f + sway, bottom + 8.f, 4.5f, 2.5f, gold);
            }
        } break;
        case 2: { // Stylized Nature: living wood, moss and tiny flowers.
            const Color rootDark = withAlpha({0.20f, 0.10f, 0.05f, 1.f}, 0.95f);
            const Color rootMid = withAlpha({0.40f, 0.24f, 0.11f, 1.f}, 0.9f);
            const Color rootLight = withAlpha({0.60f, 0.40f, 0.20f, 1.f}, 0.85f);
            const Color moss = withAlpha(mixColor({0.15f, 0.43f, 0.19f, 1.f},
                                                   theme.accent, 0.12f), 0.9f);
            const Color mossLight = withAlpha(mixColor({0.45f, 0.73f, 0.30f, 1.f},
                                                       theme.accent, 0.18f), 0.9f);
            R.rect(sx - 2.f, sy + 5.f, 5.f, bodyHeight - 5.f, rootDark);
            R.rect(sx + p.w - 3.f, sy + 5.f, 5.f, bodyHeight - 5.f, rootDark);
            R.rect(sx - 1.f, sy + 5.f, 2.f, 3.f, rootLight);
            R.rect(sx + p.w - 2.f, sy + 5.f, 2.f, 3.f, rootLight);
            for (int band = 0; band < 3; ++band) {
                const float y = sy + 8.f + band * (bodyHeight - 10.f) / 3.f;
                R.rect(sx + 4.f, y, p.w - 8.f, 1.2f,
                       withAlpha(rootDark, 0.85f));
                if (band == 1) {
                    for (int knot = 0; knot < 2; ++knot) {
                        const float kx = sx + 18.f + hash01(seed * 53.f + knot * 8.3f) *
                                                  (p.w - 36.f);
                        R.rect(kx - 2.f, y - 1.5f, 4.f, 3.f, rootDark);
                        R.rect(kx - 1.f, y - 1.f, 2.f, 1.f, rootLight);
                    }
                }
            }
            for (int i = 0; i < 4; ++i) {
                const float mseed = hash01(seed * 97.f + i * 13.7f);
                const float mx = sx + 8.f + mseed * (p.w - 16.f);
                const float mw = 9.f + hash01(seed * 41.f + i * 5.1f) * 16.f;
                const float sway = std::sin(time * 1.15f + mseed * 14.f) * 0.8f;
                R.rect(mx + sway, sy + 5.f, mw, 3.5f, moss);
                R.rect(mx + 2.f + sway, sy + 5.5f, mw * 0.55f, 2.f, mossLight);
                R.rect(mx + mw * 0.62f + sway, sy + 8.f, 2.f,
                       3.f + mseed * 4.f, withAlpha(moss, 0.8f));
            }
            for (int i = 0; i < 3; ++i) {
                const float fx = sx + 12.f + hash01(seed * 57.f + i * 7.9f) *
                                              (p.w - 24.f);
                const float sway = std::sin(time * 1.7f + fx * 0.05f) * 1.2f;
                const Color petal = i == 0
                    ? withAlpha({0.94f, 0.86f, 0.42f, 1.f}, 0.95f)
                    : withAlpha({0.88f, 0.54f, 0.68f, 1.f}, 0.95f);
                R.rect(fx + sway, sy - 5.f, 1.5f, 5.f, moss);
                R.rect(fx - 2.f + sway, sy - 7.f, 5.f, 3.f, petal);
                R.rect(fx - 0.5f + sway, sy - 8.f, 2.f, 2.f,
                       withAlpha({1.f, 0.98f, 0.86f, 1.f}, 0.9f));
                R.rect(fx - 3.f + sway, sy - 6.f, 2.f, 1.5f,
                       withAlpha({0.34f, 0.60f, 0.24f, 1.f}, 0.85f));
            }
            const float mx = sx + p.w * (0.16f + 0.10f * seedB);
            const float my = sy + bodyHeight * 0.58f;
            R.rect(mx - 2.f, my, 4.f, 6.f, withAlpha({0.88f, 0.82f, 0.62f, 1.f}, 0.9f));
            R.rect(mx - 6.f, my - 2.f, 12.f, 4.f, withAlpha({0.72f, 0.27f, 0.14f, 1.f}, 0.95f));
            R.rect(mx - 3.f, my - 3.f, 6.f, 2.f, withAlpha({0.91f, 0.55f, 0.25f, 1.f}, 0.9f));
            R.rect(mx - 2.f, my - 1.f, 1.5f, 1.5f, withAlpha({0.96f, 0.90f, 0.72f, 1.f}, 0.9f));
            for (int i = 0; i < 2; ++i) {
                const float glow = 0.45f + 0.55f *
                    (0.5f + 0.5f * std::sin(time * 2.2f + seed * 15.f + i * 4.1f));
                const float fx = sx + p.w * (0.12f + 0.76f *
                    hash01(seed * 61.f + i * 9.3f));
                const float fy = sy + 8.f + std::sin(time * 1.4f + i * 3.f + seed * 11.f) * 5.f;
                R.rect(fx - 3.f, fy - 3.f, 6.f, 6.f,
                       withAlpha({0.78f, 0.96f, 0.44f, 1.f}, 0.10f * glow));
                R.rect(fx - 1.f, fy - 1.f, 2.f, 2.f,
                       withAlpha({0.88f, 1.f, 0.58f, 1.f}, 0.85f * glow));
            }
        } break;
        case 3: { // Gothic Fantasy: pointed arches, candles and iron finials.
            const Color iron = withAlpha({0.055f, 0.045f, 0.08f, 1.f}, 0.95f);
            const Color ironLight = withAlpha({0.24f, 0.19f, 0.29f, 1.f}, 0.9f);
            const Color wax = withAlpha({0.84f, 0.78f, 0.64f, 1.f}, 0.95f);
            R.rect(sx - 3.f, sy + 5.f, 6.f, bodyHeight - 4.f, iron);
            R.rect(sx + p.w - 3.f, sy + 5.f, 6.f, bodyHeight - 4.f, iron);
            R.rect(sx - 1.f, bottom, 2.f, 5.f, iron);
            R.rect(sx + p.w - 1.f, bottom, 2.f, 5.f, iron);
            R.rect(sx - 3.f, sy + 5.f, 6.f, 1.5f, withAlpha(accent, 0.8f));
            R.rect(sx + p.w - 3.f, sy + 5.f, 6.f, 1.5f, withAlpha(accent, 0.8f));
            for (float x = sx + 14.f; x < sx + p.w - 16.f; x += 38.f) {
                R.rect(x, sy + 8.f, 1.5f, bodyHeight - 12.f, darkest);
                R.rect(x + 10.f, sy + 8.f, 1.5f, bodyHeight - 12.f, darkest);
                R.rect(x + 3.f, sy + 8.f, 5.f, 1.5f, withAlpha(darkest, 0.8f));
                R.rect(x + 4.5f, sy + 9.5f, 2.f, 4.f, withAlpha(accent, 0.38f));
            }
            R.rect(sx + 6.f, sy + 6.f, p.w - 12.f, 1.2f,
                   withAlpha(accent, 0.52f));
            for (int i = 0; i < 2; ++i) {
                const float cx = sx + (i == 0 ? 11.f : p.w - 13.f);
                const float flicker = 0.55f + 0.45f *
                    std::sin(time * 10.f + seed * 19.f + i * 4.f);
                R.rect(cx - 7.f, sy - 16.f, 14.f, 13.f,
                       withAlpha({0.95f, 0.35f, 0.22f, 1.f}, 0.06f * flicker));
                R.rect(cx - 1.f, sy - 8.f, 2.f, 8.f, wax);
                R.rect(cx - 2.f, sy - 10.f, 4.f, 3.f,
                       withAlpha({1.f, 0.72f, 0.30f, 1.f}, 0.9f));
                R.rect(cx - 1.f, sy - 12.f - flicker * 2.f, 2.f, 3.f,
                       withAlpha({1.f, 0.92f, 0.64f, 1.f}, 0.9f));
                R.rect(cx - 3.f, sy - 8.f, 2.f, 2.f, wax);
            }
        } break;
        case 4: { // Futuristic Sci-Fi: panel seams, neon and sensor lights.
            const Color metal = withAlpha({0.055f, 0.10f, 0.14f, 1.f}, 0.95f);
            const Color metalLight = withAlpha({0.16f, 0.28f, 0.34f, 1.f}, 0.9f);
            const Color neon = withAlpha(mixColor(accent, {0.48f, 0.96f, 1.f, 1.f}, 0.45f), 0.9f);
            R.rect(sx - 3.f, sy + 5.f, 5.f, bodyHeight - 5.f, metal);
            R.rect(sx + p.w - 2.f, sy + 5.f, 5.f, bodyHeight - 5.f, metal);
            R.rect(sx - 1.f, sy + 6.f, 2.f, 3.f, neon);
            R.rect(sx + p.w - 1.f, sy + 6.f, 2.f, 3.f, neon);
            R.rect(sx + 4.f, sy + 5.f, p.w - 8.f, 1.5f,
                   withAlpha(neon, 0.55f + 0.20f * std::sin(time * 3.f + seed * 8.f)));
            for (float x = sx + 16.f; x < sx + p.w - 12.f; x += 36.f) {
                R.rect(x, sy + 7.f, 1.2f, bodyHeight - 9.f,
                       withAlpha(darkest, 0.8f));
                R.rect(x + 5.f, sy + 9.f, 12.f, 1.5f, withAlpha(dark, 0.7f));
                R.rect(x + 5.f, sy + 12.f, 8.f, 1.2f, withAlpha(dark, 0.7f));
            }
            const float travel = std::fmod(time * 52.f + seed * 120.f,
                                           std::max(10.f, p.w - 20.f));
            R.rect(sx + 10.f + travel, sy + 6.f, 9.f, 1.5f,
                   withAlpha({0.78f, 0.98f, 1.f, 1.f}, 0.9f));
            for (int side = 0; side < 2; ++side) {
                const float bx = side == 0 ? sx + 4.f : sx + p.w - 7.f;
                const float blink = 0.5f + 0.5f *
                    std::sin(time * 4.f + seed * 13.f + side * 3.f);
                R.rect(bx - 2.f, sy + 7.f, 7.f, 5.f,
                       withAlpha(neon, 0.08f * blink));
                R.rect(bx, sy + 8.f, 3.f, 3.f,
                       withAlpha(neon, 0.40f + 0.60f * blink));
            }
            if (seedB > 0.52f && p.w >= 110.f) {
                const float ax = sx + (seedB > 0.76f ? 6.f : p.w - 8.f);
                R.rect(ax, sy - 13.f, 1.5f, 13.f, withAlpha(metal, 0.95f));
                R.rect(ax - 2.f, sy - 15.f, 5.f, 2.f, withAlpha(neon, 0.8f));
                const float blink = 0.35f + 0.65f *
                    (0.5f + 0.5f * std::sin(time * 5.5f + seed * 21.f));
                R.rect(ax - 1.f, sy - 17.f, 3.f, 2.f,
                       withAlpha(neon, 0.4f + 0.6f * blink));
            }
        } break;
        case 5: { // Arcane Dreamscape: rune circuits and crystal growths.
            const Color crystalDark = withAlpha({0.17f, 0.13f, 0.34f, 1.f}, 0.95f);
            const Color crystal = withAlpha(mixColor({0.46f, 0.34f, 0.88f, 1.f},
                                                      accent, 0.32f), 0.9f);
            const Color glow = withAlpha(mixColor({0.56f, 0.94f, 1.f, 1.f},
                                                   accent, 0.30f), 0.9f);
            R.rect(sx - 2.f, sy + 5.f, 5.f, bodyHeight - 5.f, crystalDark);
            R.rect(sx + p.w - 3.f, sy + 5.f, 5.f, bodyHeight - 5.f, crystalDark);
            R.rect(sx - 1.f, sy + 6.f, 2.f, 4.f, withAlpha(crystal, 0.9f));
            R.rect(sx + p.w - 1.f, sy + 6.f, 2.f, 4.f, withAlpha(crystal, 0.9f));
            const float circuitY = sy + 10.f;
            R.rect(sx + 5.f, circuitY, p.w - 10.f, 1.5f,
                   withAlpha(glow, 0.55f));
            for (float x = sx + 16.f; x < sx + p.w - 12.f; x += 34.f) {
                R.rect(x, circuitY, 1.5f, 5.f, withAlpha(glow, 0.45f));
                R.rect(x - 2.f, circuitY + 5.f, 5.f, 1.5f,
                       withAlpha(glow, 0.40f));
            }
            const float travel = std::fmod(time * 36.f + seed * 70.f,
                                           std::max(10.f, p.w - 16.f));
            R.rect(sx + 8.f + travel, circuitY - 1.f, 6.f, 3.f,
                   withAlpha({0.86f, 1.f, 1.f, 1.f}, 0.9f));
            const float gx = sx + p.w * (0.30f + 0.40f * seedB);
            const float gemPulse = 0.7f + 0.3f * std::sin(time * 3.6f + seed * 11.f);
            R.rect(gx - 1.f, sy + 7.f, 2.f, 7.f,
                   withAlpha(crystal, 0.9f));
            R.rect(gx - 3.f, sy + 9.f, 6.f, 3.f,
                   withAlpha(crystal, 0.9f));
            R.rect(gx - 1.f, sy + 10.f, 2.f, 1.5f,
                   withAlpha({0.84f, 1.f, 1.f, 1.f}, 0.85f * gemPulse));
            for (int side = 0; side < 2; ++side) {
                const float cx = side == 0 ? sx + 4.f : sx + p.w - 7.f;
                R.rect(cx - 2.f, sy - 5.f, 4.f, 5.f, crystalDark);
                R.rect(cx - 1.f, sy - 10.f, 2.f, 5.f, withAlpha(crystal, 0.9f));
                R.rect(cx - 0.5f, sy - 13.f, 1.f, 3.f, withAlpha(glow, 0.85f));
            }
            for (int i = 0; i < 3; ++i) {
                const float phase = seed * 37.f + i * 4.7f;
                const float mx = sx + p.w * (i == 0 ? 0.06f : i == 1 ? 0.5f : 0.94f) +
                                 std::sin(time * 1.2f + phase * 5.f) * 4.f;
                const float my = sy + 8.f + std::sin(time * 1.7f + phase * 8.f) * 6.f;
                const float twinkle = 0.35f + 0.65f *
                    (0.5f + 0.5f * std::sin(time * 2.8f + phase * 3.f));
                R.rect(mx - 3.f, my - 3.f, 6.f, 6.f,
                       withAlpha(glow, 0.08f * twinkle));
                R.rect(mx - 1.f, my - 1.f, 2.f, 2.f,
                       withAlpha({0.88f, 1.f, 1.f, 1.f}, 0.8f * twinkle));
            }
        } break;
        default: { // Fantasy Adventure: moss, wildflowers and carved seams.
            const Color stone = mixColor(body, theme.nearMountain, 0.45f);
            const Color stoneDark = dim(stone, 0.55f);
            const Color moss = withAlpha(mixColor({0.14f, 0.40f, 0.19f, 1.f},
                                                   theme.accent, 0.12f), 0.9f);
            const Color mossLight = withAlpha(mixColor({0.42f, 0.69f, 0.28f, 1.f},
                                                       theme.accent, 0.18f), 0.9f);
            R.rect(sx - 2.f, sy + 5.f, 4.f, bodyHeight - 5.f,
                   withAlpha(stone, 0.95f));
            R.rect(sx + p.w - 2.f, sy + 5.f, 4.f, bodyHeight - 5.f,
                   withAlpha(stone, 0.95f));
            R.rect(sx - 2.f, sy + 5.f, 4.f, 1.5f, withAlpha(top, 0.75f));
            R.rect(sx + p.w - 2.f, sy + 5.f, 4.f, 1.5f, withAlpha(top, 0.75f));
            for (float ratio : {0.27f + seed * 0.10f, 0.64f + seedB * 0.10f}) {
                R.rect(sx + p.w * ratio, sy + 6.f, 1.5f, bodyHeight - 8.f,
                       withAlpha(stoneDark, 0.9f));
            }
            for (int i = 0; i < 4; ++i) {
                const float mseed = hash01(seed * 97.f + i * 13.7f);
                const float mx = sx + 8.f + mseed * (p.w - 16.f);
                const float mw = 8.f + hash01(seed * 41.f + i * 5.1f) * 14.f;
                const float sway = std::sin(time * 1.1f + mseed * 14.f) * 0.8f;
                R.rect(mx + sway, sy + 5.f, mw, 3.5f, withAlpha(moss, 0.9f));
                R.rect(mx + 2.f + sway, sy + 5.5f, mw * 0.55f, 2.f,
                       withAlpha(mossLight, 0.9f));
                R.rect(mx + mw * 0.60f + sway, sy + 8.f, 2.f,
                       3.f + mseed * 4.f, withAlpha(moss, 0.8f));
            }
            for (int i = 0; i < 2; ++i) {
                const float fx = sx + 12.f + hash01(seed * 57.f + i * 7.9f) *
                                              (p.w - 24.f);
                const float sway = std::sin(time * 1.7f + fx * 0.05f) * 1.2f;
                const Color petal = i == 0
                    ? withAlpha({0.95f, 0.86f, 0.40f, 1.f}, 0.95f)
                    : withAlpha({0.90f, 0.55f, 0.66f, 1.f}, 0.95f);
                R.rect(fx + sway, sy - 5.f, 1.5f, 5.f, moss);
                R.rect(fx - 2.f + sway, sy - 7.f, 5.f, 3.f, petal);
                R.rect(fx - 0.5f + sway, sy - 8.f, 2.f, 2.f,
                       withAlpha({1.f, 0.98f, 0.86f, 1.f}, 0.9f));
            }
            if (p.w > 120.f && p.setpieceSlot == 0) {
                const float gx = sx + p.w * (0.35f + 0.30f * seedB);
                R.rect(gx - 1.f, sy + 8.f, 2.f, 6.f, withAlpha(accent, 0.48f));
                R.rect(gx - 4.f, sy + 10.f, 8.f, 1.5f, withAlpha(accent, 0.38f));
            }
        } break;
    }

    if (pulse > 0.f) {
        R.rect(sx + 3.f, sy, p.w - 6.f, 2.2f,
               {accent.r, accent.g, accent.b, 0.58f * pulse * alpha});
        R.rect(sx + 8.f, sy - 1.f, p.w - 16.f, 1.2f,
               {1.f, 1.f, 1.f, 0.34f * pulse * alpha});
        R.rect(sx + 5.f, bottom + 1.f, p.w - 10.f, 2.f,
               {accent.r, accent.g, accent.b, 0.42f * pulse * alpha});
    }
}

void Game::Impl::drawPlatformAction(Renderer& R, const Platform& p) const {
    if (p.action == PlatformAction::NONE || !p.solid || p.t != P_NORMAL) return;
    const float sx = p.x - camX;
    const float sy = SY(p.y);
    if (sx + p.w < -90.f || sx > W + 90.f || sy < -280.f || sy > H + 100.f)
        return;

    const BackgroundTheme& theme = backgroundThemeForStyle(worldArtStyle);
    const auto withAlpha = [](Color color, float alpha) {
        color.a = std::clamp(alpha, 0.f, 1.f);
        return color;
    };
    const Color accent = mixColor(theme.accent, {1.f, 0.88f, 0.48f, 1.f}, 0.34f);
    const Color hot{1.f, 0.34f, 0.18f, 1.f};
    const Color brass = mixColor({0.76f, 0.52f, 0.20f, 1.f}, accent, 0.22f);
    const Color darkMetal{0.055f, 0.072f, 0.105f, 1.f};
    const Color steel{0.40f, 0.48f, 0.58f, 1.f};
    const Color ivory{0.97f, 0.98f, 1.f, 1.f};
    const Color shade{0.01f, 0.015f, 0.03f, 0.55f};

    if (p.action == PlatformAction::SWEEPER) {
        const float amp = std::max(8.f, p.w * 0.5f - 30.f);
        const float angle = worldTime * 2.25f + p.actionPhase;
        const float centerX = sx + p.w * 0.5f;
        const float bx = centerX + std::sin(angle) * amp;
        const float dxdt = std::cos(angle) * amp * 2.25f;
        const float by = sy - 12.f;

        // A recessed bronze rail sits flush in the slab while the spinning
        // blade coasts above it, so the walkable lip stays readable.
        const float railLeft = sx + 19.f;
        const float railRight = sx + p.w - 19.f;
        R.rect(railLeft, sy + 1.2f, railRight - railLeft, 3.2f,
               withAlpha(shade, 0.66f));
        R.rect(railLeft + 3.f, sy + 2.f, railRight - railLeft - 6.f, 1.1f,
               withAlpha(brass, 0.72f));
        for (float x = railLeft + 10.f; x < railRight - 4.f; x += 19.f) {
            const float glint = 0.45f + 0.35f *
                std::sin(worldTime * 5.f + x * 0.07f + p.actionPhase);
            R.rect(x, sy + 2.f, 7.f, 1.2f, withAlpha(accent, glint));
        }
        R.rect(railLeft - 4.f, sy - 7.f, 6.f, 12.f, darkMetal);
        R.rect(railRight - 2.f, sy - 7.f, 6.f, 12.f, darkMetal);
        R.rect(railLeft - 3.f, sy - 8.f, 4.f, 3.f, accent);
        R.rect(railRight - 1.f, sy - 8.f, 4.f, 3.f, accent);
        R.rect(railLeft - 2.f, sy + 3.f, 2.f, 2.f, hot);
        R.rect(railRight, sy + 3.f, 2.f, 2.f, hot);

        // Speed streaks trail the blade and telegraph the return sweep.
        const float speedVis = std::min(1.f, std::fabs(dxdt) / 165.f);
        if (speedVis > 0.04f) {
            for (int i = 0; i < 3; ++i) {
                const float len = (15.f + 18.f * speedVis) *
                                  (1.f - static_cast<float>(i) * 0.24f);
                const float streakX = dxdt >= 0.f ? bx - 12.f - len : bx + 12.f;
                R.rect(streakX, by - 8.f + static_cast<float>(i) * 7.f,
                       len, 2.2f,
                       withAlpha(accent, 0.24f * speedVis *
                                         (1.f - static_cast<float>(i) * 0.25f)));
            }
        }
        const float glow = 0.5f + 0.5f * std::sin(worldTime * 9.f + p.actionPhase);
        for (int i = 0; i < 8; ++i) {
            const float orbit = -worldTime * 2.4f + static_cast<float>(i) * (PI_F / 4.f);
            const float radius = 20.f + 2.5f * std::sin(worldTime * 6.f +
                                                        static_cast<float>(i) * 1.9f);
            R.rect(bx + std::cos(orbit) * radius - 1.6f,
                   by + std::sin(orbit) * radius - 1.6f,
                   3.2f, 3.2f,
                   withAlpha(hot, 0.22f + 0.20f * glow));
        }
        R.rect(bx - 4.f, sy - 3.f, 8.f, 5.f, withAlpha(shade, 0.42f));

        // Spinning mythic saw: eight orbiting teeth over a crossed blade and
        // a glowing hub. The silhouette stays clear against every theme.
        const float spin = worldTime * 9.f + p.actionPhase;
        for (int i = 0; i < 8; ++i) {
            const float toothAngle = spin + static_cast<float>(i) * (PI_F / 4.f);
            const float toothSize = i % 2 == 0 ? 5.8f : 4.8f;
            const float toothX = bx + std::cos(toothAngle) * 17.2f;
            const float toothY = by + std::sin(toothAngle) * 17.2f;
            R.rect(toothX - toothSize * 0.5f, toothY - toothSize * 0.5f,
                   toothSize, toothSize,
                   i % 2 == 0 ? ivory : brass);
        }
        R.setLocalRotation(bx, by, spin);
        R.rect(bx - 3.4f, by - 20.f, 6.8f, 40.f, darkMetal);
        R.rect(bx - 20.f, by - 3.4f, 40.f, 6.8f, darkMetal);
        R.rect(bx - 2.2f, by - 18.f, 4.4f, 36.f, brass);
        R.rect(bx - 18.f, by - 2.2f, 36.f, 4.4f, brass);
        R.rect(bx - 9.5f, by - 9.5f, 19.f, 19.f, darkMetal);
        R.rect(bx - 7.5f, by - 7.5f, 15.f, 15.f, brass);
        R.rect(bx - 4.5f, by - 4.5f, 9.f, 9.f, accent);
        R.rect(bx - 1.8f, by - 1.8f, 3.6f, 3.6f, ivory);
        R.clearLocalRotation();

        if (p.actionFlash > 0.f) {
            const float flash = std::clamp(p.actionFlash, 0.f, 1.f);
            for (int i = 0; i < 6; ++i) {
                const float sparkAngle = i * (PI_F / 3.f) + 0.4f;
                const float radius = 17.f + 13.f * (1.f - flash);
                R.rect(bx + std::cos(sparkAngle) * radius - 2.f,
                       by + std::sin(sparkAngle) * radius - 2.f,
                       4.f, 4.f, withAlpha(hot, 0.9f * flash));
            }
        }
        return;
    }

    if (p.action == PlatformAction::GEYSER) {
        const float gx = sx + p.w * 0.5f;
        const float charge = platformGeyserCharge(p);
        const float strength = platformGeyserStrength(p);
        const float pulse = 0.5f + 0.5f * std::sin(worldTime * 6.f + p.actionPhase);
        const float heat = std::max(charge, strength);

        // Vent grille, rune clamps and glow sit flush with the walkable top.
        R.rect(gx - 23.f, sy + 0.7f, 46.f, 3.4f, withAlpha(shade, 0.72f));
        R.rect(gx - 19.f, sy + 1.1f, 38.f, 1.8f,
               withAlpha(accent, 0.44f + 0.38f * heat + 0.16f * pulse));
        for (float slot = -13.5f; slot <= 13.5f; slot += 9.f) {
            R.rect(gx + slot - 1.6f, sy + 0.7f, 3.2f, 2.6f,
                   withAlpha(strength > 0.f ? ivory : darkMetal,
                             0.70f + 0.25f * heat));
        }
        R.rect(gx - 27.f, sy - 1.2f, 54.f, 1.8f,
               withAlpha(accent, 0.28f + 0.36f * heat + 0.24f * pulse));
        R.rect(gx - 12.f, sy - 2.2f, 24.f, 1.2f,
               withAlpha(ivory, 0.18f + 0.42f * heat));
        R.rect(gx - 27.f, sy - 3.6f, 3.f, 3.f,
               withAlpha(accent, 0.36f + 0.40f * pulse));
        R.rect(gx + 24.f, sy - 3.6f, 3.f, 3.f,
               withAlpha(accent, 0.36f + 0.40f * pulse));

        // Idle wisps keep the vent obviously alive between eruptions.
        if (strength <= 0.f && charge <= 0.f) {
            for (int i = 0; i < 3; ++i) {
                const float rise = std::fmod(worldTime * 0.62f +
                                             static_cast<float>(i) / 3.f +
                                             p.actionPhase * 0.05f, 1.f);
                const float px = gx + std::sin(worldTime * 2.4f +
                                               static_cast<float>(i) * 2.2f) *
                                       (3.f + 6.f * rise);
                const float py = sy - 3.f - rise * 34.f;
                const float size = 2.4f * (1.f - 0.35f * rise);
                R.rect(px - size * 0.5f, py - size * 0.5f, size, size,
                       withAlpha(accent, 0.34f * (1.f - rise)));
            }
        }

        // Charge telegraph: closing ring ticks and rising motes.
        if (charge > 0.f) {
            const float glow = 0.35f + 0.65f * charge;
            R.rect(gx - 28.f, sy - 5.f, 56.f, 5.f,
                   withAlpha(accent, 0.16f * glow));
            R.rect(gx - 22.f, sy - 2.2f, 44.f, 2.2f,
                   withAlpha(accent, 0.48f * glow));
            const float ringHalf = 11.f + (1.f - charge) * 19.f;
            R.rect(gx - ringHalf - 2.f, sy - 12.f, 4.f, 3.f,
                   withAlpha(accent, 0.60f * charge + 0.12f));
            R.rect(gx + ringHalf - 2.f, sy - 12.f, 4.f, 3.f,
                   withAlpha(accent, 0.60f * charge + 0.12f));
            for (int i = 0; i < 9; ++i) {
                const float rise = std::fmod(
                    worldTime * (0.85f + 0.62f * charge) +
                        static_cast<float>(i) / 9.f + p.actionPhase * 0.13f, 1.f);
                const float px = gx + std::sin(static_cast<float>(i) * 2.1f +
                                                worldTime * 3.2f + rise * 5.f) *
                                       (7.f + 13.f * rise);
                const float py = sy - 2.f - rise * (26.f + 76.f * charge);
                const float size = 2.3f + 3.2f * charge * (1.f - rise * 0.35f);
                R.rect(px - size * 0.5f, py - size * 0.5f, size, size,
                       withAlpha(mixColor(accent, ivory, 0.38f),
                                 (0.32f + 0.58f * charge) *
                                     (1.f - rise * 0.55f)));
            }
        }

        // Erupted updraft: a tapered sheath with sinuous vertical ribbons,
        // fast pressure rings, rising chevrons and bright streaks.
        if (strength > 0.f) {
            const float alive = std::clamp(strength, 0.f, 1.f);
            const float columnHeight = 178.f * (0.76f + 0.24f * alive);
            for (int i = 0; i < 4; ++i) {
                const float t = (static_cast<float>(i) + 0.5f) / 4.f;
                const float halfWidth = (30.f - 8.f * t) *
                                        (0.85f + 0.15f * alive);
                const float sliceH = columnHeight / 4.f + 2.f;
                R.rect(gx - halfWidth, sy - t * columnHeight - sliceH * 0.5f,
                       halfWidth * 2.f, sliceH,
                       withAlpha(accent, (0.10f - 0.028f * t) * alive));
            }
            for (int r = 0; r < 5; ++r) {
                const float lane = -18.f + r * 9.f;
                const float phase = p.actionPhase + r * 1.37f;
                const float baseWidth = 3.6f + (r % 2) * 2.4f;
                const Color tone = mixColor(accent, ivory,
                                            r % 2 == 0 ? 0.58f : 0.22f);
                constexpr int segments = 6;
                const float segmentH = columnHeight / segments;
                for (int s = 0; s < segments; ++s) {
                    const float t = (static_cast<float>(s) + 0.5f) / segments;
                    const float sway = std::sin(worldTime * 12.5f + t * 8.5f +
                                                phase) *
                                       (3.5f + 11.f * t) * alive;
                    const float width = baseWidth * (1.f - 0.5f * t) *
                                        (0.8f + 0.2f * strength);
                    const float x = gx + lane * (0.55f + 0.55f * t) + sway;
                    const float y = sy - t * columnHeight;
                    R.rect(x - width * 0.5f, y - segmentH * 0.5f - 1.f,
                           width, segmentH + 2.f,
                           withAlpha(tone, (0.38f - 0.22f * t) * alive));
                }
            }
            for (int i = 0; i < 10; ++i) {
                const float rise = std::fmod(worldTime * 1.75f +
                                             static_cast<float>(i) / 10.f, 1.f);
                const float halfWidth = (21.f + 4.f * std::sin(
                                             worldTime * 9.f + i * 1.7f +
                                             p.actionPhase)) *
                                        (1.f - 0.38f * rise) * alive;
                const float y = sy - 4.f - rise * (columnHeight - 8.f);
                R.rect(gx - halfWidth, y, halfWidth * 2.f, 2.f,
                       withAlpha(i % 2 == 0 ? accent : ivory,
                                 (0.32f - 0.22f * rise) * alive));
            }
            for (int i = 0; i < 4; ++i) {
                const float rise = std::fmod(worldTime * 1.4f +
                                             static_cast<float>(i) / 4.f +
                                             p.actionPhase * 0.07f, 1.f);
                const float y = sy - 18.f - rise * (columnHeight * 0.8f);
                const float alpha = 0.72f * alive * (1.f - rise * 0.7f);
                for (int k = 0; k < 4; ++k) {
                    const float armX = 4.f + k * 4.f;
                    const float armY = y + k * 3.4f;
                    const float size = 4.2f - k * 0.35f;
                    R.rect(gx - armX - size * 0.5f, armY, size, size * 0.8f,
                           withAlpha(ivory, alpha));
                    R.rect(gx + armX - size * 0.5f, armY, size, size * 0.8f,
                           withAlpha(ivory, alpha));
                }
            }
            for (int i = 0; i < 12; ++i) {
                const float rise = std::fmod(worldTime * 2.35f +
                                             static_cast<float>(i) * 0.097f +
                                             p.actionPhase * 0.09f, 1.f);
                const float px = gx + std::sin(static_cast<float>(i) * 1.9f +
                                                worldTime * 4.8f + rise * 7.f) *
                                       (9.f + 11.f * (1.f - rise));
                const float py = sy - rise * (columnHeight + 15.f);
                const float streakH = 9.f + 9.f * (1.f - rise);
                R.rect(px - 1.4f, py - streakH * 0.5f, 2.8f, streakH,
                       withAlpha(ivory, 0.74f * alive *
                                         (1.f - rise * 0.62f)));
            }
            const float topY = sy - columnHeight;
            R.rect(gx - 24.f, topY - 2.f, 48.f, 2.4f,
                   withAlpha(accent, 0.34f * alive));
            R.rect(gx - 15.f, topY - 6.5f, 30.f, 2.6f,
                   withAlpha(ivory, 0.40f * alive));
            R.rect(gx - 6.f, topY - 10.5f, 12.f, 2.4f,
                   withAlpha(accent, 0.34f * alive));
            R.rect(gx - 25.f, sy - 4.5f, 50.f, 3.2f,
                   withAlpha(ivory, 0.26f * alive));
            const float flash = std::clamp(p.actionFlash, 0.f, 1.f);
            if (flash > 0.f)
                R.rect(gx - 30.f, sy - 5.f, 60.f, 5.f,
                       withAlpha(ivory, 0.55f * flash));
        }
        return;
    }

    if (p.action == PlatformAction::FAN) {
        const float gx = sx + p.w * 0.5f;
        const float charge = platformFanCharge(p);
        const float strength = platformFanStrength(p);
        const float heat = std::max(charge, strength);
        const float pulse = 0.5f + 0.5f * std::sin(worldTime * 7.f + p.actionPhase);

        // Flush updraft grille and spinning brass rotor.
        R.rect(gx - 27.f, sy + 0.8f, 54.f, 3.4f, withAlpha(shade, 0.74f));
        R.rect(gx - 22.f, sy + 1.1f, 44.f, 1.8f,
               withAlpha(accent, 0.32f + 0.36f * heat + 0.14f * pulse));
        R.rect(gx - 27.f, sy - 1.0f, 54.f, 1.6f,
               withAlpha(accent, 0.18f + 0.38f * heat));
        R.rect(gx - 27.f, sy - 2.8f, 3.4f, 3.4f,
               withAlpha(brass, 0.65f + 0.25f * pulse));
        R.rect(gx + 23.6f, sy - 2.8f, 3.4f, 3.4f,
               withAlpha(brass, 0.65f + 0.25f * pulse));

        const float spin = worldTime * (2.2f + 12.5f * heat) + p.actionPhase;
        R.setLocalRotation(gx, sy - 9.f, spin);
        R.rect(gx - 13.f, sy - 11.4f, 26.f, 4.8f, withAlpha(brass, 0.92f));
        R.rect(gx - 11.4f, sy - 13.f, 22.8f, 8.f, withAlpha(darkMetal, 0.55f));
        R.rect(gx - 4.8f, sy - 21.f, 9.6f, 24.f, withAlpha(brass, 0.92f));
        R.rect(gx - 2.2f, sy - 18.f, 4.4f, 18.f, withAlpha(accent, 0.86f));
        R.clearLocalRotation();
        R.rect(gx - 4.4f, sy - 13.4f, 8.8f, 8.8f, darkMetal);
        R.rect(gx - 2.8f, sy - 11.8f, 5.6f, 5.6f, withAlpha(ivory, 0.88f));

        if (strength > 0.f) {
            const float alive = strength;
            const float columnHeight = 242.f * (0.52f + 0.48f * alive);
            for (int i = 0; i < 3; ++i) {
                const float halfWidth = 31.f - static_cast<float>(i) * 6.f;
                R.rect(gx - halfWidth, sy - columnHeight, halfWidth * 2.f,
                       columnHeight, withAlpha(accent, 0.032f * alive));
            }
            for (int i = 0; i < 9; ++i) {
                const float rise = std::fmod(
                    worldTime * (1.25f + 0.55f * alive) +
                        static_cast<float>(i) / 9.f + p.actionPhase * 0.05f, 1.f);
                const float px = gx + std::sin(static_cast<float>(i) * 1.7f +
                                               worldTime * 2.8f + rise * 4.2f) *
                                       (10.f + 12.f * (1.f - rise));
                const float py = sy - 4.f - rise * columnHeight;
                const float streakH = 9.f + 11.f * (1.f - rise);
                R.rect(px - 1.2f, py - streakH, 2.4f, streakH,
                       withAlpha(i % 2 == 0 ? ivory : accent,
                                 0.40f * alive * (1.f - rise * 0.55f)));
            }
            for (int i = 0; i < 4; ++i) {
                const float rise = std::fmod(worldTime * 1.05f +
                                             static_cast<float>(i) / 4.f +
                                             p.actionPhase * 0.05f, 1.f);
                const float y = sy - 18.f - rise * (columnHeight - 26.f);
                const float alpha = 0.55f * alive * (1.f - rise * 0.72f);
                R.rect(gx - 10.f, y, 7.f, 2.2f, withAlpha(accent, alpha));
                R.rect(gx + 3.f, y, 7.f, 2.2f, withAlpha(accent, alpha));
                R.rect(gx - 6.f, y - 3.2f, 12.f, 2.2f, withAlpha(ivory, alpha * 0.82f));
                R.rect(gx - 3.f, y - 6.4f, 6.f, 2.2f, withAlpha(accent, alpha * 0.9f));
            }
            R.rect(gx - 22.f, sy - columnHeight, 44.f, 2.2f,
                   withAlpha(accent, 0.42f * alive));
            R.rect(gx - 12.f, sy - columnHeight - 4.f, 24.f, 2.f,
                   withAlpha(ivory, 0.34f * alive));
            R.rect(gx - 5.f, sy - columnHeight - 8.f, 10.f, 2.f,
                   withAlpha(accent, 0.30f * alive));
        } else if (charge > 0.f) {
            for (int i = 0; i < 6; ++i) {
                const float rise = std::fmod(worldTime * 0.95f +
                                             static_cast<float>(i) / 6.f +
                                             p.actionPhase * 0.04f, 1.f);
                const float px = gx + std::sin(static_cast<float>(i) * 2.1f +
                                               worldTime * 2.4f) *
                                       (5.f + 10.f * rise);
                const float py = sy - 3.f - rise * 42.f;
                R.rect(px - 1.5f, py - 1.5f, 3.f, 3.f,
                       withAlpha(accent, (0.24f + 0.48f * charge) * (1.f - rise)));
            }
        }
        if (p.actionFlash > 0.f)
            R.rect(gx - 28.f, sy - 4.f, 56.f, 3.2f,
                   withAlpha(ivory, 0.45f * std::clamp(p.actionFlash, 0.f, 1.f)));
        return;
    }

    if (p.action == PlatformAction::SPIKES) {
        const float gx = sx + p.w * 0.5f;
        const float halfStrip = std::min(38.f, p.w * 0.28f);
        const float extend = platformSpikeExtend(p);
        const float warn = platformSpikeWarning(p);
        const float pulse = 0.5f + 0.5f * std::sin(worldTime * 22.f + p.actionPhase);

        R.rect(gx - halfStrip - 4.f, sy + 1.8f, (halfStrip + 4.f) * 2.f, 2.2f,
               withAlpha(darkMetal, 0.92f));
        R.rect(gx - halfStrip - 2.f, sy + 2.2f, (halfStrip + 2.f) * 2.f, 1.2f,
               withAlpha(brass, 0.55f));
        R.rect(gx - halfStrip - 4.f, sy - 1.2f, 4.f, 4.f,
               withAlpha(brass, 0.82f));
        R.rect(gx + halfStrip, sy - 1.2f, 4.f, 4.f,
               withAlpha(brass, 0.82f));

        for (int i = 0; i < 7; ++i) {
            const float hx = gx - halfStrip +
                             static_cast<float>(i) * (halfStrip * 2.f / 6.f);
            const float baseScreen = sy + 0.8f;
            R.rect(hx - 2.6f, sy + 0.8f, 5.2f, 1.8f, withAlpha(shade, 0.88f));
            if (warn > 0.f && extend <= 0.f) {
                R.rect(hx - 3.4f, sy + 0.2f, 6.8f, 2.4f,
                       withAlpha(hot, 0.18f + 0.68f * warn * pulse));
                R.rect(hx - 1.2f, sy - 2.f - 3.f * warn * pulse, 2.4f, 3.6f,
                       withAlpha(accent, 0.35f + 0.45f * warn));
            }
            if (extend > 0.02f) {
                const float spikeH = 16.f * extend;
                R.rect(hx - 2.6f, baseScreen - spikeH * 0.62f, 5.2f,
                       spikeH * 0.62f + 1.f, steel);
                R.rect(hx - 1.8f, baseScreen - spikeH * 0.86f, 3.6f,
                       spikeH * 0.86f + 1.f, ivory);
                R.rect(hx - 1.0f, baseScreen - spikeH, 2.0f, spikeH + 1.f,
                       withAlpha(ivory, 0.96f));
                R.rect(hx - 3.6f, baseScreen - spikeH - 2.f, 7.2f, 2.2f,
                       withAlpha(accent, 0.42f * extend));
            }
        }
        if (warn > 0.f && extend <= 0.f)
            R.rect(gx - halfStrip, sy + 1.2f, halfStrip * 2.f, 2.2f,
                   withAlpha(hot, (0.14f + 0.42f * warn * pulse)));
        if (p.actionFlash > 0.f) {
            const float flash = std::clamp(p.actionFlash, 0.f, 1.f);
            for (int i = 0; i < 6; ++i) {
                const float side = i % 2 == 0 ? 1.f : -1.f;
                const float dx = side * (halfStrip - 4.f) +
                                 side * 7.f * (1.f - flash);
                R.rect(gx + dx - 1.6f, sy - 6.f - static_cast<float>(i % 3) * 4.f,
                       3.2f, 3.2f, withAlpha(ivory, 0.8f * flash));
            }
        }
        return;
    }

    if (p.action == PlatformAction::CRUSHER) {
        const float gx = sx + p.w * 0.5f;
        const float charge = platformCrusherCharge(p);
        const float drop = platformCrusherDrop(p);
        const float headHalf = std::min(30.f, p.w * 0.20f);
        const float headH = 26.f;
        const float bottomOffset = 20.f + (1.f - drop) * 128.f;
        const float headBottomY = SY(p.y + bottomOffset);
        const float headTopY = headBottomY - headH;
        const float railTopY = SY(p.y + 206.f);
        const float shake = std::sin(worldTime * 52.f + p.actionPhase) *
                            charge * 1.3f;
        const float drawX = gx + shake;
        const float pulse = 0.5f + 0.5f * std::sin(worldTime * 19.f + p.actionPhase);

        // Ceiling mount and guide rails make the crushing column readable.
        R.rect(gx - 24.f, railTopY - 7.f, 48.f, 8.f, darkMetal);
        R.rect(gx - 19.f, railTopY - 3.4f, 38.f, 2.f,
               withAlpha(accent, 0.42f + 0.22f * charge));
        R.rect(gx - 5.f, railTopY - 13.f, 10.f, 7.f, brass);
        R.rect(gx - 2.f, railTopY - 16.f, 4.f, 4.f,
               withAlpha(accent, 0.55f + 0.35f * pulse));
        R.rect(gx - headHalf - 4.f, railTopY, 2.f, headTopY - railTopY,
               withAlpha(steel, 0.26f));
        R.rect(gx + headHalf + 2.f, railTopY, 2.f, headTopY - railTopY,
               withAlpha(steel, 0.26f));

        // Piston shaft.
        R.rect(gx - 5.f, railTopY, 10.f, headTopY - railTopY + 2.f,
               withAlpha(darkMetal, 0.95f));
        R.rect(gx - 3.f, railTopY, 2.4f, headTopY - railTopY + 2.f,
               withAlpha(brass, 0.64f));
        R.rect(gx + 1.f, railTopY, 1.6f, headTopY - railTopY + 2.f,
               withAlpha(steel, 0.46f));
        for (float y = railTopY + 12.f; y < headTopY - 3.f; y += 18.f)
            R.rect(gx - 7.f, y, 14.f, 2.f, withAlpha(shade, 0.62f));

        // Heavy head with warning eye and three teeth.
        R.rect(drawX - headHalf, headTopY, headHalf * 2.f, headH, darkMetal);
        R.rect(drawX - headHalf + 3.f, headTopY + 3.f, headHalf * 2.f - 6.f,
               18.f, mixColor(darkMetal, steel, 0.48f));
        R.rect(drawX - headHalf + 4.f, headTopY + 4.f, headHalf * 2.f - 8.f,
               2.4f, withAlpha(brass, 0.82f));
        R.rect(drawX - headHalf + 4.f, headTopY + 19.f, headHalf * 2.f - 8.f,
               2.4f, withAlpha(brass, 0.82f));
        const float eye = drop > 0.80f ? 1.f : 0.32f + 0.68f * charge * pulse;
        R.rect(drawX - 9.f, headTopY + 9.f, 18.f, 6.f,
               withAlpha(hot, 0.26f + 0.64f * eye));
        R.rect(drawX - 5.f, headTopY + 11.f, 10.f, 2.4f,
               withAlpha(ivory, 0.42f + 0.48f * eye));
        for (int i = 0; i < 3; ++i) {
            const float toothX = drawX - headHalf + 8.f +
                                 static_cast<float>(i) * (headHalf * 2.f - 16.f) / 2.f;
            R.rect(toothX - 3.4f, headBottomY - 1.f, 6.8f, 5.f, brass);
            R.rect(toothX - 1.8f, headBottomY + 3.4f, 3.6f, 2.2f, ivory);
        }

        if (charge > 0.f) {
            const float w = headHalf * (0.55f + 0.45f * charge);
            R.rect(gx - w, sy - 2.2f, w * 2.f, 3.2f,
                   withAlpha(hot, 0.12f + 0.36f * charge * pulse));
            R.rect(gx - w * 0.68f, sy - 4.8f, w * 1.36f, 1.8f,
                   withAlpha(accent, 0.16f + 0.36f * charge));
        }
        if (p.actionFlash > 0.f) {
            const float flash = std::clamp(p.actionFlash, 0.f, 1.f);
            for (int i = 0; i < 7; ++i) {
                const float angle = static_cast<float>(i) * 0.9f;
                const float radius = 14.f + 24.f * (1.f - flash);
                R.rect(gx + std::cos(angle) * radius * 1.35f - 1.8f,
                       sy - 2.f - std::sin(angle) * radius * 0.55f - 1.8f,
                       3.6f, 3.6f, withAlpha(i % 2 == 0 ? ivory : accent,
                                            0.8f * flash));
            }
        }
        return;
    }

    if (p.action == PlatformAction::ORBITER) {
        const float gx = sx + p.w * 0.5f;
        const float radius = std::min(78.f, p.w * 0.33f);
        const float pulse = 0.5f + 0.5f * std::sin(worldTime * 5.f + p.actionPhase);

        for (int i = 0; i < 20; ++i) {
            const float a = static_cast<float>(i) * (2.f * PI_F / 20.f);
            const float px = gx + std::cos(a) * radius;
            const float py = SY(p.y + 42.f + std::sin(a) * 16.f);
            const float size = i % 3 == 0 ? 2.8f : 2.f;
            R.rect(px - size * 0.5f, py - size * 0.5f, size, size,
                   withAlpha(accent, i % 3 == 0 ? 0.30f : 0.16f));
        }
        R.rect(gx - 16.f, sy + 0.6f, 32.f, 3.4f, withAlpha(shade, 0.74f));
        R.rect(gx - 11.f, sy + 1.0f, 22.f, 1.8f,
               withAlpha(accent, 0.36f + 0.34f * pulse));
        R.rect(gx - 4.f, sy - 2.2f, 8.f, 3.2f, withAlpha(brass, 0.82f));

        float ox = 0.f, oy = 0.f;
        platformOrbiterPos(p, ox, oy);
        const float osx = ox - camX;
        const float osy = SY(oy);
        const float orbit = worldTime * 1.7f + p.actionPhase;
        for (int i = 1; i <= 4; ++i) {
            const float a = orbit - static_cast<float>(i) * 0.17f;
            const float tx = p.x + p.w * 0.5f + std::cos(a) * radius - camX;
            const float ty = SY(p.y + 42.f + std::sin(a) * 16.f);
            const float size = 10.f - static_cast<float>(i) * 1.8f;
            R.rect(tx - size * 0.5f, ty - size * 0.5f, size, size,
                   withAlpha(accent, 0.28f - static_cast<float>(i) * 0.05f));
        }
        drawCycleOrb(R, osx, osy, 8.5f, mixColor(ivory, accent, 0.35f),
                     withAlpha(hot, 0.75f));
        R.rect(osx - 2.4f, osy - 2.4f, 4.8f, 4.8f, withAlpha(ivory, 0.94f));
        for (int k = 0; k < 3; ++k) {
            const float a = worldTime * 4.6f + p.actionPhase +
                            static_cast<float>(k) * (2.f * PI_F / 3.f);
            R.rect(osx + std::cos(a) * 13.f - 1.5f,
                   osy + std::sin(a) * 13.f - 1.5f, 3.f, 3.f,
                   withAlpha(brass, 0.88f));
        }
        if (p.actionFlash > 0.f) {
            const float flash = std::clamp(p.actionFlash, 0.f, 1.f);
            for (int i = 0; i < 6; ++i) {
                const float a = static_cast<float>(i) * (PI_F / 3.f) + orbit;
                const float r = 18.f + 10.f * (1.f - flash);
                R.rect(osx + std::cos(a) * r - 2.f, osy + std::sin(a) * r - 2.f,
                       4.f, 4.f, withAlpha(ivory, 0.82f * flash));
            }
        }
        return;
    }

    if (p.action == PlatformAction::PENDULUM) {
        const float gx = sx + p.w * 0.5f;
        const float charge = platformPendulumCharge(p);
        const float strength = platformPendulumStrength(p);
        const float heat = std::max(charge, strength);
        const float pulse = 0.5f + 0.5f * std::sin(
            worldTime * (strength > 0.f ? 24.f : 7.f) + p.actionPhase);
        float bobWx = 0.f, bobWy = 0.f, armAngle = 0.f;
        platformPendulumPos(p, bobWx, bobWy, armAngle);
        const float pivotX = gx;
        const float pivotY = SY(p.y + 186.f);
        const float bobX = bobWx - camX;
        const float bobY = SY(bobWy);
        const float side = p.actionLeft ? 1.f : -1.f;

        // Flush socket on the walkable slab.
        R.rect(gx - 26.f, sy + 0.7f, 52.f, 3.4f, withAlpha(shade, 0.74f));
        R.rect(gx - 20.f, sy + 1.1f, 40.f, 1.8f,
               withAlpha(accent, 0.30f + 0.42f * heat));
        R.rect(gx - 26.f, sy - 1.2f, 4.f, 3.2f,
               withAlpha(brass, 0.72f + 0.2f * pulse));
        R.rect(gx + 22.f, sy - 1.2f, 4.f, 3.2f,
               withAlpha(brass, 0.72f + 0.2f * pulse));

        // Overhead gantry that anchors the swinging arm.
        R.rect(gx - 24.f, pivotY - 9.f, 48.f, 9.f, darkMetal);
        R.rect(gx - 19.f, pivotY - 5.f, 38.f, 2.2f,
               withAlpha(accent, 0.40f + 0.38f * heat));
        R.rect(gx - 5.f, pivotY - 14.f, 10.f, 6.f, brass);
        R.rect(gx - 2.f, pivotY - 17.f, 4.f, 4.f,
               withAlpha(accent, 0.52f + 0.40f * pulse));

        // Dotted arc telegraphs the full sweep path while winding up.
        if (heat > 0.05f) {
            constexpr float amplitude = 0.92f;
            for (int i = 0; i <= 10; ++i) {
                const float t = static_cast<float>(i) / 10.f;
                const float testAngle = side * amplitude * (1.f - 2.f * t);
                const float tx = gx + std::sin(testAngle) * 140.f;
                const float ty = SY(p.y + 186.f - std::cos(testAngle) * 140.f);
                const float dotSize = 2.2f + 1.6f * heat;
                R.rect(tx - dotSize * 0.5f, ty - dotSize * 0.5f,
                       dotSize, dotSize,
                       withAlpha(i % 2 == 0 ? hot : accent,
                                 0.16f * heat + 0.24f * heat * pulse));
            }
        }

        // Pivot hub and chain arm sampled from anchor to bob.
        drawCycleOrb(R, pivotX, pivotY, 6.5f,
                     mixColor(brass, accent, 0.35f),
                     withAlpha(accent, 0.46f + 0.34f * heat));
        R.rect(pivotX - 2.2f, pivotY - 2.2f, 4.4f, 4.4f,
               withAlpha(ivory, 0.8f));
        constexpr int armSegments = 10;
        for (int i = 1; i <= armSegments; ++i) {
            const float t = static_cast<float>(i) / armSegments;
            const float ax = pivotX + (bobX - pivotX) * t;
            const float ay = pivotY + (bobY - pivotY) * t;
            const float link = i % 2 == 0 ? 4.4f : 3.4f;
            R.rect(ax - link * 0.5f, ay - link * 0.5f, link, link,
                   withAlpha(i % 2 == 0 ? brass : darkMetal, 0.88f));
            if (i % 3 == 0)
                R.rect(ax - 1.f, ay - 1.f, 2.f, 2.f,
                       withAlpha(accent, 0.55f + 0.3f * heat));
        }

        // Motion ghosts trailing the bob during the active sweep.
        if (strength > 0.f) {
            for (int i = 1; i <= 4; ++i) {
                const float trailAngle =
                    armAngle + side * 0.10f * static_cast<float>(i);
                const float tx = gx + std::sin(trailAngle) * 140.f;
                const float ty = SY(p.y + 186.f - std::cos(trailAngle) * 140.f);
                const float ghost = 20.f - static_cast<float>(i) * 2.6f;
                R.rect(tx - ghost * 0.5f, ty - ghost * 0.5f, ghost, ghost,
                       withAlpha(hot, 0.20f * strength *
                                         (1.f - static_cast<float>(i) * 0.2f)));
            }
        }

        // Spiked brass bob.
        drawCycleOrb(R, bobX, bobY, 12.f + 1.6f * heat,
                     mixColor(brass, darkMetal, 0.34f),
                     withAlpha(hot, 0.5f + 0.4f * heat));
        R.rect(bobX - 5.f, bobY - 5.f, 10.f, 10.f,
               mixColor(accent, ivory, 0.35f));
        R.rect(bobX - 2.6f, bobY - 2.6f, 5.2f, 5.2f,
               withAlpha(hot, 0.85f + 0.15f * pulse));
        const float toothSpin =
            worldTime * (2.2f + 9.f * strength) + p.actionPhase;
        for (int i = 0; i < 6; ++i) {
            const float a = toothSpin + static_cast<float>(i) * (PI_F / 3.f);
            const float toothX = bobX + std::cos(a) * (15.5f + 2.f * heat);
            const float toothY = bobY + std::sin(a) * (15.5f + 2.f * heat);
            R.rect(toothX - 2.4f, toothY - 2.4f, 4.8f, 4.8f,
                   withAlpha(i % 2 == 0 ? ivory : brass, 0.88f));
        }

        if (charge > 0.f) {
            for (int i = 0; i < 6; ++i) {
                const float rise = std::fmod(
                    worldTime * (1.1f + 0.9f * charge) +
                        static_cast<float>(i) / 6.f + p.actionPhase * 0.05f,
                    1.f);
                const float px = gx + std::sin(static_cast<float>(i) * 2.2f +
                                               worldTime * 3.f) *
                                           (14.f + 8.f * rise);
                const float py = pivotY + 10.f + rise * 44.f;
                R.rect(px - 1.5f, py - 1.5f, 3.f, 3.f,
                       withAlpha(hot, (0.28f + 0.55f * charge) * (1.f - rise)));
            }
            R.rect(pivotX - 17.f, pivotY - 24.f, 34.f, 3.f,
                   withAlpha(hot, 0.20f + 0.52f * charge * pulse));
        }
        if (p.actionFlash > 0.f) {
            const float flash = std::clamp(p.actionFlash, 0.f, 1.f);
            for (int i = 0; i < 8; ++i) {
                const float a = static_cast<float>(i) * (PI_F / 4.f) + armAngle;
                const float radius = 18.f + 18.f * (1.f - flash);
                R.rect(bobX + std::cos(a) * radius - 2.f,
                       bobY + std::sin(a) * radius - 2.f,
                       4.f, 4.f, withAlpha(ivory, 0.82f * flash));
            }
        }
        return;
    }

    if (p.action == PlatformAction::VORTEX) {
        const float gx = sx + p.w * 0.5f;
        const float charge = platformVortexCharge(p);
        const float strength = platformVortexStrength(p);
        const float heat = std::max(charge, strength);
        const float pulse = 0.5f + 0.5f * std::sin(
            worldTime * (strength > 0.f ? 13.f : 5.5f) + p.actionPhase);
        float coreWx = 0.f, coreWy = 0.f;
        platformVortexCore(p, coreWx, coreWy);
        const float coreX = coreWx - camX;
        const float coreY = SY(coreWy);
        const Color violet = mixColor({0.46f, 0.26f, 0.95f, 1.f}, accent, 0.30f);
        const Color deep{0.045f, 0.015f, 0.12f, 1.f};

        // Flush rune ring embedded in the walkable slab.
        R.rect(gx - 30.f, sy + 0.7f, 60.f, 3.4f, withAlpha(shade, 0.78f));
        R.rect(gx - 24.f, sy + 1.1f, 48.f, 1.8f,
               withAlpha(violet, 0.32f + 0.46f * heat));
        R.rect(gx - 30.f, sy - 1.2f, 4.f, 3.2f, withAlpha(brass, 0.72f));
        R.rect(gx + 26.f, sy - 1.2f, 4.f, 3.2f, withAlpha(brass, 0.72f));
        for (int i = 0; i < 5; ++i) {
            const float tickX = gx - 20.f + static_cast<float>(i) * 10.f;
            R.rect(tickX - 1.f, sy + 0.8f, 2.f, 3.f,
                   withAlpha(violet, 0.35f + 0.5f * heat));
        }

        // Pull-field rings contract toward the core during charge and keep
        // orbiting while active, showing the gravity well's reach.
        const float fieldAlpha = charge > 0.f ? 0.20f + 0.30f * charge
                                              : 0.15f + 0.30f * strength;
        if (heat > 0.03f) {
            for (int ring = 0; ring < 3; ++ring) {
                const float phaseOffset = static_cast<float>(ring) / 3.f;
                const float t = std::fmod(
                    worldTime * (0.75f + 1.1f * heat) + phaseOffset +
                        p.actionPhase * 0.06f, 1.f);
                const bool contracting = charge > 0.f || strength <= 0.f;
                const float rx = contracting ? 170.f * (1.f - 0.78f * t)
                                             : 42.f + 128.f * (1.f - t);
                const float ry = rx * 0.34f;
                const int dots = ring == 0 ? 20 : 14;
                for (int i = 0; i < dots; ++i) {
                    const float a =
                        static_cast<float>(i) * (2.f * PI_F / dots) +
                        worldTime * (0.8f + 2.6f * heat) *
                            (ring % 2 == 0 ? 1.f : -1.f);
                    const float px = coreX + std::cos(a) * rx;
                    const float py = coreY + std::sin(a) * ry;
                    const float dotSize = 2.2f + 1.6f * heat;
                    R.rect(px - dotSize * 0.5f, py - dotSize * 0.5f,
                           dotSize, dotSize,
                           withAlpha(ring == 0 ? violet : hot,
                                     fieldAlpha * (1.f - 0.55f * t)));
                }
            }
        }

        // Spiral arms wind inward toward the dark core.
        for (int i = 0; i < 22; ++i) {
            const float t = static_cast<float>(i) / 22.f;
            const float spin =
                worldTime * (0.6f + 3.6f * heat) * (1.f + t * 1.4f);
            const float a = spin + static_cast<float>(i) * 0.72f + p.actionPhase;
            const float radius = (10.f + 54.f * heat) * (1.f - 0.72f * t);
            const float px = coreX + std::cos(a) * radius;
            const float py = coreY + std::sin(a) * radius * 0.52f;
            const float dotSize = 3.5f - 1.9f * t;
            R.rect(px - dotSize * 0.5f, py - dotSize * 0.5f,
                   dotSize, dotSize,
                   withAlpha(i % 3 == 0 ? hot : (i % 3 == 1 ? violet : accent),
                             (0.26f + 0.50f * heat) * (1.f - 0.42f * t)));
        }

        // Core orb with a dark pupil and rotating rune cross.
        const float coreRadius = 8.f + 4.5f * heat;
        drawCycleOrb(R, coreX, coreY, coreRadius,
                     mixColor(deep, violet, 0.42f + 0.18f * pulse),
                     withAlpha(violet, 0.48f + 0.42f * heat));
        R.rect(coreX - 4.2f, coreY - 4.2f, 8.4f, 8.4f,
               {0.015f, 0.008f, 0.045f, 0.96f});
        R.rect(coreX - 2.f, coreY - 2.f, 4.f, 4.f,
               withAlpha(ivory, 0.55f + 0.4f * pulse));
        const float runeSpin = worldTime * (1.6f + 5.5f * heat) + p.actionPhase;
        R.setLocalRotation(coreX, coreY, runeSpin);
        R.rect(coreX - 13.f - 3.f * heat, coreY - 1.4f,
               26.f + 6.f * heat, 2.8f,
               withAlpha(violet, 0.42f + 0.38f * heat));
        R.rect(coreX - 1.4f, coreY - 13.f - 3.f * heat,
               2.8f, 26.f + 6.f * heat,
               withAlpha(accent, 0.42f + 0.38f * heat));
        R.clearLocalRotation();

        // Inward streaks while the well is actively pulling.
        if (strength > 0.f) {
            for (int i = 0; i < 10; ++i) {
                const float t = std::fmod(
                    worldTime * (1.5f + 0.7f * static_cast<float>(i % 3)) +
                        static_cast<float>(i) * 0.37f + p.actionPhase * 0.1f,
                    1.f);
                const float a = static_cast<float>(i) * 1.93f +
                                worldTime * 0.8f;
                const float outer = 92.f * (1.f - 0.86f * t);
                const float inner = std::max(4.f, outer - 16.f * strength);
                const float px = coreX + std::cos(a) * outer;
                const float py = coreY + std::sin(a) * outer * 0.55f;
                const float qx = coreX + std::cos(a) * inner;
                const float qy = coreY + std::sin(a) * inner * 0.55f;
                R.rect((px + qx) * 0.5f - 1.3f, (py + qy) * 0.5f - 1.3f,
                       2.6f, 2.6f,
                       withAlpha(ivory, 0.64f * strength * (1.f - 0.45f * t)));
            }
        }
        if (p.actionFlash > 0.f) {
            const float flash = std::clamp(p.actionFlash, 0.f, 1.f);
            for (int i = 0; i < 8; ++i) {
                const float a = static_cast<float>(i) * (PI_F / 4.f) + runeSpin;
                const float radius = 16.f + 22.f * (1.f - flash);
                R.rect(coreX + std::cos(a) * radius - 2.f,
                       coreY + std::sin(a) * radius * 0.62f - 2.f,
                       4.f, 4.f,
                       withAlpha(i % 2 == 0 ? ivory : violet, 0.82f * flash));
            }
        }
        return;
    }

    if (p.action != PlatformAction::TURRET) return;
    const float turretWorldX = platformTurretX(p);
    const float tx = turretWorldX - camX;
    const float baseY = sy;
    const float charge = p.actionState == 1
        ? std::clamp(p.actionTimer / 0.68f, 0.f, 1.f) : 0.f;
    const float aimDir = pl.x >= turretWorldX ? 1.f : -1.f;
    const float idlePulse = 0.62f + 0.38f *
        std::sin(worldTime * 3.2f + p.actionPhase);
    const float chargePulse = 0.55f + 0.45f *
        std::sin(worldTime * 22.f + p.actionPhase);
    const Color eye = charge > 0.f ? mixColor(accent, hot, charge) : accent;
    const float muzzleTipX = tx + aimDir * 18.f;
    const float muzzleTipY = baseY - 20.5f;

    // Rune socket and armored pedestal anchored on the platform edge.
    R.rect(tx - 17.f, baseY + 0.8f, 34.f, 2.4f, withAlpha(shade, 0.55f));
    R.rect(tx - 13.f, baseY + 1.2f, 26.f, 1.4f,
           withAlpha(eye, 0.42f + 0.40f * charge));
    R.rect(tx - 16.f, baseY - 6.f, 32.f, 4.f,
           withAlpha(accent, 0.08f + 0.10f * idlePulse));
    R.rect(tx - 11.f, baseY - 6.f, 22.f, 6.f, darkMetal);
    R.rect(tx - 8.f, baseY - 11.f, 16.f, 5.f, brass);
    R.rect(tx - 5.f, baseY - 15.f, 10.f, 4.f, darkMetal);
    if (charge > 0.f) {
        R.rect(tx - 21.f, baseY - 24.f, 42.f, 29.f,
               withAlpha(hot, 0.10f * charge * chargePulse));
        R.rect(tx - 15.f, baseY - 20.f, 30.f, 22.f,
               withAlpha(eye, 0.13f * charge));
    }

    // Carved head, crown finial and side fins.
    R.rect(tx - 9.f, baseY - 27.f, 18.f, 13.f, {0.095f, 0.125f, 0.18f, 1.f});
    R.rect(tx - 6.f, baseY - 25.f, 12.f, 9.f, darkMetal);
    R.rect(tx - 7.f, baseY - 31.f, 14.f, 4.f, brass);
    R.rect(tx - 4.f, baseY - 35.f, 8.f, 4.f, accent);
    R.rect(tx - 1.5f, baseY - 38.f, 3.f, 4.f,
           withAlpha(eye, 0.65f + 0.35f * idlePulse));
    R.rect(tx - 13.f, baseY - 26.f, 4.f, 7.f, darkMetal);
    R.rect(tx + 9.f, baseY - 26.f, 4.f, 7.f, darkMetal);
    R.rect(tx - 12.f, baseY - 25.f, 2.f, 4.f, withAlpha(accent, 0.58f));
    R.rect(tx + 10.f, baseY - 25.f, 2.f, 4.f, withAlpha(accent, 0.58f));

    // Eye lens and short barrel track the player.
    R.rect(tx - 7.f + aimDir * 2.f, baseY - 24.f, 14.f, 7.f,
           mixColor(darkMetal, eye, 0.28f));
    R.rect(tx - 5.f + aimDir * 2.f, baseY - 23.f, 10.f, 5.f,
           withAlpha(eye, 0.72f + 0.28f * chargePulse));
    R.rect(tx - 2.f + aimDir * 2.f, baseY - 21.5f, 4.f, 2.f, ivory);
    const float barrelX = aimDir >= 0.f ? tx + 6.f : tx - 16.f;
    R.rect(barrelX, baseY - 23.f, 10.f, 5.f, darkMetal);
    R.rect(barrelX + 1.f, baseY - 22.f, 8.f, 1.5f, brass);
    R.rect(aimDir >= 0.f ? barrelX + 8.f : barrelX - 2.f, baseY - 22.f,
           4.f, 3.f, withAlpha(eye, 0.72f + 0.28f * charge));

    // Dotted warning ray + locking brackets make the charge window readable
    // even while the player sprite covers the center of the target.
    if (charge > 0.04f) {
        const float targetX = pl.x - camX;
        const float targetY = SY(pl.y + pl.h * 0.5f);
        const float dx = targetX - muzzleTipX;
        const float dy = targetY - muzzleTipY;
        const float dist = std::max(1.f, std::sqrt(dx * dx + dy * dy));
        const int dots = std::min(18, static_cast<int>(dist / 21.f) + 1);
        const Color warn = mixColor(hot, ivory, 0.20f);
        for (int i = 0; i < dots; ++i) {
            const float t = (static_cast<float>(i) + 0.5f) /
                            static_cast<float>(dots);
            const float px = muzzleTipX + dx * t;
            const float py = muzzleTipY + dy * t;
            const float size = 3.2f + 2.4f * charge;
            const float alpha = (0.34f + 0.58f * charge) *
                                (1.f - 0.28f * t) *
                                (i % 2 == 0 ? 1.f : 0.58f);
            R.rect(px - size * 0.5f, py - size * 0.5f, size, size,
                   withAlpha(warn, alpha));
        }
        const float reticleHalf = 21.f + 7.f * (1.f - charge);
        const float cornerLen = 7.f + 3.f * charge;
        const float cornerThick = 3.4f;
        const float reticleAlpha = 0.44f + 0.54f * charge;
        R.rect(targetX - reticleHalf, targetY - reticleHalf,
               cornerLen, cornerThick, withAlpha(hot, reticleAlpha));
        R.rect(targetX - reticleHalf, targetY - reticleHalf,
               cornerThick, cornerLen, withAlpha(hot, reticleAlpha));
        R.rect(targetX + reticleHalf - cornerLen, targetY - reticleHalf,
               cornerLen, cornerThick, withAlpha(hot, reticleAlpha));
        R.rect(targetX + reticleHalf - cornerThick, targetY - reticleHalf,
               cornerThick, cornerLen, withAlpha(hot, reticleAlpha));
        R.rect(targetX - reticleHalf, targetY + reticleHalf - cornerThick,
               cornerLen, cornerThick, withAlpha(hot, reticleAlpha));
        R.rect(targetX - reticleHalf, targetY + reticleHalf - cornerLen,
               cornerThick, cornerLen, withAlpha(hot, reticleAlpha));
        R.rect(targetX + reticleHalf - cornerLen,
               targetY + reticleHalf - cornerThick,
               cornerLen, cornerThick, withAlpha(hot, reticleAlpha));
        R.rect(targetX + reticleHalf - cornerThick,
               targetY + reticleHalf - cornerLen,
               cornerThick, cornerLen, withAlpha(hot, reticleAlpha));
        if (charge > 0.35f) {
            const float outer = reticleHalf + 6.f;
            const float pulse = 0.5f + 0.5f * std::sin(worldTime * 20.f +
                                                       p.actionPhase);
            const float outerAlpha = 0.26f * charge + 0.30f * charge * pulse;
            const float len = 5.f;
            R.rect(targetX - outer, targetY - outer, len, 2.4f,
                   withAlpha(warn, outerAlpha));
            R.rect(targetX - outer, targetY - outer, 2.4f, len,
                   withAlpha(warn, outerAlpha));
            R.rect(targetX + outer - len, targetY - outer, len, 2.4f,
                   withAlpha(warn, outerAlpha));
            R.rect(targetX + outer - 2.4f, targetY - outer, 2.4f, len,
                   withAlpha(warn, outerAlpha));
            R.rect(targetX - outer, targetY + outer - 2.4f, len, 2.4f,
                   withAlpha(warn, outerAlpha));
            R.rect(targetX - outer, targetY + outer - len, 2.4f, len,
                   withAlpha(warn, outerAlpha));
            R.rect(targetX + outer - len, targetY + outer - 2.4f, len, 2.4f,
                   withAlpha(warn, outerAlpha));
            R.rect(targetX + outer - 2.4f, targetY + outer - len, 2.4f, len,
                   withAlpha(warn, outerAlpha));
        }
    }

    if (p.actionFlash > 0.f) {
        const float flash = std::clamp(p.actionFlash, 0.f, 1.f);
        R.rect(muzzleTipX - 9.f, muzzleTipY - 4.f, 18.f, 8.f,
               withAlpha(ivory, 0.62f * flash));
        R.rect(muzzleTipX - 4.f, muzzleTipY - 9.f, 8.f, 18.f,
               withAlpha(accent, 0.50f * flash));
        R.rect(muzzleTipX - 12.f, muzzleTipY - 1.5f, 24.f, 3.f,
               withAlpha(hot, 0.76f * flash));
    }
}

void Game::Impl::drawPlatform(Renderer& R, const Platform& p) {
    float sx = p.x - camX;
    if (sx > W + 10 || sx + p.w < -10) return;
    float sy = SY(p.y);
    if (sy < -110.f || sy > H + 110.f) return;
    Color top, body, accent;
    switch (p.t) {
        case P_NORMAL:
            top = {0.30f, 0.69f, 0.43f, 1}; body = {0.19f, 0.24f, 0.23f, 1};
            accent = {0.62f, 0.91f, 0.53f, 1}; break;
        case P_CAR_PLATFORM:
            top = {0.34f, 0.81f, 0.70f, 1}; body = {0.08f, 0.25f, 0.35f, 1};
            accent = {0.32f, 0.97f, 0.88f, 1}; break;
        case P_PRISON:
            top = {0.50f, 0.61f, 0.72f, 1}; body = {0.10f, 0.15f, 0.24f, 1};
            accent = {0.74f, 0.83f, 0.96f, 1}; break;
        case P_BROKEN:
            top = {0.76f, 0.55f, 0.28f, 1}; body = {0.29f, 0.20f, 0.14f, 1};
            accent = {1.f, 0.78f, 0.36f, 1}; break;
        case P_SPRING:
            top = {0.75f, 0.26f, 0.63f, 1}; body = {0.24f, 0.08f, 0.28f, 1};
            accent = {1.f, 0.55f, 0.91f, 1}; break;
        case P_TELEPORT:
            top = {0.17f, 0.73f, 0.76f, 1}; body = {0.06f, 0.18f, 0.29f, 1};
            accent = {0.40f, 1.f, 0.96f, 1}; break;
        case P_ICE:
            top = {0.59f, 0.83f, 0.94f, 1}; body = {0.15f, 0.33f, 0.48f, 1};
            accent = {0.86f, 1.f, 1.f, 1}; break;
        case P_CONVEYOR:
            top = {0.73f, 0.40f, 0.16f, 1}; body = {0.24f, 0.17f, 0.15f, 1};
            accent = {1.f, 0.72f, 0.29f, 1}; break;
        case P_BLINK:
            top = {0.48f, 0.34f, 0.76f, 1}; body = {0.16f, 0.10f, 0.31f, 1};
            accent = {0.88f, 0.70f, 1.f, 1}; break;
        case P_SPIKE:
            top = {0.60f, 0.17f, 0.20f, 1}; body = {0.22f, 0.09f, 0.13f, 1};
            accent = {1.f, 0.39f, 0.28f, 1}; break;
        case P_CHECKPOINT:
            top = {0.80f, 0.63f, 0.19f, 1}; body = {0.25f, 0.18f, 0.08f, 1};
            accent = {1.f, 0.91f, 0.42f, 1}; break;
        case P_BRIDGE:
            top = {0.22f, 0.63f, 0.77f, 1}; body = {0.06f, 0.19f, 0.31f, 1};
            accent = {0.49f, 0.94f, 1.f, 1}; break;
        case P_TILTING:
            top = {0.79f, 0.43f, 0.17f, 1}; body = {0.25f, 0.12f, 0.10f, 1};
            accent = {1.f, 0.74f, 0.31f, 1}; break;
        default:
            top = {0.34f, 0.57f, 0.79f, 1}; body = {0.10f, 0.18f, 0.30f, 1};
            accent = {0.58f, 0.84f, 1.f, 1}; break;
    }
    if (p.fixed && p.t != P_CHECKPOINT && p.t != P_CAR_PLATFORM && p.t != P_PRISON) {
        top = {0.80f, 0.62f, 0.20f, 1};
        body = {0.25f, 0.18f, 0.08f, 1};
        accent = {1.f, 0.88f, 0.38f, 1};
    }
    const BackgroundTheme& worldTheme = backgroundThemeForStyle(worldArtStyle);
    const int worldStyle = worldArtStyle;
    top = mixColor(top, worldTheme.accent, 0.34f);
    body = mixColor(body, worldTheme.nearMountain, 0.38f);
    accent = mixColor(accent, worldTheme.accent, 0.58f);
    if (p.t == P_TELEPORT && p.teleportSpent) {
        // A spent portal keeps its frame as a landmark but loses all glow.
        top = mixColor(top, {0.28f, 0.34f, 0.38f, 1.f}, 0.78f);
        body = mixColor(body, {0.08f, 0.11f, 0.14f, 1.f}, 0.72f);
        accent = mixColor(accent, {0.40f, 0.47f, 0.50f, 1.f}, 0.80f);
    }
    float a = 1.f, jx = 0.f, jy = 0.f;
    if (p.t == P_BLINK) a = p.alpha;
    if (p.t == P_BRIDGE) a = p.alpha;
    if (p.t == P_BROKEN) {
        if (p.state == 1) jx = std::sin(time * 90.f) * 2.5f;
        if (p.state == 2) { a = std::max(0.f, 1.f - p.timer * 1.6f); jy = 400.f * p.timer * p.timer; }
        if (a <= 0.f) return;
    }
    if (p.flash > 0 && p.t == P_TELEPORT && !p.teleportSpent)
        top = {1, 1, 1, 1};
    top.a = a; body.a = a;
    accent.a *= a;
    sx += jx; sy += jy;
    SurfaceMaterial surface = SurfaceMaterial::Stone;
    switch (p.t) {
        case P_CAR_PLATFORM:
        case P_PRISON:
        case P_CONVEYOR:
        case P_MOVING:
        case P_SPIKE:
        case P_BRIDGE:
        case P_TILTING:
            surface = SurfaceMaterial::Metal;
            break;
        case P_SPRING:
        case P_TELEPORT:
        case P_BLINK:
        case P_CHECKPOINT:
            surface = SurfaceMaterial::Energy;
            break;
        case P_ICE:
            surface = SurfaceMaterial::Ice;
            break;
        default:
            break;
    }
    if (p.t == P_TELEPORT && p.teleportSpent) surface = SurfaceMaterial::Stone;
    if (p.t == P_NORMAL || p.t == P_BROKEN) {
        switch (worldStyle) {
            case 0: surface = SurfaceMaterial::Stone; break;
            case 1: surface = SurfaceMaterial::Stone; break;
            case 2: surface = SurfaceMaterial::Stone; break;
            case 3: surface = SurfaceMaterial::Stone; break;
            case 4: surface = SurfaceMaterial::Metal; break;
            case 5: surface = SurfaceMaterial::Energy; break;
        }
    }
    if (p.t == P_TILTING) {
        if (worldStyle == 4) surface = SurfaceMaterial::Metal;
        else if (worldStyle == 5) surface = SurfaceMaterial::Energy;
        else surface = SurfaceMaterial::Stone;
    }
    if (p.t == P_TILTING) {
        const float seed = hash01(p.baseX * 0.019f + p.w * 0.013f +
                                  static_cast<float>(p.seg + 5) * 5.17f +
                                  static_cast<float>(p.t) * 2.31f);
        const float seedB = hash01(seed * 43.7f + 9.1f);
        const float hingeY = SY(p.y) + 19.f + jy;
        const float pulse = std::clamp(p.landPulse, 0.f, 1.f);
        const float motion = std::clamp(std::fabs(p.tiltVelocity) / 4.f, 0.f, 1.f);
        const Color shadow{0.025f, 0.035f, 0.055f, 0.78f * a};
        const Color hingeArmor{0.06f, 0.09f, 0.14f, a};
        const Color gold{0.96f, 0.72f, 0.25f, 0.9f * a};
        const Color lapis{0.14f, 0.58f, 0.70f, 0.9f * a};

        // Hinge apron and support legs sit behind the swaying slab so the
        // playable top always stays the nearest, cleanest silhouette.
        R.rect(sx + p.w * 0.5f - 16.f, hingeY + 13.f, 32.f, 3.f, shadow);
        R.rect(sx + p.w * 0.5f - 4.f, hingeY + 5.f, 8.f, 11.f, shadow);
        R.rect(sx + p.w * 0.5f - 2.5f, hingeY + 7.f, 5.f, 7.f, hingeArmor);

        int segment = 0;
        for (float x = 0; x < p.w; x += 24.f, ++segment) {
            const float segmentWidth = std::min(24.f, p.w - x);
            const float segmentY = SY(platformSurfaceY(p, p.x + x + segmentWidth * 0.5f)) + jy;
            const float segSeed = hash01(seed * 53.f + segment * 7.31f);
            R.rect(sx + x + 2.f, segmentY + 19.f, segmentWidth, 3.f,
                   {0.015f, 0.022f, 0.04f, 0.34f * a});
            R.materialRect(sx + x, segmentY, segmentWidth + 0.5f, 5.f, top, surface);
            R.rect(sx + x + 2.f, segmentY + 1.f, segmentWidth - 4.f, 1.5f, accent);
            R.materialRect(sx + x, segmentY + 5.f, segmentWidth + 0.5f, 13.f,
                           body, SurfaceMaterial::Metal);
            R.rect(sx + x + 4.f, segmentY + 8.f, segmentWidth - 8.f, 2.f, shadow);
            R.rect(sx + x + 5.f, segmentY + 7.f, 3.f, 3.f, accent);
            R.rect(sx + x + segmentWidth - 8.f, segmentY + 7.f, 3.f, 3.f, accent);
            R.rect(sx + x + 2.f, segmentY + 16.5f, segmentWidth - 4.f, 1.2f,
                   {accent.r, accent.g, accent.b, 0.34f * a});

            // Biome dressing follows the slope of each hinge segment.
            switch (worldStyle) {
                case 0:
                    if (segSeed > 0.56f) {
                        const float vx = sx + x + segmentWidth *
                            (0.22f + 0.52f * hash01(seed * 71.f + segment * 3.7f));
                        const float sway = std::sin(time * 1.3f + segSeed * 9.f) * 1.3f;
                        R.rect(vx, segmentY + 17.f, 2.f, 4.f + segSeed * 5.f,
                               {0.12f, 0.30f, 0.16f, 0.85f * a});
                        R.rect(vx - 1.5f + sway, segmentY + 21.f + segSeed * 5.f,
                               5.f, 2.4f, {0.33f, 0.58f, 0.27f, 0.9f * a});
                    }
                    break;
                case 1:
                    if (segSeed > 0.42f) {
                        const float mx = sx + x + segmentWidth * 0.5f;
                        R.rect(mx - 4.f, segmentY + 10.f, 8.f, 2.f, gold);
                        R.rect(mx - 2.f, segmentY + 12.5f, 4.f, 3.f, lapis);
                    }
                    break;
                case 2:
                    if (segSeed > 0.38f) {
                        R.rect(sx + x + 2.f, segmentY + 5.f, segmentWidth - 4.f, 2.f,
                               {0.20f, 0.45f, 0.20f, 0.75f * a});
                        if (segSeed > 0.66f) {
                            const float mx = sx + x + segmentWidth * 0.5f;
                            const float sway = std::sin(time * 1.2f + segSeed * 11.f) * 1.2f;
                            R.rect(mx - 1.f, segmentY + 18.f, 2.f, 5.f + segSeed * 4.f,
                                   {0.18f, 0.38f, 0.16f, 0.85f * a});
                            R.rect(mx - 2.f + sway, segmentY + 23.f + segSeed * 4.f,
                                   4.f, 2.5f, {0.45f, 0.70f, 0.30f, 0.9f * a});
                        }
                    }
                    break;
                case 3:
                    if (segSeed > 0.50f) {
                        const float mx = sx + x + segmentWidth * 0.5f;
                        R.rect(mx - 1.f, segmentY + 10.f, 2.f, 6.f,
                               {0.24f, 0.19f, 0.29f, 0.9f * a});
                        R.rect(mx - 2.5f, segmentY + 9.f, 5.f, 2.f,
                               {0.82f, 0.32f, 0.18f, 0.9f * a});
                    }
                    break;
                case 4: {
                    const float stripPulse = 0.55f + 0.45f *
                        std::sin(time * 4.f + seed * 10.f + segment * 0.7f);
                    R.rect(sx + x + 2.f, segmentY + 14.5f, segmentWidth - 4.f, 1.5f,
                           {accent.r, accent.g, accent.b, 0.45f * stripPulse * a});
                    if (segSeed > 0.60f) {
                        R.rect(sx + x + segmentWidth - 7.f, segmentY + 9.f, 3.f, 3.f,
                               {0.78f, 0.98f, 1.f, (0.45f + 0.45f * stripPulse) * a});
                    }
                } break;
                case 5: {
                    const Color glow = mixColor({0.56f, 0.94f, 1.f, 1.f}, accent, 0.30f);
                    const float bob = std::sin(time * 1.6f + segment * 0.9f + seed * 7.f) * 1.5f;
                    if (segSeed > 0.50f) {
                        const float mx = sx + x + segmentWidth * 0.5f;
                        R.rect(mx - 2.f, segmentY + 16.f + bob, 4.f, 4.f,
                               {glow.r, glow.g, glow.b, 0.7f * a});
                        R.rect(mx - 0.8f, segmentY + 19.f + bob, 1.6f, 3.f,
                               {0.88f, 1.f, 1.f, 0.85f * a});
                    }
                } break;
                default: break;
            }
            if (pulse > 0.f) {
                R.rect(sx + x + 1.f, segmentY - 1.5f, segmentWidth - 2.f, 2.f,
                       {accent.r, accent.g, accent.b, 0.55f * pulse * a});
            }
        }

        // Damping pods ride on the slab, while the central axle stays fixed.
        for (float support : {0.22f, 0.78f}) {
            const float supportX = sx + p.w * support;
            const float supportY = SY(platformSurfaceY(p, p.x + p.w * support)) +
                                   jy + 17.f;
            R.rect(supportX - 5.f, supportY, 10.f, 8.f, hingeArmor);
            R.rect(supportX - 2.f, supportY + 3.f, 4.f, 3.f, accent);
            R.rect(supportX - 7.f, supportY + 8.f, 14.f, 2.f, shadow);
        }
        R.rect(sx + p.w * 0.5f - 9.f, hingeY - 2.f, 18.f, 9.f,
               {0.19f, 0.12f, 0.10f, a});
        R.rect(sx + p.w * 0.5f - 4.f, hingeY, 8.f, 5.f, accent);
        R.rect(sx + p.w * 0.5f - 2.f, hingeY + 7.f, 4.f, 9.f, shadow);

        // Pivot friction glow and drifting motes telegraph motion even at idle.
        if (motion > 0.02f) {
            const float jitter = 0.7f + 0.3f * std::sin(time * 46.f + seed * 5.f);
            const Color sparkColor = mixColor(accent, {1.f, 0.86f, 0.50f, 1.f}, 0.55f);
            R.rect(sx + p.w * 0.5f - 13.f, hingeY - 3.f, 26.f, 11.f,
                   {sparkColor.r, sparkColor.g, sparkColor.b,
                    0.16f * motion * jitter * a});
            for (int i = 0; i < 2; ++i) {
                const float side = i == 0 ? -1.f : 1.f;
                const float sparkY = hingeY - 2.f +
                    std::fmod(time * 31.f + i * 4.1f + seed * 7.f, 5.f);
                R.rect(sx + p.w * 0.5f + side * (11.f + motion * 5.f) - 1.5f,
                       sparkY, 3.f, 2.f,
                       {sparkColor.r, sparkColor.g, sparkColor.b, 0.8f * motion * a});
            }
        }
        for (int i = 0; i < 3; ++i) {
            const float phase = seed * 19.f + i * 3.7f + seedB * 5.f;
            const float ratio = 0.22f + 0.56f * hash01(phase * 4.3f);
            const float mx = sx + p.w * ratio + std::sin(time * 0.85f + phase) * 6.f;
            const float my = hingeY + 8.f + std::sin(time * 1.35f + phase * 2.f) * 5.f;
            const float twinkle = 0.35f + 0.65f *
                (0.5f + 0.5f * std::sin(time * 2.4f + phase * 3.f));
            R.rect(mx - 1.2f, my - 1.2f, 2.4f, 2.4f,
                   {accent.r, accent.g, accent.b, 0.38f * twinkle * a});
        }
        if (pulse > 0.f) {
            R.rect(sx + p.w * 0.5f - 22.f, hingeY - 3.f, 44.f, 12.f,
                   {accent.r, accent.g, accent.b, 0.18f * pulse * a});
            R.rect(sx + p.w * 0.5f - 4.f, hingeY, 8.f, 5.f,
                   {1.f, 1.f, 1.f, 0.45f * pulse * a});
        }
        if (p.setpieceSlot == 4) {
            const float center = sx + p.w * 0.5f;
            Color stone = mixColor({0.08f, 0.22f, 0.31f, a},
                                   worldTheme.nearMountain, 0.78f);
            stone.a = a;
            Color glow = worldTheme.accent;
            glow.a = 0.78f * a;
            R.rect(center - 38.f, sy - 57.f, 8.f, 57.f, stone);
            R.rect(center + 30.f, sy - 57.f, 8.f, 57.f, stone);
            R.rect(center - 42.f, sy - 62.f, 84.f, 8.f, stone);
            R.rect(center - 32.f, sy - 59.f, 64.f, 2.f, glow);
            R.rect(center - 4.f, sy - 47.f, 8.f, 15.f, glow);
            R.rect(center - 12.f, sy - 41.f, 24.f, 3.f, glow);
        }
        return;
    }
    const float bodyHeight = p.fixed ? 36.f : 17.f;
    const float seed = hash01(p.baseX * 0.019f + p.w * 0.013f +
                              static_cast<float>(p.seg + 5) * 5.17f +
                              static_cast<float>(p.t) * 2.31f);
    const SurfaceMaterial bodyMaterial = p.fixed || worldStyle == 4
        ? SurfaceMaterial::Metal
        : worldStyle == 5 ? SurfaceMaterial::Energy : SurfaceMaterial::Stone;
    const Color shadow{0.015f, 0.025f, 0.045f, 0.78f * a};
    const Color armor{0.06f, 0.09f, 0.14f, a};

    drawPlatformUnderstructure(R, p, sx, sy, bodyHeight, body, accent, a);

    // The playable slab: a bright, uninterrupted lip over a darker structural
    // body. All ornament stays below the lip so landings always read cleanly.
    R.materialRect(sx, sy + 5.f, p.w, bodyHeight, body, bodyMaterial);
    R.rect(sx + 2.f, sy + 5.f, p.w - 4.f, 1.5f,
           {0.f, 0.f, 0.f, 0.26f * a});
    R.rect(sx + 2.f, sy + bodyHeight - 2.5f, p.w - 4.f, 1.5f,
           {0.f, 0.f, 0.f, 0.22f * a});
    R.rect(sx + 4.f, sy + 7.f, p.w - 8.f, 1.f,
           {accent.r, accent.g, accent.b, 0.20f * a});
    R.materialRect(sx, sy, p.w, 5.f, top, surface);
    R.rect(sx + 3.f, sy, p.w - 6.f, 1.5f,
           {0.94f, 0.98f, 1.f, 0.70f * a});
    R.rect(sx + 2.f, sy + 4.f, p.w - 4.f, 1.2f,
           {0.f, 0.f, 0.f, 0.28f * a});

    drawPlatformBiomeDressing(R, p, sx, sy, bodyHeight, top, body, accent, a, seed);

    if (p.setpieceSlot > 0) {
        const float center = sx + p.w * 0.5f;
        Color setpieceAccent = worldTheme.accent;
        setpieceAccent.a = 0.72f * a;
        R.rect(sx + 12.f, sy + 2.f, p.w - 24.f, 2.f, setpieceAccent);
        R.rect(center - 10.f, sy + 14.f, 4.f, 3.f, setpieceAccent);
        R.rect(center + 6.f, sy + 14.f, 4.f, 3.f, setpieceAccent);
        if (p.setpieceSlot == 6) {
            // A landmark crowns the trial route. Its silhouette changes as the
            // pilgrimage moves between mythic regions, while the player's
            // selected world palette still supplies its stone and light.
            Color monumentStone = mixColor(worldTheme.nearMountain, worldTheme.accent, 0.24f);
            monumentStone.a = a;
            Color monumentLight = worldTheme.accent;
            monumentLight.a = 0.92f * a;
            const int region = std::clamp((level - 1) / 2, 0, 4);
            if (region == 0) { // Tartarus and the Styx: a broken gate.
                R.rect(center - 25.f, sy - 48.f, 8.f, 48.f, monumentStone);
                R.rect(center + 17.f, sy - 48.f, 8.f, 48.f, monumentStone);
                R.rect(center - 25.f, sy - 55.f, 50.f, 8.f, monumentStone);
                R.rect(center - 2.f, sy - 45.f, 4.f, 18.f, monumentLight);
                R.rect(center + 7.f, sy - 39.f, 3.f, 12.f, monumentLight);
            } else if (region == 1) { // Asphodel and the Duat: a sun-marked obelisk.
                R.quad(center - 13.f, sy - 56.f, 26.f, 56.f,
                       monumentStone, mixColor(monumentStone, worldTheme.accent, 0.3f));
                R.rect(center - 4.f, sy - 43.f, 8.f, 24.f, monumentLight);
                R.rect(center - 28.f, sy - 48.f, 15.f, 4.f, monumentStone);
                R.rect(center + 13.f, sy - 48.f, 15.f, 4.f, monumentStone);
                R.rect(center - 2.f, sy - 58.f, 4.f, 4.f, monumentLight);
            } else if (region == 2) { // Osiris and Yggdrasil: a branching world-root.
                R.rect(center - 4.f, sy - 48.f, 8.f, 48.f, monumentStone);
                R.rect(center - 22.f, sy - 44.f, 24.f, 5.f, monumentStone);
                R.rect(center - 22.f, sy - 44.f, 5.f, 20.f, monumentStone);
                R.rect(center + 2.f, sy - 34.f, 24.f, 5.f, monumentStone);
                R.rect(center + 21.f, sy - 34.f, 5.f, 20.f, monumentStone);
                R.rect(center - 14.f, sy - 28.f, 18.f, 4.f, monumentLight);
                R.rect(center - 4.f, sy - 50.f, 8.f, 4.f, monumentLight);
            } else if (region == 3) { // Hel and Xibalba: a stepped underworld shrine.
                R.rect(center - 30.f, sy - 14.f, 60.f, 14.f, monumentStone);
                R.rect(center - 23.f, sy - 28.f, 46.f, 14.f, monumentStone);
                R.rect(center - 15.f, sy - 42.f, 30.f, 14.f, monumentStone);
                R.rect(center - 5.f, sy - 36.f, 10.f, 10.f, monumentLight);
                R.rect(center - 2.f, sy - 22.f, 4.f, 8.f, monumentLight);
            } else { // The final ascent: paired flames over a sealed gate.
                R.rect(center - 24.f, sy - 50.f, 7.f, 50.f, monumentStone);
                R.rect(center + 17.f, sy - 50.f, 7.f, 50.f, monumentStone);
                R.rect(center - 24.f, sy - 55.f, 48.f, 7.f, monumentStone);
                R.rect(center - 3.f, sy - 40.f, 6.f, 21.f, monumentLight);
                R.rect(center - 13.f, sy - 45.f, 5.f, 7.f, monumentLight);
                R.rect(center + 8.f, sy - 45.f, 5.f, 7.f, monumentLight);
            }
        }
    }
#ifndef __ANDROID__
    drawFoliage(R, p, sx, sy);
    if (!plats.empty() && &p == &plats[0])
        drawLiquidPool(R, sx + p.w * 0.78f, sy - 4.f, p.w * 0.23f, false);
    if (!p.fixed && p.solid && !p.coin && !p.gem && p.power == POWER_NONE &&
        (p.t == P_NORMAL || p.t == P_ICE || p.t == P_SPIKE) && p.w >= 120.f) {
        const float pattern = std::sin((p.x + p.y * 0.37f) * 0.017f +
                                       static_cast<float>(p.seg) * 2.7f);
        const bool lavaPool = p.t == P_SPIKE && pattern < -0.72f;
        const bool waterPool = p.t != P_SPIKE && pattern > 0.76f;
        if (lavaPool || waterPool) {
            const float poolWidth = p.w * (lavaPool ? 0.36f : 0.42f);
            const float centerRatio = lavaPool ? 0.5f : pattern > 0.9f ? 0.31f : 0.69f;
            drawLiquidPool(R, sx + p.w * centerRatio, sy - 3.f, poolWidth, lavaPool);
        }
    }
#endif
    drawPlatformBuilding(R, p, sx, sy, a);
    if (p.setpieceSlot == 2 || p.setpieceSlot == 4 || p.setpieceSlot == 6) {
        const std::size_t siteIndex = static_cast<std::size_t>((p.setpieceSlot / 2 - 1) % 3);
        const MythicLandmarks::RealmGallery& gallery = MythicLandmarks::forRealm(level);
        const MythicLandmarks::Landmark& landmark = gallery.sites[siteIndex];
        const float markHeight = 63.f;
        for (std::size_t i = 0; i < MythicLandmarks::authoredMarkCount(landmark); ++i) {
            const MythicLandmarks::ResolvedMark mark = MythicLandmarks::resolve(
                MythicLandmarks::markAt(landmark, i), landmark,
                sx, sy - markHeight, p.w, markHeight);
            Color material = worldTheme.nearMountain;
            switch (mark.material) {
            case MythicLandmarks::Material::Stone: material = worldTheme.nearMountain; break;
            case MythicLandmarks::Material::Bronze: material = {0.60f, 0.34f, 0.12f, 1.f}; break;
            case MythicLandmarks::Material::Ash: material = {0.39f, 0.37f, 0.40f, 1.f}; break;
            case MythicLandmarks::Material::Water: material = {0.12f, 0.57f, 0.78f, 1.f}; break;
            case MythicLandmarks::Material::Gold: material = {0.96f, 0.72f, 0.25f, 1.f}; break;
            case MythicLandmarks::Material::Ice: material = {0.59f, 0.88f, 1.f, 1.f}; break;
            case MythicLandmarks::Material::Bark: material = {0.29f, 0.39f, 0.20f, 1.f}; break;
            case MythicLandmarks::Material::Mist: material = {0.66f, 0.76f, 0.91f, 1.f}; break;
            case MythicLandmarks::Material::Bone: material = {0.77f, 0.75f, 0.65f, 1.f}; break;
            case MythicLandmarks::Material::Ember: material = {1.f, 0.32f, 0.12f, 1.f}; break;
            case MythicLandmarks::Material::Moon: material = {0.68f, 0.81f, 1.f, 1.f}; break;
            }
            material.a *= a * (mark.layer >= 3 ? 0.88f : 0.70f);
            const float pulse = mark.layer >= 3 ? 1.f + 0.12f * std::sin(time * landmark.glowRate) : 1.f;
            const float mx = mark.x, my = mark.y;
            const float mw = std::max(2.f, mark.width * pulse);
            const float mh = std::max(2.f, mark.height * pulse);
            if (mark.primitive == MythicLandmarks::Primitive::Orb ||
                mark.primitive == MythicLandmarks::Primitive::Ring) {
                R.rect(mx - mw * 0.5f, my, mw, mh * 0.32f, material);
                R.rect(mx, my - mh * 0.34f, mw * 0.32f, mh * 0.68f, material);
            } else if (mark.primitive == MythicLandmarks::Primitive::Chevron) {
                R.quad(mx, my, mw, mh, material, worldTheme.accent);
            } else {
                R.rect(mx, my, mw, mh, material);
                if (mark.rotation != 0.f)
                    R.rect(mx - mark.height * 0.2f, my + mark.height * 0.35f,
                           mark.width + mark.height * 0.4f, std::max(2.f, mh * 0.24f), material);
            }
        }
    }
    switch (p.t) {
        case P_NORMAL: {
            Color trim = accent;
            if (worldStyle == 2) trim = {0.54f, 0.87f, 0.32f, 0.9f * a};
            if (worldStyle == 3) trim = {0.79f, 0.43f, 0.70f, 0.9f * a};
            if (worldStyle == 4) trim = {0.16f, 0.94f, 1.f, 0.9f * a};
            if (worldStyle == 5) trim = {0.63f, 0.92f, 1.f, 0.9f * a};
            R.rect(sx + 8.f, sy + 2.f, p.w - 16.f, 1.f, trim);
            break;
        }
        case P_CAR_PLATFORM: {
            const float center = sx + p.w * 0.5f;
            R.rect(center - 24.f, sy + 13.f, 48.f, 2.f, accent);
            R.rect(center - 16.f, sy + 16.f, 32.f, 2.f, accent);
            R.rect(center - 8.f, sy + 19.f, 16.f, 2.f, accent);
            R.rect(sx + 8.f, sy + 1.f, 4.f, 3.f, {0.88f, 1.f, 0.98f, a});
            R.rect(sx + p.w - 12.f, sy + 1.f, 4.f, 3.f, {0.88f, 1.f, 0.98f, a});
            for (float side : {10.f, p.w - 24.f}) {
                R.rect(sx + side, sy - 20.f, 14.f, 20.f, body);
                R.rect(sx + side - 3.f, sy - 23.f, 20.f, 4.f, armor);
                R.rect(sx + side + 3.f, sy - 16.f, 8.f, 7.f, accent);
                R.rect(sx + side + 5.f, sy - 14.f, 4.f, 3.f,
                       {0.82f, 1.f, 0.97f, a});
            }
        } break;
        case P_BROKEN: {
            for (float x = 13.f; x < p.w - 8.f; x += 31.f) {
                R.rect(sx + x, sy + 13.f, 3.f, 5.f, {0.055f, 0.045f, 0.035f, 0.95f * a});
                R.rect(sx + x + 3.f, sy + 16.f, 7.f, 2.f, {0.055f, 0.045f, 0.035f, 0.95f * a});
                R.rect(sx + x + 8.f, sy + 14.f, 2.f, 4.f, {0.055f, 0.045f, 0.035f, 0.95f * a});
                R.rect(sx + x + 4.f, sy + 21.f, 5.f, 6.f, body);
                R.rect(sx + x + 6.f, sy + 27.f, 3.f, 4.f, shadow);
            }
            for (float x = 20.f; x < p.w - 12.f; x += 52.f)
                R.rect(sx + x, sy + 1.f, 17.f, 2.f, accent);
        }
            break;
        case P_SPRING: {
            const float center = sx + p.w * 0.5f;
            const float compression = p.flash > 0.f ? 4.f * (p.flash / 0.25f) : 0.f;
            R.rect(center - 23.f, sy + 12.f, 46.f, 3.f, armor);
            for (int coil = 0; coil < 5; ++coil) {
                const float coilX = center - 15.f + coil * 7.f;
                const float coilY = sy + 14.f + ((coil % 2) ? 5.f : 0.f) - compression;
                R.rect(coilX, coilY, 4.f, 7.f + compression,
                       {accent.r, accent.g, accent.b, a});
            }
            R.rect(center - 24.f, sy + 8.f, 48.f, 5.f, body);
            R.rect(center - 20.f, sy + 8.f, 40.f, 3.f, accent);
            R.rect(center - 17.f, sy + 25.f - compression, 34.f, 4.f, armor);
            for (float side : {-1.f, 1.f}) {
                const float springX = center + side * 29.f;
                R.rect(springX - 4.f, sy + 8.f, 8.f, 14.f, armor);
                R.rect(springX - 2.f, sy + 10.f, 4.f, 3.f, accent);
                R.rect(springX - 2.f, sy + 16.f, 4.f, 3.f, accent);
            }
            R.rect(center - 21.f, sy + 20.f - compression, 42.f, 3.f, accent);
            R.rect(center - 15.f, sy + 22.f, 30.f, 2.f, shadow);
            if (p.flash > 0.f)
                R.rect(sx + 6.f, sy - 3.f * (p.flash / 0.25f), p.w - 12.f, 2.f, accent);
        }
            break;
        case P_TELEPORT: {
            const bool live = !p.teleportSpent;
            const float pulse = live
                ? 0.55f + 0.45f * std::sin(time * 5.f + p.phase)
                : 0.18f;
            const float frameHeight = 48.f;
            R.rect(sx + 9.f, sy - frameHeight, 8.f, frameHeight, body);
            R.rect(sx + p.w - 17.f, sy - frameHeight, 8.f, frameHeight, body);
            R.rect(sx + 8.f, sy - frameHeight - 4.f, p.w - 16.f, 7.f, armor);
            R.rect(sx + 12.f, sy - frameHeight + 4.f, 2.f, frameHeight - 8.f,
                   {accent.r, accent.g, accent.b, (live ? 0.75f : 0.22f) * pulse * a});
            R.rect(sx + p.w - 14.f, sy - frameHeight + 4.f, 2.f, frameHeight - 8.f,
                   {accent.r, accent.g, accent.b, (live ? 0.75f : 0.22f) * pulse * a});
            R.rect(sx + p.w * 0.5f - 5.f, sy - frameHeight - 1.f, 10.f, 3.f, accent);
            if (live) {
                R.rect(sx + 8.f, sy + 10.f, p.w - 16.f, 3.f,
                       {accent.r, accent.g, accent.b, 0.42f * pulse * a});
                R.rect(sx + 13.f, sy + 14.f, p.w - 26.f, 2.f,
                       {accent.r, accent.g, accent.b, 0.72f * pulse * a});
                for (float x = 12.f; x < p.w - 10.f; x += 25.f) {
                    const float rise = 3.f + 5.f * (0.5f + 0.5f * std::sin(time * 6.f + x * 0.3f));
                    R.rect(sx + x, sy + 2.f, 3.f, rise, {accent.r, accent.g, accent.b, a});
                }
            } else {
                // Dark crossing bars and a dead seam show the portal is spent.
                R.rect(sx + 13.f, sy + 9.f, p.w - 26.f, 2.f,
                       {0.12f, 0.16f, 0.18f, 0.85f * a});
                R.rect(sx + p.w * 0.5f - 13.f, sy + 5.f, 26.f, 2.f,
                       {0.16f, 0.20f, 0.22f, 0.75f * a});
                R.rect(sx + p.w * 0.5f - 1.f, sy - frameHeight + 7.f, 2.f,
                       frameHeight - 14.f, {0.10f, 0.13f, 0.15f, 0.65f * a});
            }
            if (p.flash > 0.f && live)
                R.rect(sx - 5.f, sy - 4.f, p.w + 10.f, 3.f, {1.f, 1.f, 1.f, a});
        }
            break;
        case P_ICE:
            for (float side : {7.f, p.w - 25.f}) {
                R.rect(sx + side + 3.f, sy - 10.f, 12.f, 10.f, body);
                R.rect(sx + side + 5.f, sy - 20.f, 8.f, 10.f, accent);
                R.rect(sx + side + 7.f, sy - 29.f, 4.f, 9.f,
                       {0.92f, 1.f, 1.f, 0.9f * a});
                R.rect(sx + side + 9.f, sy - 36.f, 2.f, 7.f,
                       {0.75f, 0.94f, 1.f, 0.86f * a});
            }
            for (float x = 12.f; x < p.w - 12.f; x += 34.f) {
                R.rect(sx + x, sy + 1.f, 2.f, 3.f, {0.96f, 1.f, 1.f, 0.86f * a});
                R.rect(sx + x + 4.f, sy + 13.f, 13.f, 2.f, shadow);
                R.rect(sx + x + 7.f, sy + 14.f, 2.f, 4.f, accent);
            }
            R.rect(sx + 8.f, sy + 2.f, p.w * 0.34f, 1.f, {1.f, 1.f, 1.f, 0.7f * a});
            break;
        case P_CONVEYOR: {
            const float d = std::fmod(time * std::fabs(p.carry) * 0.16f, 25.f);
            const float direction = p.carry >= 0.f ? 1.f : -1.f;
            for (float side : {4.f, p.w - 18.f}) {
                R.rect(sx + side, sy - 13.f, 14.f, 18.f, body);
                R.rect(sx + side - 2.f, sy - 15.f, 18.f, 4.f, armor);
                R.rect(sx + side + 4.f, sy - 9.f, 6.f, 6.f, accent);
                R.rect(sx + side + 6.f, sy - 7.f, 2.f, 2.f, shadow);
            }
            for (float x = -25.f; x < p.w; x += 25.f) {
                const float xx = x + d;
                if (xx < 5.f || xx + 12.f > p.w - 5.f) continue;
                const float head = direction > 0.f ? xx + 11.f : xx;
                R.rect(head - 2.f, sy + 12.f, 3.f, 3.f, accent);
                R.rect(head - direction * 5.f, sy + 13.f, 3.f, 2.f,
                       {accent.r, accent.g, accent.b, 0.55f * a});
            }
        } break;
        case P_BLINK: {
            const float pulse = 0.4f + 0.6f * (p.solid ? 1.f : 0.18f);
            for (float side : {6.f, p.w - 17.f}) {
                R.rect(sx + side, sy - 25.f, 11.f, 25.f,
                       {body.r, body.g, body.b, 0.65f * pulse * a});
                R.rect(sx + side + 4.f, sy - 32.f, 3.f, 7.f,
                       {accent.r, accent.g, accent.b, pulse * a});
                R.rect(sx + side + 3.f, sy - 18.f, 5.f, 2.f,
                       {accent.r, accent.g, accent.b, 0.8f * pulse * a});
            }
            for (float x = 8.f; x < p.w - 8.f; x += 22.f) {
                const float phase = std::fmod(time * 24.f + x * 0.23f, 1.f);
                R.rect(sx + x, sy + 1.f, 9.f * phase, 2.f,
                       {accent.r, accent.g, accent.b, pulse * a});
                R.rect(sx + x + 3.f, sy + 14.f, 4.f, 3.f,
                       {accent.r, accent.g, accent.b, pulse * a});
            }
        } break;
        case P_MOVING:
            R.rect(sx + 7.f, sy + 12.f, p.w - 14.f, 3.f, shadow);
            R.rect(sx + 11.f, sy + 13.f, p.w - 22.f, 2.f, accent);
            R.rect(sx + 4.f, sy + 1.f, 10.f, 3.f, {0.91f, 0.98f, 1.f, a});
            R.rect(sx + p.w - 14.f, sy + 1.f, 10.f, 3.f, {0.91f, 0.98f, 1.f, a});
            R.rect(sx + 7.f, sy + 18.f, 3.f, 3.f, accent);
            R.rect(sx + p.w - 10.f, sy + 18.f, 3.f, 3.f, accent);
            for (float ratio : {0.22f, 0.78f}) {
                const float podX = sx + p.w * ratio - 10.f;
                const float pulse = 0.55f + 0.45f * std::sin(time * 7.f + ratio);
                R.rect(podX, sy + bodyHeight + 4.f, 20.f, 14.f, body);
                R.rect(podX + 4.f, sy + bodyHeight + 7.f, 12.f, 4.f, armor);
                R.rect(podX + 6.f, sy + bodyHeight + 17.f, 8.f, 5.f,
                       {accent.r, accent.g, accent.b, pulse * a});
                R.rect(podX + 8.f, sy + bodyHeight + 22.f, 4.f, 5.f,
                       {accent.r, accent.g, accent.b, 0.45f * pulse * a});
            }
            break;
        case P_BRIDGE:
            for (float x = 8.f; x < p.w - 4.f; x += 20.f) {
                R.rect(sx + x, sy + 7.f, 2.f, 12.f, shadow);
                R.rect(sx + x + 3.f, sy + 9.f, 3.f, 8.f, accent);
                R.rect(sx + x + 4.f, sy + 10.f, 1.f, 2.f,
                       {0.94f, 1.f, 1.f, 0.85f * a});
            }
            R.rect(sx + 4.f, sy - 10.f, p.w - 8.f, 2.f, accent);
            R.rect(sx + 4.f, sy - 7.f, p.w - 8.f, 1.5f, shadow);
            for (float x = 10.f; x < p.w - 5.f; x += 28.f) {
                R.rect(sx + x, sy - 10.f, 2.f, 10.f, body);
                R.rect(sx + x - 2.f, sy - 12.f, 6.f, 3.f, accent);
            }
            break;
        case P_CHECKPOINT: {
            const float center = sx + p.w * 0.5f;
            const float pulse = 0.65f + 0.35f * std::sin(time * 4.f + p.x);
            R.rect(center - 3.f, sy - 31.f, 6.f, 31.f, {0.11f, 0.13f, 0.16f, a});
            R.rect(center - 1.f, sy - 29.f, 2.f, 26.f, accent);
            R.rect(center + 3.f, sy - 27.f, 25.f, 12.f,
                   {accent.r, accent.g, accent.b, a});
            R.rect(center + 6.f, sy - 24.f, 16.f, 2.f, {1.f, 1.f, 0.86f, a});
            R.rect(sx + 9.f, sy + 1.f, p.w - 18.f, 3.f,
                   {accent.r, accent.g, accent.b, 0.48f * pulse * a});
            R.rect(center - 14.f, sy + 14.f, 28.f, 2.f, accent);
            R.rect(center - 12.f, sy + 19.f, 24.f, 5.f, body);
            R.rect(center - 8.f, sy + 24.f, 16.f, 3.f, accent);
        }
            break;
        case P_PRISON:
            if (!prisonerFreed) {
                R.rect(sx + 4.f, sy - 61.f, p.w - 8.f, 5.f, shadow);
                R.rect(sx + 4.f, sy - 62.f, p.w - 8.f, 3.f, accent);
                R.rect(sx + 8.f, sy - 67.f, p.w - 16.f, 6.f, body);
                for (float x = 12.f; x < p.w - 8.f; x += 27.f) {
                    R.rect(sx + x, sy - 60.f, 4.f, 60.f, {0.26f, 0.34f, 0.45f, a});
                    R.rect(sx + x + 1.f, sy - 58.f, 1.5f, 52.f,
                           {0.87f, 0.94f, 1.f, 0.72f * a});
                    R.rect(sx + x - 2.f, sy - 15.f, 8.f, 3.f, accent);
                }
            }
            break;
        case P_SPIKE:
            for (float x = 4.f; x < p.w - 12.f; x += 14.f) {
                const int tooth = static_cast<int>(x / 14.f) % 3;
                const float spikeHeight = 16.f + tooth * 4.f;
                R.rect(sx + x, sy - 4.f, 10.f, 4.f, shadow);
                R.rect(sx + x + 1.f, sy - spikeHeight * 0.55f, 8.f,
                       spikeHeight * 0.55f - 3.f, accent);
                R.rect(sx + x + 3.f, sy - spikeHeight + 4.f, 4.f,
                       spikeHeight * 0.45f, {0.96f, 0.98f, 1.f, a});
                R.rect(sx + x + 4.f, sy - spikeHeight, 2.f, 4.f,
                       {0.96f, 0.98f, 1.f, a});
                R.rect(sx + x + 4.5f, sy - spikeHeight + 4.f, 1.f,
                       spikeHeight * 0.5f,
                       {1.f, 0.73f, 0.70f, a});
            }
            break;
        default: break;
    }
}

void Game::Impl::drawHazard(Renderer& R, const Hazard& h) const {
    float sx = h.x - camX, sy = SY(h.y);
    if (sx < -40 || sx > W + 40 || sy < -35 || sy > H + 35) return;
    float pulse = 0.75f + 0.25f * std::sin(time * 8.f + h.phase);
    R.rect(sx - 18, sy - 9, 36, 18, {0.88f, 0.16f, 0.13f, 1});
    R.rect(sx - 10, sy - 14, 20, 6, {1.f, 0.48f, 0.16f, pulse});
    R.rect(sx - 24, sy - 2, 8, 4, {0.95f, 0.82f, 0.42f, pulse});
    R.rect(sx + 16, sy - 2, 8, 4, {0.95f, 0.82f, 0.42f, pulse});
    R.rect(sx - 9, sy - 4, 5, 5, {1.f, 0.95f, 0.65f, 1});
    R.rect(sx + 4, sy - 4, 5, 5, {1.f, 0.95f, 0.65f, 1});
}

void Game::Impl::drawPursuitZone(Renderer& R) const {
    if (pursuitZone.warningTimer > 0.f) return;
    const float front = pursuitZone.frontX - camX;
    if (front <= 0.f || front >= W) return;
    const float pulse = 0.75f + 0.25f * std::sin(time * 8.f);
    R.rect(0.f, 0.f, front, H, {0.72f, 0.035f, 0.025f, 0.19f});
    for (float x = std::max(0.f, front - 54.f); x < front - 8.f; x += 16.f) {
        const float alpha = 0.08f + 0.06f *
            (0.5f + 0.5f * std::sin(time * 5.f + x * 0.08f));
        R.rect(x, 0.f, 7.f, H, {1.f, 0.12f, 0.025f, alpha});
    }
    R.rect(front - 20.f, 0.f, 20.f, H, {1.f, 0.12f, 0.025f, 0.16f * pulse});
    R.rect(front - 5.f, 0.f, 5.f, H, {1.f, 0.36f, 0.08f, 0.85f * pulse});
    for (int i = 0; i < 13; ++i) {
        const float y = std::fmod(static_cast<float>(i) * 157.f + time * 115.f, H);
        const float width = 8.f + 10.f * (0.5f + 0.5f * std::sin(time * 7.f + i));
        R.rect(front - width, y, width, 3.f, {1.f, 0.78f, 0.3f, 0.84f * pulse});
    }
}

void Game::Impl::drawPursuitZoneNotification(Renderer& R) const {
    const bool warning = pursuitZone.warningTimer > 0.f;
    const bool approaching = !warning &&
        pursuitZone.frontX >= pl.x - 900.f &&
        pursuitZone.frontX < worldW;
    if (!warning && !approaching) return;
    const float x = W * 0.5f - 190.f;
    const float y = 142.f;
    const float pulse = 0.72f + 0.28f * std::sin(time * 7.f);
    R.rect(x, y, 380.f, 38.f, {0.075f, 0.018f, 0.025f, 0.86f});
    R.rect(x, y, 4.f, 38.f, {1.f, 0.24f, 0.08f, pulse});
    if (warning) {
        char text[48];
        std::snprintf(text, sizeof text, "ASH FRONT IN %d",
                      static_cast<int>(std::ceil(pursuitZone.warningTimer)));
        drawPrologueText(R, text, x + 24.f, y + 11.f, 1.4f, 340.f, 18.f,
                         {1.f, 0.72f, 0.36f, 1.f});
    } else {
        drawPrologueText(R, translate("ASH FRONT ADVANCING - MOVE RIGHT"),
                         x + 24.f, y + 11.f, 1.2f, 340.f, 16.f,
                         {1.f, 0.58f, 0.34f, pulse});
    }
}

