// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QColor>
#include <QPalette>
#include <QString>

namespace OpenHantek::UiStyle {

struct PaletteTokens {
    QColor window;
    QColor windowAlt;
    QColor panel;
    QColor panelRaised;
    QColor surface;
    QColor border;
    QColor borderStrong;
    QColor text;
    QColor textMuted;
    QColor accent;
    QColor accentHover;
    QColor accentPressed;
    QColor ch1;
    QColor ch2;
    QColor math;
    QColor scopeBackground;
    QColor scopeGrid;
    QColor scopeAxes;
    QColor scopeBorder;
    QColor scopeText;
    QColor scopeMarkers;
};

struct MetricsTokens {
    int spacingXs;
    int spacingSm;
    int spacingMd;
    int spacingLg;
    int cornerSm;
    int cornerMd;
    int toolbarHeight;
    int iconSize;
};

struct TypographyTokens {
    QString family;
    int bodySize;
    int titleSize;
    int condensed;
};

const PaletteTokens &darkPalette();
const PaletteTokens &lightPalette();
const PaletteTokens &printPalette();
const MetricsTokens &metrics();
const TypographyTokens &typography();

bool isDarkPalette( const QPalette &palette );
QString rgba( const QColor &color );

} // namespace OpenHantek::UiStyle
