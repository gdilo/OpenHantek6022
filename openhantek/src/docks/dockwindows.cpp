// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDockWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

#include <cmath>

#include "dockwindows.h"
#include "hantekdso/enums.h"
#include "hantekdso/mathmodes.h"
#include "hantekprotocol/types.h"
#include "post/analysissettings.h"
#include "ui/designtokens.h"


namespace {

void updateSectionToggle( QToolButton *toggleButton, QWidget *contentWidget, bool expanded ) {
    if ( !toggleButton || !contentWidget )
        return;

    toggleButton->setChecked( expanded );
    toggleButton->setArrowType( expanded ? Qt::DownArrow : Qt::RightArrow );
    contentWidget->setVisible( expanded );
}

} // namespace


void SetupDockWidget( QDockWidget *dockWindow, QWidget *dockWidget, QLayout *layout ) {
    const OpenHantek::UiStyle::MetricsTokens &m = OpenHantek::UiStyle::metrics();

    dockWindow->setObjectName( dockWindow->windowTitle() );
    dockWindow->setAllowedAreas( Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea );
    dockWindow->setFeatures( QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable ); // do not close
    dockWindow->setProperty( "dockWindow", true );
    dockWidget->setProperty( "dockPanel", true );
    if ( layout ) {
        layout->setContentsMargins( m.spacingSm, m.spacingSm, m.spacingSm, m.spacingSm );
        layout->setSpacing( m.spacingSm );
    }
    dockWidget->setLayout( layout );
    dockWidget->setSizePolicy( QSizePolicy( QSizePolicy::Minimum, QSizePolicy::Fixed, QSizePolicy::DefaultType ) );
    dockWindow->setWidget( dockWidget );
}


DockSection CreateDockSection( const QString &title, int columnCount, const QString &badgeText, const QColor &badgeColor,
                               bool expanded ) {
    const OpenHantek::UiStyle::MetricsTokens &m = OpenHantek::UiStyle::metrics();

    DockSection section;
    section.card = new QWidget();
    section.card->setProperty( "dockCard", true );

    auto *cardLayout = new QVBoxLayout();
    cardLayout->setContentsMargins( m.spacingMd, m.spacingMd, m.spacingMd, m.spacingMd );
    cardLayout->setSpacing( m.spacingSm );

    auto *headerLayout = new QHBoxLayout();
    headerLayout->setContentsMargins( 0, 0, 0, 0 );
    headerLayout->setSpacing( m.spacingSm );

    section.toggleButton = new QToolButton( section.card );
    section.toggleButton->setProperty( "dockSectionToggle", true );
    section.toggleButton->setText( title );
    section.toggleButton->setToolButtonStyle( Qt::ToolButtonTextBesideIcon );
    section.toggleButton->setCheckable( true );
    section.toggleButton->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Preferred );

    headerLayout->addWidget( section.toggleButton );
    headerLayout->addStretch( 1 );

    if ( !badgeText.isEmpty() ) {
        section.badgeLabel = new QLabel( badgeText, section.card );
        section.badgeLabel->setProperty( "dockBadge", true );
        section.badgeLabel->setAlignment( Qt::AlignCenter );
        section.badgeLabel->setStyleSheet( QStringLiteral( "background-color: %1; color: %2;" )
                                               .arg( OpenHantek::UiStyle::rgba( badgeColor.isValid() ? badgeColor : QColor( 0x48, 0x9f, 0xf5 ) ),
                                                     OpenHantek::UiStyle::rgba( QColor( 0x12, 0x16, 0x1d ) ) ) );
        headerLayout->addWidget( section.badgeLabel );
    }

    cardLayout->addLayout( headerLayout );

    section.contentWidget = new QWidget( section.card );
    section.contentWidget->setProperty( "dockSectionContent", true );
    section.contentLayout = new QGridLayout();
    section.contentLayout->setContentsMargins( 0, 0, 0, 0 );
    section.contentLayout->setHorizontalSpacing( m.spacingSm );
    section.contentLayout->setVerticalSpacing( m.spacingSm );
    for ( int column = 0; column < columnCount; ++column )
        section.contentLayout->setColumnStretch( column, column == columnCount - 1 ? 1 : 0 );
    section.contentWidget->setLayout( section.contentLayout );
    cardLayout->addWidget( section.contentWidget );

    QToolButton *toggleButton = section.toggleButton;
    QWidget *contentWidget = section.contentWidget;
    QObject::connect( section.toggleButton, &QToolButton::toggled, section.contentWidget,
                      [ toggleButton, contentWidget ]( bool checked ) { updateSectionToggle( toggleButton, contentWidget, checked ); } );
    updateSectionToggle( section.toggleButton, section.contentWidget, expanded );

    section.card->setLayout( cardLayout );
    return section;
}


void registerDockMetaTypes() {
    qRegisterMetaType< Dso::TriggerMode >();
    qRegisterMetaType< Dso::MathMode >();
    qRegisterMetaType< Dso::Slope >();
    qRegisterMetaType< Dso::Coupling >();
    qRegisterMetaType< Dso::GraphFormat >();
    qRegisterMetaType< Dso::ChannelMode >();
    qRegisterMetaType< Dso::WindowFunction >();
    qRegisterMetaType< Dso::InterpolationMode >();
    qRegisterMetaType< std::vector< unsigned > >();
    qRegisterMetaType< std::vector< double > >();
    qRegisterMetaType< ChannelID >( "ChannelID" );
}
