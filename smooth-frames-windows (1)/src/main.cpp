#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <cmath>

using namespace geode::prelude;

// ---- Estado ----------------------------------------------------------------
static float   g_accum = 0.f;
static CCPoint g_prev1 = ccp(0, 0), g_cur1 = ccp(0, 0);
static CCPoint g_prev2 = ccp(0, 0), g_cur2 = ccp(0, 0);
static CCPoint g_off1 = ccp(0, 0), g_off2 = ccp(0, 0), g_offCam = ccp(0, 0);
static bool    g_applied = false;

// ---- Utilidades ------------------------------------------------------------
static bool isEnabled() {
    return Mod::get()->getSettingValue<bool>("enabled");
}

static float tickStep() {
    return 1.f / static_cast<float>(Mod::get()->getSettingValue<int64_t>("physics-tps"));
}

static void applyFps() {
    if (!isEnabled()) return;
    auto fps = Mod::get()->getSettingValue<int64_t>("target-fps");
    CCApplication::sharedApplication()->setAnimationInterval(1.0 / static_cast<double>(fps));
}

static CCPoint posOf(PlayerObject* p, CCPoint fallback) {
    return p ? p->getPosition() : fallback;
}

// Descarta saltos grandes (muerte, portales, teletransportes)
static CCPoint clampDelta(CCPoint d) {
    if (std::fabs(d.x) > 60.f || std::fabs(d.y) > 60.f) return ccp(0, 0);
    return d;
}

static void undoVisual(PlayLayer* pl) {
    if (!g_applied || !pl) return;
    if (pl->m_player1) pl->m_player1->setPosition(ccp(
        pl->m_player1->getPositionX() - g_off1.x, pl->m_player1->getPositionY() - g_off1.y));
    if (pl->m_player2) pl->m_player2->setPosition(ccp(
        pl->m_player2->getPositionX() - g_off2.x, pl->m_player2->getPositionY() - g_off2.y));
    if (pl->m_objectLayer) pl->m_objectLayer->setPosition(ccp(
        pl->m_objectLayer->getPositionX() - g_offCam.x, pl->m_objectLayer->getPositionY() - g_offCam.y));
    g_off1 = g_off2 = g_offCam = ccp(0, 0);
    g_applied = false;
}

static void resetState(PlayLayer* pl) {
    g_accum = 0.f;
    g_off1 = g_off2 = g_offCam = ccp(0, 0);
    g_applied = false;
    g_prev1 = g_cur1 = posOf(pl ? pl->m_player1 : nullptr, ccp(0, 0));
    g_prev2 = g_cur2 = posOf(pl ? pl->m_player2 : nullptr, ccp(0, 0));
}

// ---- Carga del mod ---------------------------------------------------------
$on_mod(Loaded) {
    applyFps();
    listenForSettingChanges<int64_t>("target-fps", [](int64_t) { applyFps(); });
    listenForSettingChanges<bool>("enabled", [](bool) { applyFps(); });
}

// GD puede reponer el intervalo al abrir el menú: se reaplica
class $modify(SmoothMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        applyFps();
        return true;
    }
};

// ---- Física a paso fijo + interpolación visual -----------------------------
class $modify(SmoothScheduler, CCScheduler) {
    void update(float dt) {
        auto pl = PlayLayer::get();
        if (!isEnabled() || !pl || !pl->m_player1) {
            g_accum = 0.f;
            g_applied = false;
            return CCScheduler::update(dt);
        }

        undoVisual(pl);

        float s = tickStep();
        g_accum += dt;
        if (g_accum > s * 8.f) g_accum = s * 8.f;

        while (g_accum >= s) {
            g_prev1 = posOf(pl->m_player1, g_prev1);
            g_prev2 = posOf(pl->m_player2, g_prev2);
            CCScheduler::update(s);
            g_cur1 = posOf(pl->m_player1, g_cur1);
            g_cur2 = posOf(pl->m_player2, g_cur2);
            g_accum -= s;
        }

        float t = g_accum / s;
        CCPoint o1 = clampDelta(ccp((g_prev1.x - g_cur1.x) * (1.f - t), (g_prev1.y - g_cur1.y) * (1.f - t)));
        CCPoint o2 = clampDelta(ccp((g_prev2.x - g_cur2.x) * (1.f - t), (g_prev2.y - g_cur2.y) * (1.f - t)));
        CCPoint cam = ccp(-o1.x, 0);

        pl->m_player1->setPosition(ccp(pl->m_player1->getPositionX() + o1.x, pl->m_player1->getPositionY() + o1.y));
        if (pl->m_player2) pl->m_player2->setPosition(ccp(pl->m_player2->getPositionX() + o2.x, pl->m_player2->getPositionY() + o2.y));
        if (pl->m_objectLayer) pl->m_objectLayer->setPosition(ccp(pl->m_objectLayer->getPositionX() + cam.x, pl->m_objectLayer->getPositionY()));

        g_off1 = o1;
        g_off2 = o2;
        g_offCam = cam;
        g_applied = true;
    }
};

// ---- Reinicio al morir/reiniciar -------------------------------------------
class $modify(SmoothPlayLayer, PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();
        resetState(this);
    }
};
