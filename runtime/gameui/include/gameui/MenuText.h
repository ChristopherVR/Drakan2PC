#pragma once
#include <initializer_list>
#include <string>
#include <string_view>

namespace gameui {
enum class MenuLanguage { English, German, French, Italian, Spanish, Russian };
// Set once before menu startup from the host's validated effective game language.
// Unknown language names use English. Custom skin text and guest-provided names are not translated.
void setMenuLanguage(std::string_view name);
MenuLanguage menuLanguage();
const char* menuText(std::string_view english);
// Like menuText, but text that is not a catalog key (a pack's own authored text) is returned unchanged.
std::string menuTextOrSelf(std::string_view text);
// Substitute {0}, {1}, ... after selecting the translation; arguments stay verbatim.
std::string menuFormat(std::string_view english, std::initializer_list<std::string_view> arguments);
// Text of the PC Settings overlay: its own Russian table first (SettingsTextRu.inc),
// then the menu catalog. Returns the input unchanged for every other language, so a
// caller can wrap a literal without breaking the other languages.
std::string settingsText(const std::string& text);
} // namespace gameui
