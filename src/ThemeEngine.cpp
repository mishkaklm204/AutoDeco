#include "ThemeEngine.hpp"
#include <Geode/utils/file.hpp>
#include <matjson.hpp>

using namespace geode::prelude;

namespace autodeco {

namespace {
    // Reserved AutoDeco color channels (above standard player channels)
    constexpr int CH_BG       = 1000;
    constexpr int CH_GROUND   = 1001;
    constexpr int CH_LINE     = 1004;
    constexpr int CH_BLOCK    = 901;
    constexpr int CH_DETAIL   = 902;
    constexpr int CH_OUTLINE  = 903;
    constexpr int CH_GLOW     = 904;
    constexpr int CH_HAZARD   = 905;
    constexpr int CH_INTERACT = 906;
    constexpr int CH_PORTAL   = 907;
    constexpr int CH_DECO     = 908;

    ccColor3B parseHex(std::string const& hex, ccColor3B fallback) {
        if (hex.size() < 6) return fallback;
        std::string clean = (hex[0] == '#') ? hex.substr(1) : hex;
        if (clean.size() != 6) return fallback;
        try {
            unsigned int val = std::stoul(clean, nullptr, 16);
            return ccc3((val >> 16) & 0xFF, (val >> 8) & 0xFF, val & 0xFF);
        } catch (...) {
            return fallback;
        }
    }
}

ThemeEngine& ThemeEngine::get() {
    static ThemeEngine instance;
    if (instance.m_themes.empty()) {
        instance.reloadThemes();
    }
    return instance;
}

void ThemeEngine::reloadThemes() {
    m_themes = getBuiltinThemes();

    // Optional override from config directory: <geode>/config/<mod-id>/themes.json
    auto customPath = Mod::get()->getConfigDir() / "themes.json";
    if (!customPath.exists()) {
        return;
    }

    auto readRes = file::readString(customPath);
    if (!readRes) {
        log::warn("AutoDeco: failed to read custom themes.json: {}", readRes.unwrapErr());
        return;
    }

    auto jsonRes = matjson::parse(readRes.unwrap());
    if (!jsonRes || !jsonRes.unwrap().contains("themes")) {
        log::warn("AutoDeco: invalid themes.json format, using built-in themes");
        return;
    }

    std::vector<DecoTheme> parsed;
    for (auto const& item : jsonRes.unwrap()["themes"].asArray().unwrapOrDefault()) {
        DecoTheme t;
        t.id = item["id"].asString().unwrapOr("custom");
        t.name = item["name"].asString().unwrapOr(t.id);
        t.shortLabel = item["shortLabel"].asString().unwrapOr(t.name);
        t.styleMode = item["styleMode"].asString().unwrapOr("modern");

        auto pal = item["palette"];
        t.backgroundTop = parseHex(pal["backgroundTop"].asString().unwrapOr(""), ccc3(22, 40, 79));
        t.backgroundBottom = parseHex(pal["backgroundBottom"].asString().unwrapOr(""), ccc3(43, 94, 163));
        t.ground = parseHex(pal["ground"].asString().unwrapOr(""), ccc3(16, 32, 62));
        t.groundAccent = parseHex(pal["groundAccent"].asString().unwrapOr(""), ccc3(56, 189, 248));
        t.blockBase = parseHex(pal["blockBase"].asString().unwrapOr(""), ccc3(248, 250, 252));
        t.blockDetail = parseHex(pal["blockDetail"].asString().unwrapOr(""), ccc3(96, 165, 250));
        t.outline = parseHex(pal["outline"].asString().unwrapOr(""), ccc3(15, 23, 42));
        t.glow = parseHex(pal["glow"].asString().unwrapOr(""), ccc3(125, 211, 252));
        t.hazard = parseHex(pal["hazard"].asString().unwrapOr(""), ccc3(251, 113, 133));
        t.interactive = parseHex(pal["interactive"].asString().unwrapOr(""), ccc3(251, 191, 36));
        t.portal = parseHex(pal["portal"].asString().unwrapOr(""), ccc3(52, 211, 153));
        t.deco = parseHex(pal["deco"].asString().unwrapOr(""), ccc3(147, 197, 253));

        auto fx = item["effects"];
        t.glowIntensity = static_cast<int>(fx["glowIntensity"].asInt().unwrapOr(40));
        t.outlineWidth = static_cast<float>(fx["outlineWidth"].asDouble().unwrapOr(2.5));
        t.detailDensity = static_cast<int>(fx["detailDensity"].asInt().unwrapOr(70));
        t.blending = fx["blending"].asBool().unwrapOr(false);
        t.objectOpacity = static_cast<int>(fx["objectOpacity"].asInt().unwrapOr(100));

        auto mp = item["gdMapping"];
        t.mapping = {
            static_cast<int>(mp["gdBlockId"].asInt().unwrapOr(211)),
            static_cast<int>(mp["gdDetailId"].asInt().unwrapOr(917)),
            static_cast<int>(mp["gdSpikeId"].asInt().unwrapOr(8)),
            static_cast<int>(mp["gdSawId"].asInt().unwrapOr(88)),
            static_cast<int>(mp["gdGlowId"].asInt().unwrapOr(505)),
        };

        parsed.push_back(std::move(t));
    }

    if (!parsed.empty()) {
        m_themes = std::move(parsed);
        log::info("AutoDeco: loaded {} themes from themes.json", m_themes.size());
    }
}

const std::vector<DecoTheme>& ThemeEngine::getThemes() const {
    return m_themes;
}

const DecoTheme* ThemeEngine::findTheme(std::string const& id) const {
    for (auto const& t : m_themes) {
        if (t.id == id) return &t;
    }
    return m_themes.empty() ? nullptr : &m_themes.front();
}

void ThemeEngine::configureChannel(
    LevelSettingsObject* settings,
    int channelId,
    ccColor3B color,
    bool blending,
    float opacity
) {
    if (!settings || !settings->m_effectManager) return;
    if (auto* action = settings->m_effectManager->getColorAction(channelId)) {
        action->m_fromColor = color;
        action->m_toColor = color;
        action->m_blending = blending;
        action->m_fromOpacity = opacity;
        action->m_toOpacity = opacity;
    }
}

void ThemeEngine::saveSnapshot(LevelEditorLayer* editor) {
    m_snapshot.clear();
    if (!editor || !editor->m_objects) return;

    for (auto* obj : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!obj) continue;
        ObjectSnapshot snap;
        snap.objectId = obj->m_objectID;
        if (obj->m_baseColor) snap.baseColorId = obj->m_baseColor->m_colorID;
        if (obj->m_detailColor) snap.detailColorId = obj->m_detailColor->m_colorID;
        snap.opacity = obj->getOpacity() / 255.0f;
        auto c = obj->getColor();
        snap.baseR = c.r;
        snap.baseG = c.g;
        snap.baseB = c.b;
        m_snapshot[obj] = snap;
    }
}

bool ThemeEngine::matchesScope(GameObject* obj, ApplyOptions const& options) const {
    if (!obj) return false;
    switch (options.scope) {
        case ScopeMode::All:
            return true;
        case ScopeMode::Selected:
            return obj->m_isSelected;
        case ScopeMode::Group:
            return obj->m_groups && std::find(obj->m_groups->begin(), obj->m_groups->end(), options.targetGroupId) != obj->m_groups->end();
    }
    return true;
}

bool ThemeEngine::isCategoryEnabled(GameObject* obj, ApplyOptions const& options) const {
    switch (obj->m_objectType) {
        case GameObjectType::Solid:
            return options.styleBlocks;
        case GameObjectType::Slope:
            return options.styleSlopes;
        case GameObjectType::Hazard:
            return options.styleSpikes;
        case GameObjectType::AnimatedHazard:
            return options.styleSaws;
        case GameObjectType::YellowJumpPad:
        case GameObjectType::PinkJumpPad:
        case GameObjectType::RedJumpPad:
        case GameObjectType::GravityPad:
        case GameObjectType::YellowJumpRing:
        case GameObjectType::PinkJumpRing:
        case GameObjectType::RedJumpRing:
        case GameObjectType::GravityRing:
            return options.styleInteractives;
        case GameObjectType::InverseGravityPortal:
        case GameObjectType::NormalGravityPortal:
        case GameObjectType::ShipPortal:
        case GameObjectType::CubePortal:
        case GameObjectType::BallPortal:
        case GameObjectType::UfoPortal:
        case GameObjectType::WavePortal:
        case GameObjectType::RobotPortal:
        case GameObjectType::SpiderPortal:
            return options.stylePortals;
        default:
            return options.styleDeco;
    }
}

int ThemeEngine::resolveTargetObjectId(GameObject* obj, DecoTheme const& theme) const {
    // Only swap basic solid/spike/saw placeholders to keep custom art intact.
    if (obj->m_objectType == GameObjectType::Solid && obj->m_objectID <= 10) {
        return theme.mapping.blockId;
    }
    if (obj->m_objectType == GameObjectType::Hazard && (obj->m_objectID == 8 || obj->m_objectID == 39)) {
        return theme.mapping.spikeId;
    }
    if (obj->m_objectType == GameObjectType::AnimatedHazard && obj->m_objectID == 88) {
        return theme.mapping.sawId;
    }
    return obj->m_objectID;
}

void ThemeEngine::attachGlowIfNeeded(LevelEditorLayer* editor, GameObject* obj, DecoTheme const& theme) {
    if (!editor || theme.mapping.glowId <= 0 || theme.glowIntensity < 45) return;
    if (obj->m_objectType != GameObjectType::Solid) return;

    // Spawn a soft glow sprite directly behind solid blocks on its dedicated channel.
    if (auto* glowObj = editor->createObject(theme.mapping.glowId, obj->getPosition(), false)) {
        if (glowObj->m_baseColor) glowObj->m_baseColor->m_colorID = CH_GLOW;
        glowObj->setScale(1.15f + (theme.glowIntensity / 250.0f));
        glowObj->setZOrder(-2);
        glowObj->m_objectType = GameObjectType::Decoration;
        m_spawnedGlowObjects.push_back(glowObj);
    }
}

int ThemeEngine::applyTheme(
    LevelEditorLayer* editor,
    DecoTheme const& theme,
    ApplyOptions const& options
) {
    if (!editor || !editor->m_objects) return 0;

    if (Mod::get()->getSettingValue<bool>("save-undo-snapshot") && m_snapshot.empty()) {
        saveSnapshot(editor);
    }

    // Clear previously spawned AutoDeco glow overlays before re-styling
    for (auto* oldGlow : m_spawnedGlowObjects) {
        if (oldGlow) editor->removeObject(oldGlow, false);
    }
    m_spawnedGlowObjects.clear();

    // Update level color channels
    auto* settings = editor->m_levelSettings;
    float baseOpacity = std::clamp(theme.objectOpacity / 100.0f, 0.2f, 1.0f);
    float glowOpacity = std::clamp(theme.glowIntensity / 120.0f, 0.0f, 0.9f);

    if (options.recolorBackground) {
        configureChannel(settings, CH_BG, theme.backgroundTop, false, 1.0f);
    }
    if (options.recolorGround) {
        configureChannel(settings, CH_GROUND, theme.ground, false, 1.0f);
        configureChannel(settings, CH_LINE, theme.groundAccent, theme.blending, 1.0f);
    }

    configureChannel(settings, CH_BLOCK, theme.blockBase, false, baseOpacity);
    configureChannel(settings, CH_DETAIL, theme.blockDetail, theme.blending, baseOpacity);
    configureChannel(settings, CH_OUTLINE, theme.outline, false, 1.0f);
    configureChannel(settings, CH_GLOW, theme.glow, true, glowOpacity);
    configureChannel(settings, CH_HAZARD, theme.hazard, theme.blending, 1.0f);
    configureChannel(settings, CH_INTERACT, theme.interactive, theme.blending, 1.0f);
    configureChannel(settings, CH_PORTAL, theme.portal, theme.blending, 1.0f);
    configureChannel(settings, CH_DECO, theme.deco, theme.blending, baseOpacity * 0.85f);

    int affected = 0;
    bool shouldSwap = options.mode != ApplyMode::ColorsOnly;

    for (auto* obj : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!obj || !matchesScope(obj, options) || !isCategoryEnabled(obj, options)) {
            continue;
        }

        if (shouldSwap) {
            int newId = resolveTargetObjectId(obj, theme);
            if (newId != obj->m_objectID) {
                obj->m_objectID = newId;
            }
        }

        // Assign AutoDeco color channels per object category
        int targetBase = CH_BLOCK;
        int targetDetail = CH_DETAIL;

        switch (obj->m_objectType) {
            case GameObjectType::Solid:
            case GameObjectType::Slope:
                targetBase = CH_BLOCK;
                targetDetail = theme.blending ? CH_OUTLINE : CH_DETAIL;
                break;
            case GameObjectType::Hazard:
            case GameObjectType::AnimatedHazard:
                targetBase = CH_HAZARD;
                targetDetail = CH_OUTLINE;
                break;
            case GameObjectType::YellowJumpPad:
            case GameObjectType::PinkJumpPad:
            case GameObjectType::RedJumpPad:
            case GameObjectType::GravityPad:
            case GameObjectType::YellowJumpRing:
            case GameObjectType::PinkJumpRing:
            case GameObjectType::RedJumpRing:
            case GameObjectType::GravityRing:
                targetBase = CH_INTERACT;
                targetDetail = CH_GLOW;
                break;
            case GameObjectType::InverseGravityPortal:
            case GameObjectType::NormalGravityPortal:
            case GameObjectType::ShipPortal:
            case GameObjectType::CubePortal:
            case GameObjectType::BallPortal:
            case GameObjectType::UfoPortal:
            case GameObjectType::WavePortal:
            case GameObjectType::RobotPortal:
            case GameObjectType::SpiderPortal:
                targetBase = CH_PORTAL;
                targetDetail = CH_GLOW;
                break;
            default:
                targetBase = CH_DECO;
                targetDetail = CH_GLOW;
                break;
        }

        if (obj->m_baseColor) obj->m_baseColor->m_colorID = targetBase;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = targetDetail;
        obj->setOpacity(static_cast<GLubyte>(baseOpacity * 255));
        obj->updateMainColor();
        obj->updateSecondaryColor();

        if (options.spawnGlow && options.mode != ApplyMode::ColorsOnly) {
            attachGlowIfNeeded(editor, obj, theme);
        }

        affected++;
    }

    editor->updateObjectColors(editor->m_objects);
    editor->m_editorUI->updateButtons();
    log::info("AutoDeco: applied theme '{}' to {} objects", theme.id, affected);
    return affected;
}

bool ThemeEngine::restoreSnapshot(LevelEditorLayer* editor) {
    if (!editor || m_snapshot.empty()) return false;

    for (auto* glowObj : m_spawnedGlowObjects) {
        if (glowObj) editor->removeObject(glowObj, false);
    }
    m_spawnedGlowObjects.clear();

    for (auto const& [obj, snap] : m_snapshot) {
        if (!obj) continue;
        obj->m_objectID = snap.objectId;
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = snap.baseColorId;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = snap.detailColorId;
        obj->setOpacity(static_cast<GLubyte>(snap.opacity * 255));
        obj->setColor(ccc3(snap.baseR, snap.baseG, snap.baseB));
        obj->updateMainColor();
        obj->updateSecondaryColor();
    }

    m_snapshot.clear();
    editor->updateObjectColors(editor->m_objects);
    return true;
}

} // namespace autodeco
