#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <array>
#include <string>
#include <string_view>

using namespace geode::prelude;

namespace {

struct LabelPosition {
    std::string_view name;
    // The point of the screen the label sits at, and of the label itself:
    // 0 is the left or bottom side, 1 the right or top side.
    float anchorX, anchorY;
    float offsetX, offsetY;
};

// The names are the values of the "label-position" setting, with its default first.
constexpr std::array kPositions{
    LabelPosition{"Top Right", 1.f, 1.f, -10.f, -20.f}, // Below the percentage of the game.
    LabelPosition{"Top Middle", 0.5f, 1.f, 0.f, -20.f}, // Below the progress bar.
    LabelPosition{"Middle Left", 0.f, 0.5f, 10.f, 0.f},
    LabelPosition{"Middle Right", 1.f, 0.5f, -10.f, 0.f},
    LabelPosition{"Bottom Left", 0.f, 0.f, 10.f, 10.f},
    LabelPosition{"Bottom Middle", 0.5f, 0.f, 0.f, 10.f},
    LabelPosition{"Bottom Right", 1.f, 0.f, -10.f, 10.f},
};

void placeLabel(CCNode* label) {
    auto const name = Mod::get()->getSettingValue<std::string>("label-position");
    auto position = std::ranges::find(kPositions, name, &LabelPosition::name);
    if (position == kPositions.end()) {
        // Geode does not check the value it loads from the save file.
        position = kPositions.begin();
        log::warn("Unknown label position \"{}\", using \"{}\"", name, position->name);
    }
    auto const screen = CCDirector::get()->getWinSize();

    label->setAnchorPoint({position->anchorX, position->anchorY});
    label->setPosition({
        screen.width * position->anchorX + position->offsetX,
        screen.height * position->anchorY + position->offsetY,
    });
}

std::string labelText(float percent) {
    if (Mod::get()->getSettingValue<bool>("show-decimals")) {
        return fmt::format("Last: {:.2f}%", percent);
    }
    // Rounded down, like the percentage of the game itself.
    return fmt::format("Last: {}%", static_cast<int>(percent));
}

} // namespace

class $modify(LastAttemptPlayLayer, PlayLayer) {
    struct Fields {
        float m_lastPercent = 0.f;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        // Platformer levels have no percentage.
        if (level->isPlatformer()) return true;

        auto label = CCLabelBMFont::create(labelText(0.f).c_str(), "bigFont.fnt");
        placeLabel(label);
        label->setScale(0.5f);
        label->setOpacity(180);
        label->setID("last-attempt-label"_spr);
        this->addChild(label, 1000); // On top of everything else.
        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        // The game also calls this without killing the player, as a check for cheats.
        bool const wasDead = m_player1->m_isDead;
        PlayLayer::destroyPlayer(player, object);
        if (!wasDead && m_player1->m_isDead) {
            m_fields->m_lastPercent = this->getCurrentPercent();
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        if (auto label = typeinfo_cast<CCLabelBMFont*>(this->getChildByID("last-attempt-label"_spr))) {
            label->setString(labelText(m_fields->m_lastPercent).c_str());
        }
    }
};
