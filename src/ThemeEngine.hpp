#pragma once

#include "ThemesData.hpp"
#include <Geode/Geode.hpp>
#include <unordered_map>

namespace autodeco {

enum class ScopeMode {
    All,
    Selected,
    Group
};

enum class ApplyMode {
    Full,
    ColorsOnly,
    SwapAndGlow
};

struct ApplyOptions {
    ScopeMode scope = ScopeMode::All;
    ApplyMode mode = ApplyMode::Full;
    int targetGroupId = 1;

    bool styleBlocks = true;
    bool styleSlopes = true;
    bool styleSpikes = true;
    bool styleSaws = true;
    bool styleInteractives = true;
    bool stylePortals = true;
    bool styleDeco = true;

    bool recolorBackground = true;
    bool recolorGround = true;
    bool spawnGlow = true;
};

struct ObjectSnapshot {
    int baseColorId = 0;
    int detailColorId = 0;
    float opacity = 1.0f;
    GLubyte baseR = 255, baseG = 255, baseB = 255;
    int objectId = 0;
};

class ThemeEngine {
public:
    static ThemeEngine& get();

    // Loads themes.json from mod config/resources, falls back to compiled presets.
    void reloadThemes();
    const std::vector<DecoTheme>& getThemes() const;
    const DecoTheme* findTheme(std::string const& id) const;

    // Applies the selected theme to LevelEditorLayer objects and returns modified count.
    int applyTheme(LevelEditorLayer* editor, DecoTheme const& theme, ApplyOptions const& options);

    // Restores the saved snapshot taken before the last applyTheme call.
    bool restoreSnapshot(LevelEditorLayer* editor);
    bool hasSnapshot() const { return !m_snapshot.empty(); }

private:
    ThemeEngine() = default;
    void saveSnapshot(LevelEditorLayer* editor);
    bool matchesScope(GameObject* obj, ApplyOptions const& options) const;
    bool isCategoryEnabled(GameObject* obj, ApplyOptions const& options) const;
    void configureChannel(LevelSettingsObject* settings, int channelId, cocos2d::ccColor3B color, bool blending, float opacity);
    int resolveTargetObjectId(GameObject* obj, DecoTheme const& theme) const;
    void attachGlowIfNeeded(LevelEditorLayer* editor, GameObject* obj, DecoTheme const& theme);

    std::vector<DecoTheme> m_themes;
    std::unordered_map<GameObject*, ObjectSnapshot> m_snapshot;
    std::vector<GameObject*> m_spawnedGlowObjects;
};

} // namespace autodeco
