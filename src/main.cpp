#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include "ThemeEngine.hpp"

using namespace geode::prelude;
using namespace autodeco;

class AutoDecoPopup : public geode::Popup {
protected:
    LevelEditorLayer* m_editor = nullptr;
    std::string m_selectedThemeId;
    ScopeMode m_scope = ScopeMode::All;

    bool init(LevelEditorLayer* editor) {
        if (!Popup::init(380.f, 240.f)) return false;

        m_editor = editor;
        m_selectedThemeId = Mod::get()->getSettingValue<std::string>("default-theme");

        this->setTitle("AutoDeco — Стили декора");
        auto contentSize = m_mainLayer->getContentSize();

        auto* gridMenu = CCMenu::create();
        gridMenu->setContentSize({ contentSize.width - 36.f, 140.f });
        gridMenu->setPosition({ contentSize.width / 2.f, contentSize.height / 2.f + 16.f });

        auto const& themes = ThemeEngine::get().getThemes();
        for (size_t i = 0; i < themes.size(); ++i) {
            auto const& theme = themes[i];
            auto* btnSpr = ButtonSprite::create(
                theme.shortLabel.c_str(),
                92,
                true,
                "goldFont.fnt",
                "GJ_button_01.png",
                28.f,
                0.7f
            );
            auto* btn = CCMenuItemSpriteExtra::create(
                btnSpr,
                this,
                menu_selector(AutoDecoPopup::onSelectTheme)
            );
            btn->setID(fmt::format("autodeco-theme-{}", theme.id));
            btn->setUserObject("theme-id", CCString::create(theme.id));
            gridMenu->addChild(btn);
        }

        auto* layout = AxisLayout::create(Axis::Row);
        layout->setGap(8.f);
        layout->setAutoScale(false);
        layout->setGrowCrossAxis(true);
        layout->setCrossAxisLineAlignment(AxisAlignment::Center);
        gridMenu->setLayout(layout);
        m_mainLayer->addChild(gridMenu);

        // Action row: Scope toggle + Apply + Restore Snapshot
        auto* actionsMenu = CCMenu::create();
        actionsMenu->setPosition({ contentSize.width / 2.f, 34.f });

        auto* scopeBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(this->scopeLabel(), "goldFont.fnt", "GJ_button_04.png", 0.7f),
            this,
            menu_selector(AutoDecoPopup::onCycleScope)
        );
        scopeBtn->setID("autodeco-scope-btn");

        auto* applyBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Применить", "goldFont.fnt", "GJ_button_01.png", 0.8f),
            this,
            menu_selector(AutoDecoPopup::onApply)
        );
        applyBtn->setID("autodeco-apply-btn");

        auto* undoBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Откатить", "goldFont.fnt", "GJ_button_06.png", 0.75f),
            this,
            menu_selector(AutoDecoPopup::onRestore)
        );
        undoBtn->setID("autodeco-undo-btn");

        actionsMenu->addChild(scopeBtn);
        actionsMenu->addChild(applyBtn);
        actionsMenu->addChild(undoBtn);
        actionsMenu->alignItemsHorizontallyWithPadding(12.f);
        m_mainLayer->addChild(actionsMenu);

        return true;
    }

    const char* scopeLabel() const {
        switch (m_scope) {
            case ScopeMode::All: return "Область: Весь уровень";
            case ScopeMode::Selected: return "Область: Выделенные";
            case ScopeMode::Group: return "Область: Группа";
        }
        return "Область: Весь уровень";
    }

    void onSelectTheme(CCObject* sender) {
        if (auto* node = typeinfo_cast<CCNode*>(sender)) {
            if (auto* idObj = typeinfo_cast<CCString*>(node->getUserObject("theme-id"))) {
                m_selectedThemeId = idObj->getCString();
                this->setTitle(fmt::format("AutoDeco — {}", m_selectedThemeId).c_str());
            }
        }
    }

    void onCycleScope(CCObject* sender) {
        if (m_scope == ScopeMode::All) m_scope = ScopeMode::Selected;
        else if (m_scope == ScopeMode::Selected) m_scope = ScopeMode::Group;
        else m_scope = ScopeMode::All;

        if (auto* item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            item->setNormalImage(
                ButtonSprite::create(this->scopeLabel(), "goldFont.fnt", "GJ_button_04.png", 0.7f)
            );
        }
    }

    void onApply(CCObject*) {
        auto* theme = ThemeEngine::get().findTheme(m_selectedThemeId);
        if (!theme || !m_editor) return;

        ApplyOptions opts;
        opts.scope = m_scope;
        opts.recolorBackground = Mod::get()->getSettingValue<bool>("recolor-background");
        opts.recolorGround = Mod::get()->getSettingValue<bool>("recolor-ground");
        opts.spawnGlow = Mod::get()->getSettingValue<bool>("spawn-glow-objects");

        int count = ThemeEngine::get().applyTheme(m_editor, *theme, opts);
        Notification::create(
            fmt::format("Стиль «{}» применён к {} объектам", theme->shortLabel, count),
            NotificationIcon::Success
        )->show();
        this->onClose(nullptr);
    }

    void onRestore(CCObject*) {
        if (ThemeEngine::get().restoreSnapshot(m_editor)) {
            Notification::create("Исходный дизайн уровня восстановлен", NotificationIcon::Info)->show();
        } else {
            Notification::create("Снимок для отката ещё не создан", NotificationIcon::Warning)->show();
        }
    }

public:
    static AutoDecoPopup* create(LevelEditorLayer* editor) {
        auto* ret = new AutoDecoPopup();
        if (ret && ret->init(editor)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(AutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        if (auto* menu = this->getChildByID("editor-buttons-menu")) {
            auto* icon = ButtonSprite::create("Deco", "goldFont.fnt", "GJ_button_02.png", 0.65f);
            auto* btn = CCMenuItemSpriteExtra::create(
                icon,
                this,
                menu_selector(AutoDecoEditorUI::onOpenAutoDeco)
            );
            btn->setID("autodeco-open-btn");
            menu->addChild(btn);
            menu->updateLayout();
        }

        return true;
    }

    void onOpenAutoDeco(CCObject*) {
        if (auto* editor = LevelEditorLayer::get()) {
            AutoDecoPopup::create(editor)->show();
        }
    }
};
