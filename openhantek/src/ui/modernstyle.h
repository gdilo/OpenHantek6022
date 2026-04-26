// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QApplication>
#include <QByteArray>
#include <QList>
#include <QMainWindow>
#include <QToolBar>

#include "hantekdso/enums.h"

class QAction;
class QDockWidget;

namespace OpenHantek::UiStyle {

QPalette createApplicationPalette( Dso::Themes theme, bool forceDark );
QString createApplicationStyleSheet( const QPalette &palette );
void applyApplicationStyle( QApplication &application, int theme, bool styleFusion );
void polishMainWindow( QMainWindow *window, QToolBar *toolBar, QAction *primaryAction = nullptr, QAction *captureAction = nullptr );
bool restoreModernWindowState( QMainWindow *window, const QByteArray &state, QToolBar *toolBar,
                               const QList< QDockWidget * > &rightDockStack = QList< QDockWidget * >() );

} // namespace OpenHantek::UiStyle
