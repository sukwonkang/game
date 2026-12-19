#include "game_impl.h"

void Game::Impl::drawFireball(Renderer& R) const {
    drawFireball(R, Fireball{fireX, fireY, fireTimer, fireDir});
}

void Game::Impl::drawFireball(Renderer& R, const Fireball& fireball) const {
    float sx = fireball.x - camX, sy = SY(fireball.y);
    float flicker = 0.8f + 0.2f * std::sin(time * 32.f);
    R.rect(sx - fireball.direction * 13.f - 10.f, sy - 5, 14, 10, {1.f, 0.28f, 0.04f, 0.75f});
    R.quad(sx - 10, sy - 8, 20, 16, {1.f, 0.34f, 0.04f, flicker}, {0.95f, 0.1f, 0.02f, flicker});
    R.rect(sx - 5, sy - 4, 10, 8, {1.f, 0.9f, 0.28f, 1});
}

void Game::Impl::drawEnemyProjectile(Renderer& R, const EnemyProjectile& projectile) const {
    const float sx = projectile.x - camX, sy = SY(projectile.y);
    if (sx < -20.f || sx > W + 20.f || sy < -20.f || sy > H + 20.f) return;
    if (projectile.type == EnemyProjectileType::FROST) {
        R.rect(sx - 8, sy - 7, 16, 14, {0.28f, 0.82f, 1.f, 0.95f});
        R.rect(sx - 4, sy - 4, 8, 8, {0.88f, 0.98f, 1.f, 1.f});
        R.rect(sx - 11, sy - 2, 22, 4, {0.55f, 0.92f, 1.f, 0.85f});
    } else if (projectile.type == EnemyProjectileType::TOXIC) {
        R.quad(sx - 8, sy - 8, 16, 16, {0.58f, 1.f, 0.12f, 0.95f},
               {0.12f, 0.58f, 0.12f, 0.95f});
        R.rect(sx - 3, sy - 3, 6, 6, {0.9f, 1.f, 0.5f, 1.f});
        R.rect(sx + 9, sy - 7, 4, 4, {0.65f, 1.f, 0.18f, 0.8f});
    } else if (projectile.type == EnemyProjectileType::GUST) {
        R.rect(sx - 12, sy - 2, 24, 4, {0.55f, 0.94f, 1.f, 0.8f});
        R.rect(sx - 8, sy - 7, 15, 3, {0.82f, 1.f, 1.f, 0.95f});
        R.rect(sx - 6, sy + 4, 15, 3, {0.38f, 0.77f, 0.94f, 0.9f});
    } else if (projectile.type == EnemyProjectileType::RUNE) {
        const float speed = std::max(1.f, std::sqrt(projectile.vx * projectile.vx +
                                                     projectile.vy * projectile.vy));
        const float tailX = projectile.vx / speed;
        const float tailY = -projectile.vy / speed;
        const float flicker = 0.72f + 0.28f * std::sin(time * 17.f + projectile.x * 0.09f);
        for (int i = 3; i >= 1; --i) {
            const float trail = static_cast<float>(i) * 9.f;
            const float size = 13.f - static_cast<float>(i) * 2.8f;
            R.rect(sx + tailX * trail - size * 0.5f,
                   sy + tailY * trail - size * 0.5f, size, size,
                   {0.20f, 0.86f, 0.96f, 0.22f * flicker * (1.f - i * 0.2f)});
        }
        R.rect(sx - 11.f, sy - 11.f, 22.f, 22.f, {0.10f, 0.34f, 0.48f, 0.42f * flicker});
        R.rect(sx - 8.f, sy - 8.f, 16.f, 16.f, {0.22f, 0.86f, 0.98f, 0.96f});
        R.rect(sx - 5.f, sy - 5.f, 10.f, 10.f, {0.99f, 0.90f, 0.54f, 1.f});
        R.rect(sx - 2.5f, sy - 2.5f, 5.f, 5.f, {1.f, 1.f, 0.94f, 1.f});
        for (int i = 0; i < 4; ++i) {
            const float angle = i * (0.5f * PI_F) + time * 5.f;
            const float sparkX = sx + std::cos(angle) * 13.f;
            const float sparkY = sy + std::sin(angle) * 13.f;
            R.rect(sparkX - 2.f, sparkY - 2.f, 4.f, 4.f,
                   {0.56f, 0.96f, 1.f, 0.85f * flicker});
        }
    } else {
        const float flicker = 0.8f + 0.2f * std::sin(time * 30.f + projectile.x);
        R.rect(sx - 10, sy - 5, 20, 10, {0.92f, 0.14f, 0.03f, 0.9f});
        R.quad(sx - 7, sy - 6, 14, 12, {1.f, 0.7f, 0.12f, flicker},
               {0.92f, 0.12f, 0.02f, flicker});
    }
}

void Game::Impl::drawFlamethrower(Renderer& R, const Fireball& flame) const {
    float sx = flame.x - camX, sy = SY(flame.y);
    float flicker = 0.75f + 0.25f * std::sin(time * 36.f + flame.x);
    float left = sx + flame.direction * 10.f - 19.f;
    R.rect(left, sy - 8, 38, 16, {1.f, 0.24f, 0.02f, 0.85f});
    R.quad(left + 4, sy - 7, 30, 14, {1.f, 0.58f, 0.05f, flicker}, {0.96f, 0.12f, 0.02f, flicker});
    R.rect(left + 10, sy - 4, 18, 8, {1.f, 0.92f, 0.28f, flicker});
}

void Game::Impl::drawCatapult(Renderer& R) const {
    float cx = catapultStartX - camX, baseY = SY(catapultStartY);
    float width = 2.f * pl.w, height = 2.f * pl.h;
    float dir = 1.f;
    if (catapultTargetPlatform >= 0 && catapultTargetPlatform < static_cast<int>(plats.size()) &&
        plats[catapultTargetPlatform].x + plats[catapultTargetPlatform].w * 0.5f < catapultStartX) dir = -1.f;
    Color wood{0.46f, 0.25f, 0.12f, 1.f}, trim{0.72f, 0.44f, 0.2f, 1.f};
    auto beam = [&](float x0, float y0, float x1, float y1, float size, Color color) {
        for (int i = 0; i <= 8; i++) {
            float t = i / 8.f;
            float x = x0 + (x1 - x0) * t;
            float y = y0 + (y1 - y0) * t;
            R.rect(x - size * 0.5f, y - size * 0.5f, size, size, color);
        }
    };
    float pivotY = baseY - height * 0.48f;
    float armX = cx + dir * width * 0.40f, armY = baseY - height;
    R.rect(cx - width * 0.5f, baseY - 6, width, 6, wood);
    beam(cx - width * 0.36f, baseY - 4, cx - width * 0.08f, pivotY, pl.w * 0.22f, wood);
    beam(cx + width * 0.36f, baseY - 4, cx + width * 0.08f, pivotY, pl.w * 0.22f, wood);
    beam(cx - width * 0.24f, baseY - height * 0.30f,
         cx + width * 0.24f, baseY - height * 0.30f, pl.w * 0.16f, trim);
    beam(cx, pivotY, armX, armY, pl.w * 0.24f, trim);
    R.rect(cx - pl.w * 0.22f, pivotY - pl.w * 0.22f, pl.w * 0.44f, pl.w * 0.44f, {0.82f, 0.62f, 0.24f, 1});
    R.rect(cx - pl.w * 0.11f, pivotY - pl.w * 0.11f, pl.w * 0.22f, pl.w * 0.22f, {0.28f, 0.18f, 0.12f, 1});
    R.rect(armX - pl.w * 0.30f, armY - pl.h * 0.12f, pl.w * 0.60f, pl.h * 0.18f, {0.72f, 0.43f, 0.19f, 1});
    R.rect(armX - pl.w * 0.30f, armY - pl.h * 0.25f, pl.w * 0.12f, pl.h * 0.2f, {0.84f, 0.62f, 0.25f, 1});
    R.rect(armX + pl.w * 0.18f, armY - pl.h * 0.25f, pl.w * 0.12f, pl.h * 0.2f, {0.84f, 0.62f, 0.25f, 1});
    float pulse = 0.75f + 0.25f * std::sin(time * 8.f);
    R.rect(pl.x - camX - 22, SY(pl.y) + 7, 44, 6, {1.f, 0.68f, 0.12f, pulse});
}

void Game::Impl::drawNetGrapple(Renderer& R) const {
    if (netEnemyHeld) {
        const Actor* captured = nullptr;
        for (const Jumper& jumper : jumpers) {
            if (jumper.netCaptured) {
                captured = &jumper.a;
                break;
            }
        }
        if (!captured) {
            for (const PatrolEnemy& enemy : patrolEnemies) {
                if (enemy.netCaptured) {
                    captured = &enemy.a;
                    break;
                }
            }
        }
        if (!captured) return;
        const auto netLine = [&](float x0, float y0, float x1, float y1,
                                 float size, Color color) {
            constexpr int segments = 7;
            for (int i = 0; i <= segments; ++i) {
                const float t = static_cast<float>(i) / segments;
                R.rect(x0 + (x1 - x0) * t - size * 0.5f,
                       y0 + (y1 - y0) * t - size * 0.5f,
                       size, size, color);
            }
        };
        const auto drawMesh = [&](float cx, float cy, float width, float height,
                                  float alpha) {
            const float left = cx - width * 0.5f;
            const float top = cy - height * 0.5f;
            const float right = left + width;
            const float bottom = top + height;
            const Color shadow{0.015f, 0.16f, 0.34f, alpha * 0.9f};
            const Color strand{0.18f, 0.94f, 1.f, alpha};
            R.rect(left, top, width, height, {0.04f, 0.48f, 0.82f, alpha * 0.22f});
            R.rect(left - 1.f, top - 1.f, width + 2.f, 3.f, shadow);
            R.rect(left - 1.f, bottom - 2.f, width + 2.f, 3.f, shadow);
            R.rect(left - 1.f, top - 1.f, 3.f, height + 2.f, shadow);
            R.rect(right - 2.f, top - 1.f, 3.f, height + 2.f, shadow);
            R.rect(left, top, width, 1.7f, strand);
            R.rect(left, bottom - 1.7f, width, 1.7f, strand);
            R.rect(left, top, 1.7f, height, strand);
            R.rect(right - 1.7f, top, 1.7f, height, strand);
            for (int column = 1; column < 5; ++column) {
                const float x = left + width * column / 5.f;
                R.rect(x, top, 1.1f, height, {0.42f, 0.98f, 1.f, alpha * 0.82f});
            }
            for (int row = 1; row < 4; ++row) {
                const float y = top + height * row / 4.f;
                R.rect(left, y, width, 1.1f, {0.42f, 0.98f, 1.f, alpha * 0.82f});
            }
            for (int row = 0; row < 3; ++row) {
                for (int column = 0; column < 4; ++column) {
                    const float x0 = left + width * column / 4.f;
                    const float x1 = x0 + width / 4.f;
                    const float y0 = top + height * row / 3.f;
                    const float y1 = y0 + height / 3.f;
                    netLine(x0, y0, x1, y1, 1.5f, strand);
                    netLine(x1, y0, x0, y1, 1.5f, strand);
                }
            }
            const float pulse = 0.72f + 0.28f * std::sin(time * 16.f);
            for (int knot = 0; knot < 4; ++knot) {
                const float x = left + width * (knot + 1) / 5.f;
                const float y = top + height * ((knot % 3) + 1) / 4.f;
                R.rect(x - 2.f, y - 2.f, 4.f, 4.f,
                       {0.95f, 1.f, 0.72f, alpha * pulse});
            }
        };

        const float targetX = captured->x - camX;
        const float targetY = SY(captured->y + captured->h * 0.5f);
        if (netCastTimer > 0.f) {
            const float progress = std::clamp(1.f - netCastTimer / 0.38f, 0.f, 1.f);
            const float startX = netCastStartX - camX;
            const float startY = SY(netCastStartY);
            const float endX = targetX;
            const float endY = targetY;
            for (int i = 0; i <= 20; ++i) {
                const float t = progress * i / 20.f;
                const float arc = std::sin(t * PI_F) * 38.f;
                const float x = startX + (endX - startX) * t;
                const float y = startY + (endY - startY) * t - arc;
                R.rect(x - 2.f, y - 2.f, 4.f, 4.f, {0.12f, 0.65f, 1.f, 0.42f});
                R.rect(x - 1.f, y - 1.f, 2.f, 2.f, {0.55f, 1.f, 1.f, 0.95f});
            }
            const float t = progress;
            const float headX = startX + (endX - startX) * t;
            const float headY = startY + (endY - startY) * t -
                                std::sin(t * PI_F) * 38.f;
            const float expand = 0.34f + progress * 0.88f;
            drawMesh(headX, headY, captured->w * expand,
                     captured->h * expand, 0.95f);
            R.rect(headX - 11.f, headY - 1.5f, 22.f, 3.f,
                   {0.8f, 1.f, 1.f, 0.72f});
            R.rect(headX - 1.5f, headY - 11.f, 3.f, 22.f,
                   {0.8f, 1.f, 1.f, 0.72f});
        } else {
            const float pulse = 1.f + 0.035f * std::sin(time * 8.f);
            drawMesh(targetX, targetY, captured->w * 1.55f * pulse,
                     captured->h * 1.55f * pulse, 0.95f);
        }
        return;
    }
    if (netTargetPlatform < 0 || netTargetPlatform >= static_cast<int>(plats.size())) return;
    const Platform& target = plats[netTargetPlatform];
    float x0 = pl.x - camX, y0 = SY(pl.y + pl.h * 0.65f);
    float x1 = target.x + target.w * 0.5f - camX, y1 = SY(target.y);
    for (int i = 0; i <= 16; i++) {
        float t = i / 16.f;
        float x = x0 + (x1 - x0) * t;
        float y = y0 + (y1 - y0) * t;
        R.rect(x - 1.5f, y - 1.5f, 3, 3, {0.82f, 0.95f, 1.f, 0.95f});
    }
    R.rect(x1 - 7, y1 - 3, 14, 3, {0.72f, 0.92f, 1.f, 1});
    R.rect(x1 - 2, y1 - 8, 4, 13, {0.72f, 0.92f, 1.f, 1});
}

void Game::Impl::drawPlatformPullRope(Renderer& R) const {
    if (platformPullTarget < 0 || platformPullTarget >= static_cast<int>(plats.size())) return;
    const Platform& target = plats[platformPullTarget];
    float x0 = pl.x + faceDir * pl.w * 0.35f - camX;
    float y0 = SY(pl.y + pl.h * 0.62f);
    float x1 = target.x + target.w * 0.5f - camX;
    float y1 = SY(target.y);
    for (int i = 0; i <= 18; i++) {
        float t = i / 18.f;
        float x = x0 + (x1 - x0) * t;
        float y = y0 + (y1 - y0) * t + std::sin(t * PI_F) * 18.f;
        R.rect(x - 1.5f, y - 1.5f, 3, 3, {0.95f, 0.78f, 0.38f, 1});
    }
    R.rect(x1 - 6, y1 - 2, 12, 4, {0.88f, 0.58f, 0.2f, 1});
    R.rect(x1 - 2, y1 - 8, 4, 8, {0.88f, 0.58f, 0.2f, 1});
}

void Game::Impl::drawSpacecar(Renderer& R) const {
    float sx = pl.x - camX, sy = SY(pl.y) + 5.f;
    R.quad(sx - 34, sy, 68, 16, {0.52f, 0.78f, 1.f, 1}, {0.16f, 0.36f, 0.82f, 1});
    R.rect(sx - 15, sy - 9, 29, 10, {0.35f, 0.88f, 1.f, 1});
    R.rect(sx + 18, sy + 4, 18, 5, {1.f, 0.82f, 0.28f, 1});
    R.rect(sx - 27, sy + 16, 11, 5, {0.3f, 0.9f, 1.f, 0.9f});
    R.rect(sx - 23, sy + 22, 7, 4, {0.65f, 0.85f, 1.f, 0.65f});
    R.rect(sx - 19, sy + 27, 4, 3, {0.85f, 0.92f, 1.f, 0.4f});
    R.rect(sx - 20, sy + 13, 14, 4, {0.10f, 0.15f, 0.32f, 1});
    R.rect(sx + 8, sy + 13, 14, 4, {0.10f, 0.15f, 0.32f, 1});
}

void Game::Impl::drawRocket(Renderer& R) const {
    float cx = pl.x - camX - faceDir * 13.f;
    float sy = SY(pl.y + pl.h * 0.78f);
    float flame = 0.7f + 0.3f * std::sin(time * 32.f);
    R.rect(cx - 7, sy, 14, 23, {0.75f, 0.22f, 0.16f, 1});
    R.rect(cx - 5, sy - 5, 10, 7, {0.78f, 0.84f, 0.9f, 1});
    R.rect(cx - 4, sy + 19, 8, 5, {0.25f, 0.28f, 0.34f, 1});
    R.rect(cx - 4, sy + 24, 8, 8 + 4 * flame, {1.f, 0.42f, 0.08f, flame});
    R.rect(cx - 2, sy + 24, 4, 6 + 3 * flame, {1.f, 0.88f, 0.32f, flame});
}

void Game::Impl::drawRivalTarget(Renderer& R, const Jumper& j) const {
    const float x = j.rivalTargetX - camX;
    const float y = SY(j.rivalTargetY);
    if (x < -40.f || x > W + 40.f || y < 40.f || y > H - 40.f) return;
    const float pulse = 0.65f + 0.35f * std::sin(time * 18.f);
    const Color warning{1.f, 0.18f, 0.34f, pulse};
    R.rect(x - 15.f, y - 2.f, 30.f, 4.f, warning);
    R.rect(x - 2.f, y - 15.f, 4.f, 30.f, warning);
    R.rect(x - 7.f, y - 7.f, 14.f, 14.f, {0.08f, 0.025f, 0.1f, 0.9f});
    R.rect(x - 3.f, y - 3.f, 6.f, 6.f, {1.f, 0.78f, 0.24f, pulse});
}

void Game::Impl::drawRivalMessage(Renderer& R) const {
    const float alpha = std::min(1.f, rivalMessageTimer);
    const std::string_view speaker = rivalMessageSpeaker;
    const bool benevolentVoice = speaker == "THE GOD OF THE WAY" ||
                                 speaker == "THE CHAINED SHADE";
    const float x = W * 0.5f - 310.f, y = arrived ? 28.f : 105.f;
    const Color panel = benevolentVoice ? Color{0.07f, 0.045f, 0.012f, 0.94f * alpha}
                                        : Color{0.035f, 0.015f, 0.09f, 0.9f * alpha};
    const Color accent = benevolentVoice ? Color{0.96f, 0.72f, 0.28f, alpha}
                                         : Color{0.92f, 0.18f, 0.42f, alpha};
    R.rect(x, y, 620.f, 72.f, panel);
    R.rect(x, y, 5.f, 72.f, accent);
    drawPrologueText(R, speaker, x + 24.f, y + 11.f, 1.5f, 572.f, 20.f,
                     benevolentVoice ? Color{1.f, 0.83f, 0.42f, alpha}
                                     : Color{1.f, 0.55f, 0.7f, alpha});
    drawPrologueText(R, rivalMessage, x + 24.f, y + 39.f, 1.7f, 572.f, 22.f,
                     {0.9f, 0.93f, 1.f, alpha});
}

void Game::Impl::drawPatrolEnemy(Renderer& R, const PatrolEnemy& enemy) const {
    if (enemy.dead) return;
    const Actor& actor = enemy.a;
    const float sx = actor.x - camX - actor.w * 0.5f;
    const float sy = SY(actor.y + actor.h);
    if (sx > W + 36.f || sx < -60.f || sy > H + 40.f || sy < -50.f) return;
    const float step = std::sin(worldTime * 9.f + actor.x * 0.025f) * 2.2f;
    const float flash = enemy.turnFlash > 0.f ? 0.28f : 0.f;
    const float gazeX = std::clamp((pl.x - actor.x) / 140.f, -1.f, 1.f);
    const float playerSy = SY(pl.y + pl.h);
    const float gazeY = std::clamp((playerSy - (sy + 14.f)) / 90.f, -1.f, 1.f);
    const float blinkPhase = std::fmod(worldTime * 0.72f + actor.x * 0.011f, 4.8f);
    const bool blinking = blinkPhase > 4.58f;
    const bool alerted = std::fabs(actor.x - pl.x) < 170.f &&
                         std::fabs(actor.y - pl.y) < 95.f;
    const Color shellTop = {0.65f + flash, 0.74f + flash * 0.5f, 0.34f, 1.f};
    const Color shellBottom{0.25f, 0.39f, 0.19f, 1.f};
    const Color leg{0.2f, 0.31f, 0.17f, 1.f};
    R.rect(sx - 4.f, sy + 8.f, actor.w + 8.f, actor.h - 4.f,
           {0.34f, 0.78f, 0.3f, 0.12f});
    for (int i = 0; i < 4; ++i) {
        const float legX = sx + 4.f + i * 7.f;
        const float offset = (i % 2 == 0 ? step : -step);
        R.rect(legX, sy + 18.f + std::fabs(offset) * 0.4f, 4.f, 8.f + offset, leg);
    }
    R.materialQuad(sx + 2.f, sy + 5.f, actor.w - 4.f, actor.h - 9.f,
                   shellTop, shellBottom, SurfaceMaterial::CreatureHide);
    R.rect(sx + 6.f, sy + 13.f, actor.w - 12.f, 3.f, {0.82f, 0.89f, 0.49f, 0.95f});
    const float eyeTop = sy + 12.f + gazeY * (alerted ? 1.f : 0.4f);
    const float eyeHeight = blinking ? 2.f : (alerted ? 7.f : 6.f);
    for (int eye = 0; eye < 2; ++eye) {
        const float eyeX = sx + 7.f + eye * (actor.w - 14.f);
        R.rect(eyeX, eyeTop, 5.f, eyeHeight, {0.95f, 1.f, 0.78f, 1.f});
        if (!blinking) {
            R.rect(eyeX + 1.5f + gazeX * 1.2f,
                   eyeTop + 1.5f + gazeY * 1.f, 2.f, 3.f,
                   {0.06f, 0.09f, 0.05f, 1.f});
        }
    }
    R.rect(sx + 8.f, sy + 25.f, 5.f, 3.f, {0.74f, 0.88f, 0.42f, 0.95f});
    R.rect(sx + actor.w - 13.f, sy + 25.f, 5.f, 3.f, {0.74f, 0.88f, 0.42f, 0.95f});
    if (enemy.turnFlash > 0.f)
        R.rect(sx - 3.f, sy + actor.h - 2.f, actor.w + 6.f, 2.f,
               {1.f, 0.84f, 0.28f, enemy.turnFlash / 0.18f});
}

void Game::Impl::drawJumper(Renderer& R, const Jumper& j) {
    if (j.dead) return;
    if (j.guardian && !prisonGuardAlive) return;
    const Actor& a = j.a;
    float sx = a.x - camX - a.w * 0.5f, sy = SY(a.y + a.h);
    if (sx > W + 40 || sx < -80 || sy > H + 60 || sy < -80) return;
    float alpha = (j.delay > 0) ? (0.35f + 0.25f * std::sin(time * 10.f)) : 1.f;
    if (j.guardian) {
        // The prison guardian is a gate warden from the underworld, not a
        // generic jumper: its broken halo marks the weak point before combat.
        const float haloPulse = 0.72f + 0.28f * std::sin(worldTime * 3.2f + j.seed);
        const float gaze = std::clamp((pl.x - a.x) / 100.f, -1.f, 1.f);
        R.rect(sx - 7.f, sy - 17.f, a.w + 14.f, 3.f,
               {0.95f, 0.59f, 0.19f, 0.44f * haloPulse});
        R.rect(sx - 7.f, sy - 23.f, 3.f, 9.f, {0.95f, 0.59f, 0.19f, 0.82f});
        R.rect(sx + a.w + 4.f, sy - 23.f, 3.f, 9.f, {0.95f, 0.59f, 0.19f, 0.82f});
        R.materialQuad(sx, sy, a.w, a.h,
                       {0.72f, 0.31f, 0.17f, alpha},
                       {0.24f, 0.075f, 0.12f, alpha},
                       SurfaceMaterial::CreatureHide);
        R.rect(sx - 2.f, sy - 5.f, a.w + 4.f, 8.f, {0.72f, 0.47f, 0.22f, alpha});
        // Cracked bronze breastplate and its ember sigil remain readable at
        // the game's small sprite scale.
        R.rect(sx + 4.f, sy + 24.f, a.w - 8.f, 7.f, {0.43f, 0.25f, 0.15f, alpha});
        R.rect(sx + a.w * 0.5f - 3.f, sy + 25.f, 6.f, 5.f,
               {1.f, 0.64f, 0.18f, alpha * haloPulse});
        R.rect(sx + 5, sy + 10, 7, 7, {1, 1, 1, alpha});
        R.rect(sx + a.w - 12, sy + 10, 7, 7, {1, 1, 1, alpha});
        R.rect(sx + 7.f + gaze * 1.5f, sy + 12, 3, 3, {0.1f, 0, 0, alpha});
        R.rect(sx + a.w - 10.f + gaze * 1.5f, sy + 12, 3, 3, {0.1f, 0, 0, alpha});
        R.rect(sx + 2.f, sy + 39.f, 4.f, 8.f, {0.16f, 0.07f, 0.1f, alpha});
        R.rect(sx + a.w - 6.f, sy + 39.f, 4.f, 8.f, {0.16f, 0.07f, 0.1f, alpha});
        return;
    }
    if (j.species == JumperSpecies::BEE) {
        const float wingBeat = std::fabs(std::sin(worldTime * 34.f + j.seed));
        const float wingHeight = 4.f + wingBeat * 7.f;
        const float bob = std::sin(worldTime * 5.f + j.seed) * 1.5f;
        const float bodyY = sy + 5.f + bob;
        const Color wing{0.78f, 0.94f, 1.f, 0.52f + wingBeat * 0.3f};
        const Color gold = j.stun > 0.f
            ? Color{0.55f, 0.48f, 0.22f, alpha} : Color{1.f, 0.72f, 0.12f, alpha};
        const Color dark{0.13f, 0.095f, 0.055f, alpha};
        R.quad(sx + 5.f, bodyY - wingHeight + 3.f, 10.f, wingHeight,
               {0.88f, 0.97f, 1.f, wing.a}, {0.45f, 0.78f, 0.94f, wing.a * 0.55f});
        R.quad(sx + a.w - 15.f, bodyY - wingHeight + 3.f, 10.f, wingHeight,
               {0.88f, 0.97f, 1.f, wing.a}, {0.45f, 0.78f, 0.94f, wing.a * 0.55f});
        R.quad(sx + 5.f, bodyY + 3.f, a.w - 10.f, a.h - 11.f,
               {1.f, 0.83f, 0.28f, alpha}, gold);
        R.rect(sx + 8.f, bodyY + 8.f, a.w - 16.f, 4.f, dark);
        R.rect(sx + 11.f, bodyY + 15.f, a.w - 18.f, 3.f, dark);
        R.rect(sx + 3.f, bodyY + 1.f, 8.f, 8.f, {0.2f, 0.13f, 0.07f, alpha});
        R.rect(sx + 4.f, bodyY + 3.f, 3.f, 3.f, {1.f, 0.3f, 0.2f, alpha});
        R.rect(sx + 1.f, bodyY - 3.f, 2.f, 6.f, dark);
        R.rect(sx + 8.f, bodyY - 4.f, 2.f, 6.f, dark);
        const float legSwing = std::sin(worldTime * 22.f + j.seed) * 2.f;
        R.rect(sx + 11.f, bodyY + a.h - 7.f, 2.f, 6.f + legSwing, dark);
        R.rect(sx + 19.f, bodyY + a.h - 7.f, 2.f, 6.f - legSwing, dark);
        R.rect(sx + 27.f, bodyY + a.h - 7.f, 2.f, 6.f + legSwing, dark);
        if (j.stun > 0.f) {
            R.rect(sx + 13.f, bodyY + 4.f, 2.f, 2.f, {1.f, 1.f, 0.82f, alpha});
            R.rect(sx + 19.f, bodyY + 4.f, 2.f, 2.f, {1.f, 1.f, 0.82f, alpha});
        }
        return;
    }
    if (j.stun > 0) {
        R.rect(sx - 4, sy + a.h * 0.55f, a.w + 8, a.h * 0.45f, {0.55f, 0.55f, 0.6f, 1});
        R.rect(sx + 5, sy + a.h * 0.65f, 7, 2, {1, 1, 1, 1});
        R.rect(sx + a.w - 12, sy + a.h * 0.65f, 7, 2, {1, 1, 1, 1});
        R.rect(sx + 7, sy + a.h * 0.65f - 1, 2, 4, {0.12f, 0.12f, 0.16f, 1});
        R.rect(sx + a.w - 10, sy + a.h * 0.65f - 1, 2, 4, {0.12f, 0.12f, 0.16f, 1});
        return;
    }
    if (j.rival) {
        const float pulse = 0.7f + 0.3f * std::sin(time * 8.f + j.seed);
        const Color aura{0.95f, 0.08f, 0.3f, 0.16f * pulse};
        const Color armor{0.15f, 0.07f, 0.24f, alpha};
        const Color bodyTop{0.42f, 0.13f, 0.62f, alpha};
        const Color bodyBottom{0.12f, 0.035f, 0.24f, alpha};
        R.rect(sx - 8.f, sy + 6.f, a.w + 16.f, a.h - 4.f, aura);
        R.materialQuad(sx, sy + 2.f, a.w, a.h - 2.f, bodyTop, bodyBottom,
                       SurfaceMaterial::PlayerArmor);
        R.rect(sx + 3.f, sy + 2.f, a.w - 6.f, 8.f, armor);
        R.rect(sx + 7.f, sy - 5.f, a.w - 14.f, 11.f, armor);
        R.rect(sx + 9.f, sy + 12.f, 7.f, 6.f, {1.f, 0.24f, 0.34f, pulse});
        R.rect(sx + a.w - 16.f, sy + 12.f, 7.f, 6.f, {1.f, 0.24f, 0.34f, pulse});
        const float gaze = std::clamp((pl.x - a.x) / 100.f, -1.f, 1.f);
        const float blinkPhase = std::fmod(time * 0.8f + j.seed, 4.9f);
        if (blinkPhase > 4.65f) {
            R.rect(sx + 9.f, sy + 14.f, 7.f, 2.f, {1.f, 0.94f, 0.72f, alpha});
            R.rect(sx + a.w - 16.f, sy + 14.f, 7.f, 2.f, {1.f, 0.94f, 0.72f, alpha});
        } else {
            R.rect(sx + 11.f + gaze, sy + 13.f, 3.f, 3.f,
                   {1.f, 0.94f, 0.72f, alpha});
            R.rect(sx + a.w - 14.f + gaze, sy + 13.f, 3.f, 3.f,
                   {1.f, 0.94f, 0.72f, alpha});
        }
        R.rect(sx + a.w * 0.5f - 3.f, sy - 12.f, 6.f, 9.f,
               {0.98f, 0.64f, 0.22f, alpha});
        if (j.armor > 0) {
            for (int plate = 0; plate < j.armor; plate++)
                R.rect(sx + 7.f + plate * 13.f, sy + a.h - 7.f, 10.f, 4.f,
                       {1.f, 0.68f, 0.2f, alpha});
        }
        if (j.rivalMode == RivalMode::WINDUP) {
            R.rect(sx - 5.f, sy - 9.f, a.w + 10.f, 3.f, {1.f, 0.2f, 0.32f, pulse});
        } else if (j.rivalMode == RivalMode::STRIKE) {
            R.rect(sx - 12.f, sy + 20.f, a.w + 24.f, 4.f, {1.f, 0.3f, 0.16f, pulse});
        }
        return;
    }
    Color top{0.95f, 0.25f, 0.30f, alpha};
    Color bottom{0.60f, 0.10f, 0.35f, alpha};
    switch (j.species) {
        case JumperSpecies::STALKER: break;
        case JumperSpecies::HOPPER:
            top = {0.34f, 0.88f, 0.42f, alpha}; bottom = {0.10f, 0.46f, 0.26f, alpha}; break;
        case JumperSpecies::DASHER:
            top = {1.f, 0.66f, 0.16f, alpha}; bottom = {0.82f, 0.27f, 0.08f, alpha}; break;
        case JumperSpecies::SPITTER:
            top = {0.75f, 0.42f, 0.96f, alpha}; bottom = {0.39f, 0.14f, 0.64f, alpha}; break;
        case JumperSpecies::BULWARK:
            top = {0.52f, 0.7f, 0.82f, alpha}; bottom = {0.22f, 0.36f, 0.53f, alpha}; break;
        case JumperSpecies::SKITTER:
            top = {1.f, 0.86f, 0.22f, alpha}; bottom = {0.76f, 0.48f, 0.08f, alpha}; break;
        case JumperSpecies::GLIDER:
            top = {0.25f, 0.88f, 0.89f, alpha}; bottom = {0.1f, 0.45f, 0.64f, alpha}; break;
        case JumperSpecies::BLINKER:
            top = {1.f, 0.42f, 0.75f, alpha}; bottom = {0.62f, 0.15f, 0.52f, alpha}; break;
        case JumperSpecies::FROSTLING:
            top = {0.68f, 0.92f, 1.f, alpha}; bottom = {0.28f, 0.56f, 0.86f, alpha}; break;
        case JumperSpecies::ALPHA:
            top = {0.72f, 0.12f, 0.16f, alpha}; bottom = {0.29f, 0.035f, 0.09f, alpha}; break;
        case JumperSpecies::WRAITH:
            top = {0.82f, 0.76f, 1.f, alpha}; bottom = {0.38f, 0.3f, 0.7f, alpha}; break;
        case JumperSpecies::TITAN:
            top = {0.56f, 0.32f, 0.72f, alpha}; bottom = {0.22f, 0.12f, 0.38f, alpha}; break;
        case JumperSpecies::TOXIC:
            top = {0.55f, 0.92f, 0.15f, alpha}; bottom = {0.16f, 0.47f, 0.12f, alpha}; break;
        case JumperSpecies::GALE:
            top = {0.66f, 0.94f, 1.f, alpha}; bottom = {0.18f, 0.53f, 0.75f, alpha}; break;
    }
    R.materialQuad(sx, sy, a.w, a.h, top, bottom,
                   SurfaceMaterial::CreatureHide);
    R.rect(sx + 2, sy - 6, 6, 8, top);
    R.rect(sx + a.w - 8, sy - 6, 6, 8, top);
    if ((j.species == JumperSpecies::DASHER || j.species == JumperSpecies::ALPHA) &&
        j.abilityTimer > 0.f) {
        R.rect(sx - 9, sy + 8, 7, 4, {1.f, 0.82f, 0.28f, alpha});
        R.rect(sx - 13, sy + 17, 9, 3, {1.f, 0.48f, 0.12f, alpha});
    } else if (j.species == JumperSpecies::HOPPER) {
        R.rect(sx + 8, sy - 11, 4, 8, top);
        R.rect(sx + a.w - 12, sy - 11, 4, 8, top);
    } else if ((j.species == JumperSpecies::BULWARK || j.species == JumperSpecies::TITAN) && j.armor > 0) {
        R.rect(sx + 3, sy + 3, a.w - 6, 8, {0.78f, 0.86f, 0.94f, alpha});
        R.rect(sx + 3, sy + 29, a.w - 6, 5, {0.78f, 0.86f, 0.94f, alpha});
    } else if (j.species == JumperSpecies::GLIDER) {
        R.rect(sx - 10, sy + 14, 12, 4, top);
        R.rect(sx + a.w - 2, sy + 14, 12, 4, top);
    } else if (j.species == JumperSpecies::SPITTER || j.species == JumperSpecies::FROSTLING) {
        R.rect(sx + a.w * 0.5f - 3, sy + 23, 6, 5, {0.08f, 0.08f, 0.12f, alpha});
    } else if (j.species == JumperSpecies::BLINKER && j.abilityTimer > 0.f) {
        R.rect(sx - 4, sy + 4, a.w + 8, 3, {1.f, 0.75f, 0.96f, alpha});
        R.rect(sx - 4, sy + a.h - 7, a.w + 8, 3, {1.f, 0.75f, 0.96f, alpha});
    } else if (j.species == JumperSpecies::WRAITH) {
        R.rect(sx - 5, sy + 5, a.w + 10, 3, {0.86f, 0.78f, 1.f, alpha});
    } else if (j.species == JumperSpecies::TOXIC) {
        R.rect(sx + 4, sy + 28, 5, 5, {0.8f, 1.f, 0.25f, alpha});
        R.rect(sx + a.w - 9, sy + 32, 5, 5, {0.8f, 1.f, 0.25f, alpha});
        R.rect(sx + a.w * 0.5f - 3, sy + 23, 6, 5, {0.08f, 0.08f, 0.12f, alpha});
    } else if (j.species == JumperSpecies::GALE) {
        R.rect(sx - 9, sy + 11, 10, 4, {0.84f, 1.f, 1.f, alpha});
        R.rect(sx + a.w - 1, sy + 20, 10, 4, {0.84f, 1.f, 1.f, alpha});
    } else if (j.species == JumperSpecies::ALPHA || j.species == JumperSpecies::TITAN) {
        R.rect(sx + 5, sy - 10, a.w - 10, 4, {1.f, 0.78f, 0.18f, alpha});
        R.rect(sx + a.w * 0.5f - 2, sy - 14, 4, 5, {1.f, 0.78f, 0.18f, alpha});
    }
    if (j.species == JumperSpecies::ALPHA && j.armor > 0) {
        R.rect(sx + 3, sy + 3, a.w - 6, 8, {0.92f, 0.5f, 0.16f, alpha});
        R.rect(sx + 3, sy + 35, a.w - 6, 5, {0.92f, 0.5f, 0.16f, alpha});
    }
    const float gazeX = std::clamp((pl.x - a.x) / 120.f, -1.f, 1.f);
    const float gazeY = std::clamp((pl.y - a.y) / 150.f, -1.f, 1.f);
    const float blinkPhase = std::fmod(time * 0.68f + j.seed * 0.27f, 5.f);
    const bool blinking = blinkPhase > 4.62f;
    const bool reacting = j.abilityTimer > 0.f || j.rivalMode == RivalMode::STRIKE;
    const float eyeHeight = blinking ? 2.f : (reacting ? 8.f : 7.f);
    const float eyeTop = sy + 10.f + gazeY * (reacting ? 1.2f : 0.6f);
    R.rect(sx + 5, eyeTop, 7, eyeHeight, {1, 1, 1, alpha});
    R.rect(sx + a.w - 12, eyeTop, 7, eyeHeight, {1, 1, 1, alpha});
    if (!blinking) {
        R.rect(sx + 6.5f + gazeX * 1.8f, eyeTop + 2.f + gazeY * 1.2f,
               4, 4, {0.1f, 0, 0, alpha});
        R.rect(sx + a.w - 10.5f + gazeX * 1.8f, eyeTop + 2.f + gazeY * 1.2f,
               4, 4, {0.1f, 0, 0, alpha});
    }
}

void Game::Impl::drawPrisoner(Renderer& R) const {
    if (prisonerFreed || prisonPlatformIndex < 0) return;
    const Platform& prison = plats[prisonPlatformIndex];
    float sx = prison.x + prison.w * 0.5f - 15.f - camX;
    float sy = SY(prison.y + 42.f);
    if (sx < -40 || sx > W + 40 || sy < -60 || sy > H + 20) return;
    R.materialQuad(sx, sy, 30, 34, {0.62f, 0.94f, 1.f, 1},
                   {0.32f, 0.66f, 0.94f, 1}, SurfaceMaterial::CreatureHide);
    R.rect(sx + 5, sy - 10, 20, 18, {0.82f, 0.88f, 0.78f, 1});
    R.rect(sx + 9, sy - 3, 3, 3, {0.08f, 0.12f, 0.2f, 1});
    R.rect(sx + 19, sy - 3, 3, 3, {0.08f, 0.12f, 0.2f, 1});
}

void Game::Impl::drawGhost(Renderer& R) const {
    float sx = ghostX - camX - 14.f, sy = SY(ghostY + 34.f);
    R.quad(sx, sy, 28, 34, {0.72f, 0.94f, 1.f, 0.72f}, {0.30f, 0.72f, 1.f, 0.45f});
    R.rect(sx + 5, sy + 10, 6, 6, {1.f, 1.f, 1.f, 0.9f});
    R.rect(sx + 17, sy + 10, 6, 6, {1.f, 1.f, 1.f, 0.9f});
    R.rect(sx + 7, sy + 12, 3, 3, {0.12f, 0.25f, 0.48f, 0.9f});
    R.rect(sx + 19, sy + 12, 3, 3, {0.12f, 0.25f, 0.48f, 0.9f});
}

void Game::Impl::drawPlayer(Renderer& R) {
    if (invuln > 0 && !arrived && respawnEffectTimer <= 0.f &&
        std::fmod(time, 0.2f) < 0.1f) return;
    float sx = pl.x - camX - pl.w * 0.5f, sy = SY(pl.y + pl.h);
    if (respawnEffectTimer > 0.f) {
        const float progress = 1.f - respawnEffectTimer / 0.85f;
        const float radius = 8.f + progress * 34.f;
        const float alpha = 0.78f * (1.f - progress);
        const float centerX = sx + pl.w * 0.5f;
        const float centerY = sy + pl.h * 0.5f;
        for (int i = 0; i < 24; ++i) {
            const float angle = 2.f * PI_F * i / 24.f;
            R.rect(centerX + std::cos(angle) * radius - 2.f,
                   centerY + std::sin(angle) * radius - 2.f, 4.f, 4.f,
                   {0.35f, 0.9f, 1.f, alpha});
        }
    }

    const PlayerPose pose = over ? PlayerPose::DEAD :
        playerHurtTimer > 0.f ? PlayerPose::HURT :
        pl.grounded && std::fabs(pl.vx) > 35.f ? PlayerPose::RUN :
        pl.grounded ? PlayerPose::IDLE :
        pl.vy >= 0.f ? PlayerPose::RISING : PlayerPose::FALLING;
    const float landing = pl.grounded
        ? 0.16f * std::clamp(landingSquashTimer / 0.22f, 0.f, 1.f) : 0.f;
    const float rising = pl.vy > 0.f
        ? std::max(std::clamp(pl.vy / 1200.f, 0.f, 0.12f),
                   0.04f * std::clamp(jumpStretchTimer / 0.18f, 0.f, 1.f))
        : 0.f;
    const float falling = pl.vy < 0.f
        ? std::clamp(-pl.vy / 1800.f, 0.f, 0.06f) : 0.f;
    const float stretch = rising * pl.h;
    const float squash = (landing + falling) * pl.h;
    const float widthExpansion = landing * pl.w * 0.24f;
    const float idleBreath = pose == PlayerPose::IDLE
        ? std::sin(time * 2.8f) * 1.3f : 0.f;
    const float airWidth = pose == PlayerPose::FALLING ? 2.f : 0.f;
    const float bodyX = sx - widthExpansion - airWidth;
    const float bodyWidth = pl.w + widthExpansion * 2.f + airWidth * 2.f;
    float bodyTop = sy - stretch + landing * pl.h * 0.15f - idleBreath;
    float bodyHeight = pl.h + stretch - squash;
    if (pose == PlayerPose::DEAD) {
        bodyTop = sy + pl.h * 0.42f;
        bodyHeight = pl.h * 0.52f;
    }
    const PlayerRoster::Profile& pilgrim = PlayerRoster::get(selectedCharacter);
    const Color armorTop = pose == PlayerPose::DEAD
        ? Color{0.20f, 0.25f, 0.34f, 0.9f} : pilgrim.armorTop;
    const Color armorBottom = pose == PlayerPose::DEAD
        ? Color{0.08f, 0.1f, 0.18f, 0.9f} : pilgrim.armorBottom;
    const bool tornadoActive = !pl.grounded && pl.vy < 0.f &&
                               pose != PlayerPose::DEAD;
    const float tornadoStrength = tornadoActive
        ? std::clamp(-tornadoSpin / (TORNADO_SPIN_SPEED * 0.10f), 0.f, 1.f) *
          (0.72f + 0.28f * std::clamp(-pl.vy / 900.f, 0.f, 1.f))
        : 0.f;
    auto drawTornadoRings = [&](bool frontSide) {
        if (tornadoStrength <= 0.001f) return;
        const float cx = sx + pl.w * 0.5f;
        const float cy = sy + pl.h * 0.5f;
        const float ringY[4] = {-0.52f, -0.20f, 0.10f, 0.40f};
        const float ringRX[4] = {0.60f, 0.92f, 0.86f, 0.62f};
        const float ringRY[4] = {0.11f, 0.16f, 0.14f, 0.10f};
        for (int i = 0; i < 4; ++i) {
            const float base = -tornadoSpin * 1.3f + i * 1.17f;
            for (int k = 0; k < 3; ++k) {
                const float a = base + k * (2.f * PI_F / 3.f) + i * 0.55f;
                const float ca = std::cos(a), sa = std::sin(a);
                if ((sa >= 0.f) != frontSide) continue;
                const float rx = pl.w * ringRX[i];
                const float ry = pl.h * ringRY[i];
                const float x = cx + ca * rx;
                const float y = cy + pl.h * ringY[i] + sa * ry;
                const float tangent = std::atan2(ca * ry, -sa * rx);
                const float depth = 0.55f + 0.45f * (0.5f + 0.5f * sa);
                const float len = (0.42f + 0.14f * std::sin(a * 2.f + i)) * pl.w;
                const float thick = 2.2f;
                R.setLocalRotation(x, y, tangent);
                R.rect(x - len * 0.62f, y - thick, len * 1.24f, thick * 2.f,
                       {0.48f, 0.82f, 1.f, 0.20f * depth * tornadoStrength});
                R.rect(x - len * 0.5f, y - thick * 0.5f, len, thick,
                       {0.84f, 0.97f, 1.f, 0.72f * depth * tornadoStrength});
                R.rect(x - len * 0.16f, y - thick * 0.3f, len * 0.32f, thick * 0.6f,
                       {1.f, 1.f, 1.f, 0.85f * depth * tornadoStrength});
                R.clearLocalRotation();
            }
        }
        // Helical wind ribbons forming the tapered funnel.
        const float funnelTop = cy - pl.h * 0.78f;
        const float funnelH = pl.h * 1.42f;
        auto funnelPoint = [&](float t, int ribbon, float& x, float& y,
                               float& side) {
            const float rx = pl.w * (1.02f - 0.62f * t);
            const float ry = pl.h * (0.17f - 0.10f * t);
            const float a = -tornadoSpin * 1.35f + ribbon * (2.f * PI_F / 3.f)
                          + t * 2.f * PI_F * 1.75f;
            x = cx + std::cos(a) * rx;
            y = funnelTop + funnelH * t + std::sin(a) * ry;
            side = std::sin(a);
        };
        constexpr int SEG = 12;
        for (int ribbon = 0; ribbon < 3; ++ribbon) {
            for (int seg = 0; seg < SEG; ++seg) {
                const float t0 = static_cast<float>(seg) / SEG;
                const float t1 = static_cast<float>(seg + 1) / SEG;
                float x0, y0, x1, y1, side0, side1;
                funnelPoint(t0, ribbon, x0, y0, side0);
                funnelPoint(t1, ribbon, x1, y1, side1);
                const float side = (side0 + side1) * 0.5f;
                if ((side >= 0.f) != frontSide) continue;
                const float mx = (x0 + x1) * 0.5f, my = (y0 + y1) * 0.5f;
                const float len = std::hypot(x1 - x0, y1 - y0) + 1.5f;
                const float angle = std::atan2(y1 - y0, x1 - x0);
                const float depth = 0.58f + 0.42f * (0.5f + 0.5f * side);
                const float taper = 0.45f +
                    0.55f * std::sin((t0 + t1) * 0.5f * PI_F);
                R.setLocalRotation(mx, my, angle);
                R.rect(mx - len * 0.55f, my - 2.f, len * 1.1f, 4.f,
                       {0.46f, 0.80f, 1.f, 0.16f * depth * taper * tornadoStrength});
                R.rect(mx - len * 0.5f, my - 1.f, len, 2.f,
                       {0.82f, 0.96f, 1.f, 0.58f * depth * taper * tornadoStrength});
                R.clearLocalRotation();
            }
        }
    };
    drawTornadoRings(false);
    bool yawSpinning = false;
    float yawCos = 1.f, yawSin = 0.f, yawScale = 1.f;
    if (!pl.grounded && pose != PlayerPose::DEAD) {
        float rotation = 0.f;
        if (airRollTimer > 0.f) {
            // Original takeoff/elevation spin.
            const float progress = std::clamp(
                1.f - airRollTimer / AIRBORNE_ROLL_DURATION, 0.f, 1.f);
            const float eased = progress * progress * (3.f - 2.f * progress);
            rotation = 2.f * PI_F * eased;
        }
        const float centerX = sx + pl.w * 0.5f;
        const float centerY = sy + pl.h * 0.5f;
        if (std::fabs(rotation) > 0.0001f)
            R.setLocalRotation(centerX, centerY, rotation);
        if (pl.vy < 0.f) {
            // Pirouette: spin around the vertical axis like a ballet dancer.
            yawSpinning = true;
            yawCos = std::cos(tornadoSpin);
            yawSin = std::sin(tornadoSpin);
            yawScale = (yawCos >= 0.f ? 1.f : -1.f) *
                       std::max(std::fabs(yawCos), 0.06f);
            R.setLocalScale(centerX, centerY, yawScale, 1.f);
            // Shade the turn (darker edge-on and from behind) so the flat
            // sprite reads as a lit 3D figure instead of a squashed card.
            const float shade = (0.68f + 0.32f * std::fabs(yawCos)) *
                                (yawCos < 0.f ? 0.84f : 1.f);
            R.setLocalShade(shade);
            // Depth slab: constant screen thickness behind the body so the
            // silhouette keeps volume when the front/back face goes edge-on.
            const float invScale = 1.f / std::fabs(yawScale);
            const float thickness = pl.w * 0.34f;
            const float slabW = thickness * invScale;
            const float slabX = centerX - slabW * 0.5f;
            const float slabTop = bodyTop - 2.f;
            const float slabH = bodyHeight + 4.f;
            R.rect(slabX, slabTop, slabW, slabH, {0.05f, 0.09f, 0.18f, 1.f});
            const float rimW = 2.4f * invScale;
            const bool rimOnRight = yawSin >= 0.f;
            const float rimX = rimOnRight
                ? centerX + slabW * 0.5f - rimW
                : centerX - slabW * 0.5f;
            R.rect(rimX, slabTop + 2.f, rimW, slabH - 4.f,
                   {0.36f, 0.64f, 1.f, 1.f});
        }
    }
    R.materialQuad(bodyX, bodyTop, bodyWidth, bodyHeight,
                   armorTop, armorBottom, SurfaceMaterial::PlayerArmor);
    if (yawSpinning) {
        const float bandX = bodyX + bodyWidth * (0.5f + 0.34f * yawSin) - 3.f;
        R.rect(bandX, bodyTop + 3.f, 6.f, bodyHeight - 8.f,
               {1.f, 1.f, 1.f, 0.13f});
    }
    R.rect(bodyX + 3, bodyTop - 4.f, bodyWidth - 6.f, 6.f, pilgrim.trim);
    const float armSwing = pose == PlayerPose::RUN ? std::sin(time * 14.f) * 4.f :
                           pose == PlayerPose::RISING ? -4.f :
                           pose == PlayerPose::FALLING ? 4.f : 0.f;
    const float armSpread = pose == PlayerPose::FALLING ? 3.f : 0.f;
    R.materialRect(bodyX - 2.f - armSpread, bodyTop + 4.f + armSwing, 4.f + armSpread, 13.f,
                   {0.17f, 0.42f, 0.8f, 1.f}, SurfaceMaterial::Metal);
    R.materialRect(bodyX + bodyWidth - 2.f, bodyTop + 4.f - armSwing, 4.f + armSpread, 13.f,
                   {0.17f, 0.42f, 0.8f, 1.f}, SurfaceMaterial::Metal);
    float leftFootOffset = 0.f, rightFootOffset = 0.f;
    float leftFootLift = 0.f, rightFootLift = 0.f;
    if (pose == PlayerPose::RUN) {
        const float stride = std::sin(time * 15.f);
        leftFootOffset = stride * 5.f;
        rightFootOffset = -stride * 5.f;
        leftFootLift = std::max(0.f, stride) * 7.f;
        rightFootLift = std::max(0.f, -stride) * 7.f;
    } else if (pose == PlayerPose::RISING) {
        leftFootOffset = -3.f;
        rightFootOffset = 3.f;
        leftFootLift = 6.f;
        rightFootLift = 9.f;
    } else if (pose == PlayerPose::FALLING) {
        leftFootOffset = -5.f;
        rightFootOffset = 5.f;
        leftFootLift = 1.f;
        rightFootLift = 3.f;
    } else if (pose == PlayerPose::HURT || pose == PlayerPose::DEAD) {
        leftFootOffset = -4.f;
        rightFootOffset = 4.f;
        leftFootLift = pose == PlayerPose::DEAD ? 0.f : 5.f;
        rightFootLift = pose == PlayerPose::DEAD ? 4.f : 0.f;
    } else {
        leftFootOffset = std::sin(time * 2.2f) * 1.5f;
        rightFootOffset = -leftFootOffset;
    }

    const float footBaseY = bodyTop + bodyHeight - 3.f;
    const float leftFootX = bodyX + bodyWidth * 0.28f + leftFootOffset;
    const float rightFootX = bodyX + bodyWidth * 0.72f + rightFootOffset;
    const Color bootColor{0.12f, 0.18f, 0.32f, 1.f};
    const Color soleColor = pilgrim.trim;
    if (doubleJumpThrustTimer > 0.f && !pl.grounded && pose != PlayerPose::DEAD) {
        const float pulse = 0.82f + 0.18f * std::sin(time * 47.f);
        const float fade = std::clamp(doubleJumpThrustTimer / 0.34f, 0.f, 1.f);
        const float plumeLength = (14.f + 18.f * pulse) * fade;
        for (float nozzleX : {leftFootX, rightFootX}) {
            R.rect(nozzleX - 4.f, footBaseY - 1.f, 8.f, plumeLength,
                   {1.f, 0.25f, 0.035f, 0.76f * fade});
            R.rect(nozzleX - 2.f, footBaseY, 4.f, plumeLength * 0.74f,
                   {1.f, 0.78f, 0.19f, 0.93f * fade});
            R.rect(nozzleX - 1.f, footBaseY + 1.f, 2.f, plumeLength * 0.42f,
                   {0.83f, 0.96f, 1.f, 0.96f * fade});
            R.rect(nozzleX - 3.f, footBaseY - 2.f, 6.f, 2.f,
                   {0.38f, 0.81f, 1.f, 0.9f * fade});
        }
    }
    R.materialRect(leftFootX - 2.f, footBaseY - 9.f - leftFootLift,
                   4.f, 8.f, {0.17f, 0.42f, 0.8f, 1.f}, SurfaceMaterial::Metal);
    R.materialRect(rightFootX - 2.f, footBaseY - 9.f - rightFootLift,
                   4.f, 8.f, {0.17f, 0.42f, 0.8f, 1.f}, SurfaceMaterial::Metal);
    R.materialRect(leftFootX - 5.f, footBaseY - 5.f - leftFootLift,
                   9.f, 5.f, bootColor, SurfaceMaterial::Metal);
    R.materialRect(rightFootX - 5.f, footBaseY - 5.f - rightFootLift,
                   9.f, 5.f, bootColor, SurfaceMaterial::Metal);
    R.rect(leftFootX - 5.f, footBaseY - 1.f - leftFootLift,
           9.f, 2.f, soleColor);
    R.rect(rightFootX - 5.f, footBaseY - 1.f - rightFootLift,
           9.f, 2.f, soleColor);
    float ex = (faceDir > 0) ? bodyWidth - 12.f : 4.f;
    if (pose == PlayerPose::DEAD) {
        R.rect(bodyX + ex, bodyTop + 8.f, 7.f, 2.f, {1.f, 0.36f, 0.34f, 1.f});
        R.rect(bodyX + ex, bodyTop + 12.f, 7.f, 2.f, {1.f, 0.36f, 0.34f, 1.f});
    } else if (yawSpinning && yawCos < 0.f) {
        // Back of the helmet while the turn faces away from the camera.
        R.rect(bodyX + 6.f, bodyTop + 6.f, bodyWidth - 12.f, 12.f,
               {0.06f, 0.10f, 0.20f, 1.f});
        R.rect(bodyX + 9.f, bodyTop + 9.f, bodyWidth - 18.f, 2.5f,
               {0.36f, 0.62f, 1.f, 1.f});
    } else {
        R.rect(bodyX + ex, bodyTop + 8.f, 8.f, 8.f, {1.f, 1.f, 1.f, 1.f});
        R.rect(bodyX + ex + (faceDir > 0 ? 3.f : 1.f), bodyTop + 10.f,
               4.f, 4.f, {0.05f, 0.05f, 0.15f, 1.f});
    }
    if (playerHurtTimer > 0.f) {
        const float alpha = 0.85f * std::clamp(playerHurtTimer / 0.24f, 0.f, 1.f);
        const Color flash{1.f, 0.18f, 0.12f, alpha};
        R.rect(bodyX - 2.f, bodyTop - 2.f, bodyWidth + 4.f, 2.f, flash);
        R.rect(bodyX - 2.f, bodyTop + bodyHeight, bodyWidth + 4.f, 2.f, flash);
        R.rect(bodyX - 2.f, bodyTop, 2.f, bodyHeight, flash);
        R.rect(bodyX + bodyWidth, bodyTop, 2.f, bodyHeight, flash);
    }
    if (maxAirJumps > 0 && airJumps > 0 && !pl.grounded)
        R.rect(sx + 8, sy + pl.h - 6, pl.w - 16, 4, {0.7f, 1.f, 0.8f, 0.9f});
    if (parachuteTimer > 0 && pl.vy < 0) {
        Color canopy{0.25f, 1.f, 0.55f, 1};
        R.rect(sx - 8, sy - 30, pl.w + 16, 4, canopy);
        R.rect(sx - 5, sy - 34, pl.w + 10, 4, canopy);
        R.rect(sx - 1, sy - 38, pl.w + 2, 4, canopy);
        R.rect(sx + 1, sy - 26, 2, 12, {0.92f, 0.98f, 1.f, 1});
        R.rect(sx + pl.w - 3, sy - 26, 2, 12, {0.92f, 0.98f, 1.f, 1});
    }
    if (freezeTimer > 0.f) {
        const float alpha = 0.35f + 0.2f * std::sin(time * 20.f);
        R.rect(sx - 3, sy + 2, pl.w + 6, 3, {0.62f, 0.94f, 1.f, alpha});
        R.rect(sx - 3, sy + pl.h - 5, pl.w + 6, 3, {0.62f, 0.94f, 1.f, alpha});
        R.rect(sx - 3, sy + 2, 3, pl.h - 4, {0.62f, 0.94f, 1.f, alpha});
        R.rect(sx + pl.w, sy + 2, 3, pl.h - 4, {0.62f, 0.94f, 1.f, alpha});
    }
    if (poisonTimer > 0.f) {
        const float alpha = 0.55f + 0.25f * std::sin(time * 12.f);
        R.rect(sx - 4, sy + 8, 3, 3, {0.55f, 1.f, 0.18f, alpha});
        R.rect(sx + pl.w + 1, sy + pl.h * 0.55f, 3, 3, {0.55f, 1.f, 0.18f, alpha});
    }
    if (shieldTimer > 0) {
        Color shield{0.25f, 0.85f, 1.f, 0.75f};
        R.rect(sx - 3, sy - 3, pl.w + 6, 2, shield);
        R.rect(sx - 3, sy + pl.h + 1, pl.w + 6, 2, shield);
        R.rect(sx - 3, sy - 3, 2, pl.h + 6, shield);
        R.rect(sx + pl.w + 1, sy - 3, 2, pl.h + 6, shield);
    }
    if (saberSlashTimer > 0.f) {
        const float progress = 1.f - saberSlashTimer / 0.24f;
        const float centerX = sx + pl.w * 0.5f;
        const float centerY = sy + pl.h * 0.58f;
        for (int i = 6; i >= 0; i--) {
            const float trail = std::clamp(progress - i * 0.09f, 0.f, 1.f);
            const float arc = std::sin(trail * PI_F);
            const float trailX = centerX + faceDir * (18.f + trail * 70.f);
            const float trailY = centerY - arc * 42.f;
            const float alpha = (0.32f - i * 0.035f) * std::sin(trail * PI_F);
            R.rect(trailX - 8.f, trailY - 8.f, 16.f, 16.f,
                   {0.08f, 0.52f, 1.f, alpha});
            R.rect(trailX - 4.f, trailY - 4.f, 8.f, 8.f,
                   {0.42f, 0.91f, 1.f, alpha * 1.7f});
        }

        const float pulse = 0.88f + 0.12f * std::sin(time * 52.f);
        const float dirX = faceDir * 0.78f;
        const float dirY = -0.626f;
        const float handX = centerX + faceDir * 8.f;
        const float handY = centerY + 5.f;
        const float bladeLength = 88.f;

        for (int i = 0; i < 16; i++) {
            const float along = 8.f + (i + 0.5f) * (bladeLength - 8.f) / 16.f;
            const float taper = 1.f - 0.36f * (along / bladeLength);
            const float px = handX + dirX * along;
            const float py = handY + dirY * along;
            const float haloSize = 21.f * taper * pulse;
            const float glowSize = 13.f * taper * pulse;
            const float bladeSize = 7.f * taper;
            R.rect(px - haloSize * 0.5f, py - haloSize * 0.5f,
                   haloSize, haloSize, {0.04f, 0.36f, 1.f, 0.12f * pulse});
            R.rect(px - glowSize * 0.5f, py - glowSize * 0.5f,
                   glowSize, glowSize, {0.08f, 0.78f, 1.f, 0.42f * pulse});
            R.rect(px - bladeSize * 0.5f, py - bladeSize * 0.5f,
                   bladeSize, bladeSize, {0.48f, 0.96f, 1.f, 0.96f});
            R.rect(px - bladeSize * 0.19f, py - bladeSize * 0.19f,
                   bladeSize * 0.38f, bladeSize * 0.38f, {1.f, 1.f, 1.f, 1.f});
        }

        const float emitterX = handX + dirX * 7.f;
        const float emitterY = handY + dirY * 7.f;
        R.rect(emitterX - 8.f, emitterY - 8.f, 16.f, 16.f,
               {0.12f, 0.17f, 0.28f, 1.f});
        R.rect(emitterX - 8.f, emitterY - 3.f, 16.f, 6.f,
               {0.46f, 0.58f, 0.76f, 1.f});
        R.rect(emitterX - 5.f, emitterY - 2.f, 10.f, 4.f,
               {0.2f, 0.84f, 1.f, 1.f});

        const float guardX = handX + dirX * 4.f;
        const float guardY = handY + dirY * 4.f;
        R.rect(guardX - 4.f, guardY - 11.f, 8.f, 22.f,
               {0.56f, 0.67f, 0.82f, 1.f});
        R.rect(guardX - 2.f, guardY - 9.f, 4.f, 18.f,
               {0.12f, 0.18f, 0.3f, 1.f});

        const float gripX = handX - faceDir * 12.f;
        const float gripY = handY + 7.f;
        R.rect(gripX - 10.f, gripY - 4.f, 20.f, 8.f,
               {0.12f, 0.15f, 0.23f, 1.f});
        R.rect(gripX - 7.f, gripY - 5.f, 3.f, 10.f,
               {0.66f, 0.75f, 0.88f, 1.f});
        R.rect(gripX - 1.f, gripY - 4.f, 2.f, 8.f,
               {0.44f, 0.54f, 0.69f, 1.f});
        R.rect(gripX + 5.f, gripY - 5.f, 3.f, 10.f,
               {0.66f, 0.75f, 0.88f, 1.f});
    }
    R.clearLocalRotation();

    if (tornadoStrength > 0.001f) {
        drawTornadoRings(true);
        const float cx = sx + pl.w * 0.5f;
        const float cy = sy + pl.h * 0.5f;
        // Dust motes and debris caught in the outer swirl.
        for (int i = 0; i < 10; ++i) {
            const float a = -tornadoSpin * 1.7f + i * 0.73f;
            const float rx = pl.w * (0.95f + (i % 3) * 0.18f);
            const float ry = pl.h * (0.09f + (i % 2) * 0.05f);
            const float x = cx + std::cos(a) * rx;
            const float y = cy + pl.h * (-0.62f + (i / 2) * 0.24f)
                              + std::sin(a) * ry;
            const float size = 1.8f + (i % 3) * 0.7f;
            const float twinkle = 0.55f + 0.45f * std::sin(time * 17.f + i * 2.1f);
            const bool golden = (i % 4 == 1);
            const Color c = golden
                ? Color{1.f, 0.86f, 0.46f, 0.72f * twinkle * tornadoStrength}
                : Color{0.78f, 0.95f, 1.f, 0.60f * twinkle * tornadoStrength};
            R.rect(x - size * 0.5f, y - size * 0.5f, size, size, c);
        }
    }
}

