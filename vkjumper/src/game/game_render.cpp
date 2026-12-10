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
    for (const Fireball& flame : flameShots) drawFlamethrower(R, flame);
    if (ghostLifeTimer > 0) drawGhost(R);
    drawPlayer(R);
    if (rocketRiding) drawRocket(R);
    drawBloodParticles(R);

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
    if (openingMessageTimer > 0) drawOpeningMessage(R);
    if (exitMessageTimer > 0) drawExitLockedMessage(R);
    if (rivalMessageTimer > 0) drawRivalMessage(R);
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
#ifdef __ANDROID__
    else if (!settingsMenuOpen) drawMobileControls(R);
    drawMobileFps(R);
#endif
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
    float a = 1.f, jx = 0.f, jy = 0.f;
    if (p.t == P_BLINK) a = p.alpha;
    if (p.t == P_BRIDGE) a = p.alpha;
    if (p.t == P_BROKEN) {
        if (p.state == 1) jx = std::sin(time * 90.f) * 2.5f;
        if (p.state == 2) { a = std::max(0.f, 1.f - p.timer * 1.6f); jy = 400.f * p.timer * p.timer; }
        if (a <= 0.f) return;
    }
    if (p.flash > 0 && p.t == P_TELEPORT) top = {1, 1, 1, 1};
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
        const float tiltBodyY = SY(p.y + 13.f) + jy;
        const Color shadow{0.025f, 0.035f, 0.055f, 0.78f * a};
        const Color hingeArmor{0.06f, 0.09f, 0.14f, a};
        R.rect(sx - 3.f, tiltBodyY + 2.f, p.w + 6.f, 5.f, shadow);
        for (float x = 0; x < p.w; x += 24.f) {
            const float segmentWidth = std::min(24.f, p.w - x);
            const float segmentY = SY(platformSurfaceY(p, p.x + x + segmentWidth * 0.5f)) + jy;
            R.materialRect(sx + x, segmentY, segmentWidth + 0.5f, 5.f, top, surface);
            R.rect(sx + x + 2.f, segmentY + 1.f, segmentWidth - 4.f, 1.5f, accent);
            R.materialRect(sx + x, segmentY + 5.f, segmentWidth + 0.5f, 13.f,
                           body, SurfaceMaterial::Metal);
            R.rect(sx + x + 4.f, segmentY + 8.f, segmentWidth - 8.f, 2.f, shadow);
            R.rect(sx + x + 5.f, segmentY + 7.f, 3.f, 3.f, accent);
            R.rect(sx + x + segmentWidth - 8.f, segmentY + 7.f, 3.f, 3.f, accent);
        }
        const float hingeY = SY(p.y) + 19.f + jy;
        R.rect(sx + 8.f, hingeY, p.w - 16.f, 5.f, shadow);
        R.rect(sx + p.w * 0.5f - 9.f, hingeY - 2.f, 18.f, 9.f,
               {0.19f, 0.12f, 0.10f, a});
        R.rect(sx + p.w * 0.5f - 4.f, hingeY, 8.f, 5.f, accent);
        for (float support : {0.22f, 0.78f}) {
            const float supportX = sx + p.w * support;
            R.rect(supportX - 5.f, hingeY + 5.f, 10.f, 9.f, hingeArmor);
            R.rect(supportX - 2.f, hingeY + 8.f, 4.f, 3.f, accent);
        }
        R.rect(sx + p.w * 0.5f - 2.f, hingeY + 7.f, 4.f, 9.f, shadow);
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
    const Color shadow{0.015f, 0.025f, 0.045f, 0.78f * a};
    const Color armor{0.06f, 0.09f, 0.14f, a};
    R.rect(sx - 3.f, sy + bodyHeight + 4.f, p.w + 6.f, 4.f, shadow);
    const SurfaceMaterial bodyMaterial = p.fixed || worldStyle == 4
        ? SurfaceMaterial::Metal
        : worldStyle == 5 ? SurfaceMaterial::Energy : SurfaceMaterial::Stone;
    R.materialRect(sx, sy + 5.f, p.w, bodyHeight, body, bodyMaterial);
    R.rect(sx + 2.f, sy + 7.f, p.w - 4.f, 3.f, armor);
    R.rect(sx + 3.f, sy + 10.f, p.w - 6.f, 1.5f, accent);
    for (float x = 12.f; x < p.w - 8.f; x += 36.f) {
        R.rect(sx + x, sy + 13.f, 2.f, bodyHeight - 16.f, shadow);
        R.rect(sx + x + 5.f, sy + 14.f, 3.f, 3.f, accent);
        R.rect(sx + x + 5.f, sy + 14.f, 1.5f, 1.5f,
               {0.94f, 0.98f, 1.f, 0.78f * a});
    }
    for (float x = 20.f; x < p.w - 12.f; x += 52.f) {
        R.rect(sx + x, sy + 18.f, 18.f, 2.f, shadow);
        R.rect(sx + x + 2.f, sy + 19.f, 10.f, 1.f,
               {accent.r, accent.g, accent.b, 0.72f * a});
    }
    R.materialRect(sx, sy, p.w, 5.f, top, surface);
    R.rect(sx + 3.f, sy, p.w - 6.f, 1.5f,
           {0.92f, 0.98f, 1.f, 0.70f * a});
    R.rect(sx + 3.f, sy + 4.f, p.w - 6.f, 2.f, shadow);
    const int boltCount = std::max(2, static_cast<int>(p.w / 54.f));
    for (int bolt = 0; bolt < boltCount; ++bolt) {
        const float boltX = sx + 10.f +
            (p.w - 20.f) * (boltCount == 1 ? 0.5f : bolt / static_cast<float>(boltCount - 1));
        R.rect(boltX - 2.f, sy + 1.f, 4.f, 3.f, armor);
        R.rect(boltX - 1.f, sy + 1.f, 2.f, 1.f,
               {0.86f, 0.94f, 1.f, 0.85f * a});
    }
    for (float support : {0.16f, 0.84f}) {
        const float supportX = sx + p.w * support;
        R.rect(supportX - 4.f, sy + bodyHeight + 5.f, 8.f, 5.f, armor);
        R.rect(supportX - 2.f, sy + bodyHeight + 6.f, 4.f, 2.f, accent);
    }
    switch (worldStyle) {
        case 0:
            for (float x = 18.f; x < p.w - 8.f; x += 43.f) {
                R.rect(sx + x, sy + bodyHeight + 1.f, 3.f, 5.f,
                       {0.28f, 0.20f, 0.12f, 0.9f * a});
                R.rect(sx + x + 1.f, sy + bodyHeight + 5.f, 2.f, 4.f,
                       {0.35f, 0.55f, 0.29f, 0.88f * a});
            }
            R.rect(sx + 5.f, sy + 2.f, p.w - 10.f, 2.f,
                   {0.45f, 0.76f, 0.35f, 0.85f * a});
            for (float x = 28.f; x < p.w - 18.f; x += 68.f) {
                R.rect(sx + x, sy + bodyHeight + 1.f, 16.f, 3.f,
                       {0.22f, 0.28f, 0.22f, 0.9f * a});
                R.rect(sx + x + 4.f, sy + bodyHeight + 4.f, 8.f, 3.f,
                       {0.30f, 0.43f, 0.25f, 0.9f * a});
            }
            break;
        case 1:
            for (float x = 12.f; x < p.w - 8.f; x += 30.f) {
                R.rect(sx + x, sy + 7.f, 2.f, bodyHeight - 7.f,
                       {0.30f, 0.18f, 0.13f, 0.88f * a});
                R.rect(sx + x + 4.f, sy + 13.f, 21.f, 2.f,
                       {0.89f, 0.65f, 0.39f, 0.9f * a});
                R.rect(sx + x + 8.f, sy + bodyHeight + 1.f, 13.f, 8.f,
                       {0.48f, 0.31f, 0.22f, 0.95f * a});
                R.rect(sx + x + 11.f, sy + bodyHeight + 3.f, 7.f, 2.f, accent);
            }
            R.rect(sx + 5.f, sy + 2.f, p.w - 10.f, 3.f,
                   {0.85f, 0.60f, 0.35f, 0.95f * a});
            break;
        case 2:
            for (float x = 8.f; x < p.w - 8.f; x += 24.f) {
                R.rect(sx + x, sy + 8.f, 1.5f, bodyHeight - 9.f,
                       {0.11f, 0.065f, 0.04f, 0.82f * a});
                R.rect(sx + x + 3.f, sy + 10.f, 15.f, 2.f,
                       {0.68f, 0.42f, 0.22f, 0.88f * a});
            }
            R.rect(sx + 4.f, sy + 2.f, p.w - 8.f, 2.f,
                   {0.47f, 0.75f, 0.34f, 0.9f * a});
            for (float x : {p.w * 0.2f, p.w * 0.8f})
                R.rect(sx + x, sy + bodyHeight + 1.f, 3.f, 7.f,
                       {0.31f, 0.22f, 0.13f, 0.92f * a});
            break;
        case 3:
            for (float x = 18.f; x < p.w - 15.f; x += 48.f) {
                R.rect(sx + x, sy + 7.f, 4.f, bodyHeight - 6.f,
                       {0.10f, 0.075f, 0.15f, 0.94f * a});
                R.rect(sx + x - 7.f, sy + 9.f, 18.f, 2.f, accent);
                R.rect(sx + x - 5.f, sy + 13.f, 14.f, 2.f,
                       {0.91f, 0.73f, 0.87f, 0.88f * a});
                R.rect(sx + x - 2.f, sy + bodyHeight + 1.f, 9.f, 11.f,
                       {0.18f, 0.11f, 0.23f, 0.95f * a});
            }
            break;
        case 4:
            R.rect(sx + 5.f, sy + 6.f, p.w - 10.f, 2.f,
                   {0.10f, 0.43f, 0.58f, 0.9f * a});
            for (float x = 20.f; x < p.w - 12.f; x += 44.f) {
                R.rect(sx + x, sy + bodyHeight + 1.f, 4.f, 5.f, accent);
                R.rect(sx + x + 1.f, sy + bodyHeight + 5.f, 2.f, 8.f,
                       {0.13f, 0.73f, 0.92f, 0.88f * a});
                R.rect(sx + x + 5.f, sy + 8.f, 16.f, 2.f,
                       {0.16f, 0.58f, 0.72f, 0.9f * a});
                R.rect(sx + x + 9.f, sy + 13.f, 8.f, 2.f, accent);
            }
            break;
        case 5:
            for (float x = 14.f; x < p.w - 10.f; x += 40.f) {
                R.rect(sx + x, sy + 7.f, 2.f, bodyHeight - 7.f,
                       {0.10f, 0.055f, 0.23f, 0.9f * a});
                R.rect(sx + x + 4.f, sy + 10.f, 12.f, 2.f, accent);
                R.rect(sx + x + 7.f, sy + bodyHeight + 1.f, 6.f, 10.f,
                       {0.34f, 0.22f, 0.60f, 0.94f * a});
                R.rect(sx + x + 8.f, sy + bodyHeight + 3.f, 4.f, 4.f,
                       {0.56f, 0.92f, 1.f, 0.92f * a});
            }
            break;
    }
    if (p.setpieceSlot > 0) {
        const float center = sx + p.w * 0.5f;
        Color setpieceAccent = worldTheme.accent;
        setpieceAccent.a = 0.72f * a;
        R.rect(sx + 12.f, sy + 2.f, p.w - 24.f, 2.f, setpieceAccent);
        R.rect(center - 10.f, sy + 14.f, 4.f, 3.f, setpieceAccent);
        R.rect(center + 6.f, sy + 14.f, 4.f, 3.f, setpieceAccent);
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
            const float pulse = 0.55f + 0.45f * std::sin(time * 5.f + p.phase);
            const float frameHeight = 48.f;
            R.rect(sx + 9.f, sy - frameHeight, 8.f, frameHeight, body);
            R.rect(sx + p.w - 17.f, sy - frameHeight, 8.f, frameHeight, body);
            R.rect(sx + 8.f, sy - frameHeight - 4.f, p.w - 16.f, 7.f, armor);
            R.rect(sx + 12.f, sy - frameHeight + 4.f, 2.f, frameHeight - 8.f,
                   {accent.r, accent.g, accent.b, 0.75f * pulse * a});
            R.rect(sx + p.w - 14.f, sy - frameHeight + 4.f, 2.f, frameHeight - 8.f,
                   {accent.r, accent.g, accent.b, 0.75f * pulse * a});
            R.rect(sx + p.w * 0.5f - 5.f, sy - frameHeight - 1.f, 10.f, 3.f, accent);
            R.rect(sx + 8.f, sy + 10.f, p.w - 16.f, 3.f,
                   {accent.r, accent.g, accent.b, 0.42f * pulse * a});
            R.rect(sx + 13.f, sy + 14.f, p.w - 26.f, 2.f,
                   {accent.r, accent.g, accent.b, 0.72f * pulse * a});
            for (float x = 12.f; x < p.w - 10.f; x += 25.f) {
                const float rise = 3.f + 5.f * (0.5f + 0.5f * std::sin(time * 6.f + x * 0.3f));
                R.rect(sx + x, sy + 2.f, 3.f, rise, {accent.r, accent.g, accent.b, a});
            }
            if (p.flash > 0.f)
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

