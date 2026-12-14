#pragma once

#include <string>

namespace dusk::ui::i18n {

// Installs the translator into RmlUi. Text is translated while the game
// language is German; other languages show the English UI text.
void install() noexcept;

// Returns the translation of `text`, or `text` itself when there is none.
std::string tr(const std::string& text);

}  // namespace dusk::ui::i18n
