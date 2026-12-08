/*
 * UiTheme.h - color/theme helpers for LM-daw's configurable UI
 *
 * Centralizes main UI colors so they can later be driven by settings.
 * For now defaults match the existing red/dark palette.
 */
#ifndef LMMS_GUI_UI_THEME_H
#define LMMS_GUI_UI_THEME_H

#include <QColor>
#include <QString>

#include "ConfigManager.h"

namespace lmms::gui::UiTheme
{

inline QColor fromConfig(const char* key, const QColor& fallback)
{
	const QString v = ConfigManager::inst()->value("ui", key);
	if (v.isEmpty()) { return fallback; }
	const QColor c(v);
	return c.isValid() ? c : fallback;
}

// Main roles (configurable later via settings; keys reserved now).
inline QColor accent()        { return fromConfig("color_accent",        QColor(0xC8, 0x2A, 0x2A)); }
inline QColor accentBright()  { return fromConfig("color_accent_bright", QColor(0xE0, 0x4A, 0x3A)); }
inline QColor panelTop()      { return fromConfig("color_panel_top",     QColor(0x3A, 0x3F, 0x46)); }
inline QColor panelBottom()   { return fromConfig("color_panel_bottom",  QColor(0x1E, 0x22, 0x28)); }
inline QColor bgTop()         { return fromConfig("color_bg_top",        QColor(0x24, 0x28, 0x2E)); }
inline QColor bgBottom()      { return fromConfig("color_bg_bottom",     QColor(0x12, 0x14, 0x18)); }
inline QColor text()          { return fromConfig("color_text",          QColor(0xE0, 0xE0, 0xE0)); }
inline QColor textMuted()     { return fromConfig("color_text_muted",    QColor(0xA0, 0xA8, 0xB4)); }
inline QColor line()          { return fromConfig("color_line",          QColor(0x0A, 0x0C, 0x10)); }

// Checkerboard colors derived from background by default but overridable.
inline QColor checkerA()      { return fromConfig("color_checker_a",     bgTop().lighter(110)); }
inline QColor checkerB()      { return fromConfig("color_checker_b",     bgBottom().darker(110)); }

} // namespace lmms::gui::UiTheme

#endif // LMMS_GUI_UI_THEME_H
