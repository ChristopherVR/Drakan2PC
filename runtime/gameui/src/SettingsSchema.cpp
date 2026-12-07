#include "gameui/SettingsSchema.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>

#include "gameui/MenuText.h"

namespace gameui {

namespace {

struct RussianText {
    const char* english;
    const char* russian;
};
#include "SettingsTextRu.inc"

} // namespace

// Declared in gameui/MenuText.h: Russian settings table first (SettingsTextRu.inc), then the
// menu catalog. The PC Settings host wraps its own literals with it too.
std::string settingsText(const std::string& s) {
    if (s.empty() || menuLanguage() == MenuLanguage::English)
        return s;
    if (menuLanguage() != MenuLanguage::Russian)
        return menuTextOrSelf(s);
    for (const RussianText& e : kSettingsRu)
        if (s == e.english)
            return e.russian;
    return menuTextOrSelf(s);
}

void localizeChoice(SettingChoice& c) {
    c.label = settingsText(c.label);
}

std::string SettingRow::formatValue(float v) const {
    if (!zeroLabel.empty() && v <= 0.0f)
        return zeroLabel;
    char b[96];
    const char* f = format.empty() ? (integer ? "%d" : "%g") : format.c_str();
    if (integer)
        std::snprintf(b, sizeof b, f, static_cast<int>(std::lround(v)));
    else
        std::snprintf(b, sizeof b, f, static_cast<double>(v));
    return b;
}

std::string SettingRow::valueText() const {
    switch (kind) {
        case SettingKind::Toggle:
            return menuText(on ? "On" : "Off");
        case SettingKind::Choice:
            if (!currentLabel.empty())
                return currentLabel;
            if (current >= 0 && current < static_cast<int>(choices.size()))
                return choices[static_cast<size_t>(current)].label;
            return "--";
        case SettingKind::Slider:
            return formatValue(value);
        case SettingKind::Info:
            return text;
        case SettingKind::Size:
            return std::to_string(width) + " x " + std::to_string(height);
    }
    return {};
}

void localizeSchema(SettingsSchema& schema) {
    if (menuLanguage() == MenuLanguage::English)
        return;
    for (SettingPage& pg : schema.pages) {
        pg.title = settingsText(pg.title);
        pg.description = settingsText(pg.description);
        pg.note = settingsText(pg.note);
        for (SettingSection& sec : pg.sections) {
            sec.title = settingsText(sec.title);
            sec.hint = settingsText(sec.hint);
            for (auto& d : sec.details) {
                d.first = settingsText(d.first);
                d.second = settingsText(d.second);
            }
            for (SettingRow& r : sec.rows) {
                r.label = settingsText(r.label);
                r.help = settingsText(r.help);
                r.unavailable = settingsText(r.unavailable);
                r.needs = settingsText(r.needs);
                r.currentLabel = settingsText(r.currentLabel);
                r.emptyText = settingsText(r.emptyText);
                r.format = settingsText(r.format);
                r.zeroLabel = settingsText(r.zeroLabel);
                r.linkLabel = settingsText(r.linkLabel);
                r.text = settingsText(r.text);
                // onValue / offValue and each choice's `value` are the ini spellings a
                // SettingChange carries, never shown, so they stay untouched.
                for (SettingChoice& c : r.choices)
                    localizeChoice(c);
            }
        }
    }
    for (BindingLayerView& layer : schema.bindings) {
        layer.title = settingsText(layer.title);
        layer.description = settingsText(layer.description);
        for (BindingGroup& g : layer.groups) {
            g.title = settingsText(g.title);
            for (BindingAction& a : g.actions) {
                a.label = settingsText(a.label);
                a.hint = settingsText(a.hint);
                for (BindingSlot& s : a.slots) {
                    s.display = settingsText(s.display);
                    s.reserved = settingsText(s.reserved);
                    for (std::string& extra : s.alsoBoundTo)
                        extra = settingsText(extra);
                }
            }
        }
    }
}

std::vector<std::string> BindingLayerView::actionsOn(const std::string& source) const {
    for (const SourceUse& u : sources)
        if (u.source == source)
            return u.actions;
    return {};
}

std::string BindingLayerView::actionLabel(const std::string& actionId) const {
    for (const BindingGroup& g : groups)
        for (const BindingAction& a : g.actions)
            if (a.id == actionId)
                return a.label;
    return actionId;
}

const SettingRow* SettingsSchema::find(const std::string& key) const {
    for (const SettingPage& p : pages)
        for (const SettingSection& s : p.sections)
            for (const SettingRow& r : s.rows)
                if (r.key == key)
                    return &r;
    return nullptr;
}

} // namespace gameui
