// SPDX-License-Identifier: GPL-2.0-or-later

#include "ui/modernstyle.h"

#include <QAction>
#include <QDockWidget>
#include <QFont>
#include <QStyle>
#include <QStyleFactory>

#include "ui/designtokens.h"

namespace OpenHantek::UiStyle {

namespace {

const PaletteTokens &paletteTokensFor( const QPalette &palette ) { return isDarkPalette( palette ) ? darkPalette() : lightPalette(); }

void setDisabledColors( QPalette &palette ) {
    const PaletteTokens &tokens = paletteTokensFor( palette );
    palette.setColor( QPalette::Disabled, QPalette::WindowText, tokens.textMuted );
    palette.setColor( QPalette::Disabled, QPalette::Text, tokens.textMuted );
    palette.setColor( QPalette::Disabled, QPalette::ButtonText, tokens.textMuted );
    palette.setColor( QPalette::Disabled, QPalette::Highlight, tokens.borderStrong );
}

} // namespace

QPalette createApplicationPalette( Dso::Themes theme, bool forceDark ) {
    const PaletteTokens &tokens = ( theme == Dso::THEME_LIGHT ) ? lightPalette() : darkPalette();
    QPalette palette;

    if ( theme == Dso::THEME_AUTO && !forceDark )
        return palette;

    palette.setColor( QPalette::Window, tokens.window );
    palette.setColor( QPalette::WindowText, tokens.text );
    palette.setColor( QPalette::Base, tokens.surface );
    palette.setColor( QPalette::AlternateBase, tokens.windowAlt );
    palette.setColor( QPalette::ToolTipBase, tokens.panelRaised );
    palette.setColor( QPalette::ToolTipText, tokens.text );
    palette.setColor( QPalette::Text, tokens.text );
    palette.setColor( QPalette::Button, tokens.panel );
    palette.setColor( QPalette::ButtonText, tokens.text );
    palette.setColor( QPalette::BrightText, Qt::white );
    palette.setColor( QPalette::Link, tokens.accent );
    palette.setColor( QPalette::LinkVisited, tokens.accent );
    palette.setColor( QPalette::Highlight, tokens.accent );
    palette.setColor( QPalette::HighlightedText, theme == Dso::THEME_LIGHT ? Qt::white : tokens.surface );
    palette.setColor( QPalette::Light, tokens.panelRaised );
    palette.setColor( QPalette::Midlight, tokens.windowAlt );
    palette.setColor( QPalette::Mid, tokens.border );
    palette.setColor( QPalette::Dark, tokens.borderStrong );
    palette.setColor( QPalette::Shadow, tokens.surface.darker( 140 ) );
#if ( QT_VERSION >= QT_VERSION_CHECK( 5, 12, 0 ) )
    palette.setColor( QPalette::PlaceholderText, tokens.textMuted );
#endif
    setDisabledColors( palette );
    return palette;
}

QString createApplicationStyleSheet( const QPalette &palette ) {
    const PaletteTokens &tokens = paletteTokensFor( palette );
    const MetricsTokens &m = metrics();
    return QString( R"(
QMainWindow, QWidget {
    background-color: %1;
    color: %2;
}
QMenuBar {
    background-color: %3;
    border-bottom: 1px solid %4;
}
QMenuBar::item {
    spacing: %5px;
    padding: %6px %7px;
    border-radius: %8px;
}
QMenuBar::item:selected {
    background-color: %9;
}
QMenu {
    background-color: %3;
    border: 1px solid %4;
    padding: %5px;
}
QMenu::item {
    padding: %6px %7px;
    border-radius: %8px;
}
QMenu::item:selected {
    background-color: %9;
    color: %2;
}
QStatusBar {
    background-color: %3;
    border-top: 1px solid %4;
}
QToolBar {
    background-color: %3;
    border: none;
    border-bottom: 1px solid %4;
    spacing: %5px;
    padding: %5px;
}
QToolBar::separator {
    width: 1px;
    margin: %5px %6px;
    background-color: %4;
}
QToolButton {
    min-height: %10px;
    padding: %6px %7px;
    border-radius: %11px;
    border: 1px solid transparent;
    background-color: transparent;
}
QToolButton:hover {
    background-color: %9;
    border-color: %4;
}
QToolButton:checked, QToolButton:pressed {
    background-color: %12;
    border-color: %13;
    color: %2;
}
QToolButton:disabled {
    color: %14;
}
QDockWidget::title {
    text-align: left;
    background-color: %3;
    padding: %6px %7px;
    border-bottom: 1px solid %4;
}
QWidget[dockPanel="true"] {
    background-color: %1;
}
QWidget[scopeStatusPanel="true"], QWidget[scopeReadoutPanel="true"], QWidget[scopeMeasurementsPanel="true"] {
    background-color: %3;
    border: 1px solid %4;
    border-radius: %11px;
}
QWidget[dockCard="true"] {
    background-color: %3;
    border: 1px solid %4;
    border-radius: %11px;
}
QToolButton[dockSectionToggle="true"] {
    min-height: %10px;
    padding: 0;
    border: none;
    background: transparent;
    font-weight: 600;
    text-align: left;
}
QToolButton[dockSectionToggle="true"]:hover {
    color: %13;
    background: transparent;
    border: none;
}
QLabel[dockBadge="true"] {
    border: none;
    border-radius: %8px;
    padding: 2px %5px;
    font-weight: 700;
}
QWidget[dockSectionContent="true"] {
    background: transparent;
}
QGroupBox {
    border: 1px solid %4;
    border-radius: %11px;
    margin-top: %7px;
    padding-top: %7px;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: %7px;
    padding: 0 %5px;
    color: %14;
}
QPushButton, QComboBox, QAbstractSpinBox, QLineEdit {
    min-height: %10px;
    border: 1px solid %4;
    border-radius: %11px;
    padding: %6px %7px;
    background-color: %15;
}
QLabel[measurementChip="true"], QLabel[statusChip="true"] {
    background-color: %3;
    border: 1px solid %4;
    border-radius: %11px;
    padding: 2px %5px;
}
QLabel[measurementTitle="true"] {
    font-weight: 700;
}
QLabel[measurementHeader="true"] {
    color: %14;
    font-size: 10px;
    font-weight: 600;
    letter-spacing: 0.04em;
    text-transform: uppercase;
}
QLabel[measurementValue="true"] {
    font-weight: 600;
}
QLabel[statusSummary="true"] {
    font-weight: 600;
}
QPushButton:hover, QComboBox:hover, QAbstractSpinBox:hover, QLineEdit:hover {
    border-color: %13;
}
QPushButton:checked {
    background-color: %12;
    border-color: %13;
    color: %2;
}
QToolTip {
    border: 1px solid %4;
    border-radius: %11px;
    padding: %5px;
    background-color: %3;
    color: %2;
}
)")
        .arg( rgba( tokens.window ), rgba( tokens.text ), rgba( tokens.panel ), rgba( tokens.border ), QString::number( m.spacingXs ),
              QString::number( m.spacingSm ), QString::number( m.spacingMd ), QString::number( m.cornerSm ), rgba( tokens.windowAlt ),
              QString::number( m.toolbarHeight - 12 ), QString::number( m.cornerMd ), rgba( tokens.accentPressed ),
              rgba( tokens.accent ), rgba( tokens.textMuted ), rgba( tokens.surface ) );
}

void applyApplicationStyle( QApplication &application, int theme, bool styleFusion ) {
    bool useFusion = styleFusion || application.style()->objectName().toLower().startsWith( "kvantum" ) || theme == Dso::THEME_DARK;
    if ( useFusion )
        application.setStyle( QStyleFactory::create( "Fusion" ) );

    application.setPalette( createApplicationPalette( Dso::Themes( theme ), theme == Dso::THEME_DARK ) );

    QFont font = application.font();
    font.setPointSize( qMax( typography().bodySize, font.pointSize() ) );
    application.setFont( font );
    application.setStyleSheet( createApplicationStyleSheet( application.palette() ) );
}

void polishMainWindow( QMainWindow *window, QToolBar *toolBar, QAction *primaryAction, QAction *captureAction ) {
    if ( !window || !toolBar )
        return;

    const MetricsTokens &m = metrics();
    toolBar->setMovable( true );
    toolBar->setFloatable( false );
    toolBar->setIconSize( QSize( m.iconSize, m.iconSize ) );
    toolBar->setToolButtonStyle( Qt::ToolButtonTextBesideIcon );
    toolBar->setContextMenuPolicy( Qt::PreventContextMenu );

    if ( primaryAction )
        primaryAction->setProperty( "toolbarRole", QStringLiteral( "primary" ) );
    if ( captureAction )
        captureAction->setProperty( "toolbarRole", QStringLiteral( "accent" ) );

    window->style()->unpolish( window );
    window->style()->polish( window );
}

bool restoreModernWindowState( QMainWindow *window, const QByteArray &state, QToolBar *toolBar,
                               const QList< QDockWidget * > &rightDockStack ) {
    bool restored = !state.isEmpty() && window->restoreState( state );
    if ( !restored && toolBar )
        window->addToolBar( Qt::TopToolBarArea, toolBar );

    if ( !restored && !rightDockStack.isEmpty() ) {
        QDockWidget *previousDock = nullptr;
        for ( QDockWidget *dock : rightDockStack ) {
            if ( !dock )
                continue;
            window->addDockWidget( Qt::RightDockWidgetArea, dock );
            dock->show();
            if ( previousDock )
                window->tabifyDockWidget( previousDock, dock );
            previousDock = dock;
        }
        if ( rightDockStack.front() )
            rightDockStack.front()->raise();
    }

    return restored;
}

} // namespace OpenHantek::UiStyle
