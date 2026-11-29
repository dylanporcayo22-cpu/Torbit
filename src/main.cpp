#include <Geode/Geode.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// ---------------------------------------------------------------
// Optimizaciones
// ---------------------------------------------------------------

// Desactiva partículas: se salta tanto la actualización como el dibujado.
class $modify(OptParticles, CCParticleSystemQuad) {
    void update(float dt) {
        if (Mod::get()->getSettingValue<bool>("disable-particles")) return;
        CCParticleSystemQuad::update(dt);
    }

    void draw() {
        if (Mod::get()->getSettingValue<bool>("disable-particles")) return;
        CCParticleSystemQuad::draw();
    }
};

// Libera texturas sin usar al salir de un nivel.
class $modify(OptPlayLayer, PlayLayer) {
    void onQuit() {
        PlayLayer::onQuit();
        if (Mod::get()->getSettingValue<bool>("clear-textures")) {
            CCTextureCache::sharedTextureCache()->removeUnusedTextures();
        }
    }
};

// ---------------------------------------------------------------
// Contador de FPS
// ---------------------------------------------------------------

class FPSCounter : public CCNode {
protected:
    CCLabelBMFont* m_label = nullptr;
    float m_elapsed = 0.f;
    int m_frames = 0;

    bool init() override {
        if (!CCNode::init()) return false;

        m_label = CCLabelBMFont::create("FPS: --", "bigFont.fnt");
        m_label->setAnchorPoint({0.f, 1.f}); // esquina superior izquierda del texto
        this->addChild(m_label);

        this->scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        bool enabled = Mod::get()->getSettingValue<bool>("show-fps");
        m_label->setVisible(enabled);
        if (!enabled) {
            m_elapsed = 0.f;
            m_frames = 0;
            return;
        }

        // Apariencia y posición (se aplican en vivo al cambiar los ajustes).
        m_label->setScale(static_cast<float>(
            Mod::get()->getSettingValue<double>("fps-scale")
        ));
        m_label->setColor(Mod::get()->getSettingValue<ccColor3B>("fps-color"));
        m_label->setOpacity(static_cast<GLubyte>(
            Mod::get()->getSettingValue<int64_t>("fps-opacity")
        ));
        auto winSize = CCDirector::get()->getWinSize();
        m_label->setPosition({5.f, winSize.height - 5.f});

        m_frames++;
        m_elapsed += dt;

        // Refresca el texto cada medio segundo para que sea legible.
        if (m_elapsed >= 0.5f) {
            int fps = static_cast<int>(m_frames / m_elapsed + 0.5f);
            m_label->setString(fmt::format("FPS: {}", fps).c_str());
            m_elapsed = 0.f;
            m_frames = 0;
        }
    }

public:
    static FPSCounter* create() {
        auto ret = new FPSCounter();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// Crea el contador una sola vez y lo mantiene visible en todas las escenas.
class $modify(OptMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        static bool created = false;
        if (!created) {
            created = true;
            auto counter = FPSCounter::create();
            counter->setID("fps-counter"_spr);
            SceneManager::get()->keepAcrossScenes(counter);
        }
        return true;
    }
};
