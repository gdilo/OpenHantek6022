// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDebug>
#include <QDockWidget>
#include <QLabel>
#include <QSignalBlocker>

#include <cmath>

#include "TriggerDock.h"
#include "dockwindows.h"

#include "ui/designtokens.h"

#include "dsosettings.h"
#include "hantekdso/controlspecification.h"
#include "sispinbox.h"
#include "utils/printutils.h"


TriggerDock::TriggerDock( DsoSettingsScope *scope, const Dso::ControlSpecification *spec, QWidget *parent )
    : QDockWidget( tr( "Trigger" ), parent ), scope( scope ), mSpec( spec ) {

    if ( scope->verboseLevel > 1 )
        qDebug() << " TriggerDock::TriggerDock()";

    // Initialize lists for comboboxes
    for ( ChannelID channel = 0; channel < mSpec->channels; ++channel )
        sourceStandardStrings << tr( "CH%1" ).arg( channel + 1 );
    sourceStandardStrings << tr( "MATH" );
    // add "smooth" source
    smoothStandardStrings << tr( "HF" ) << tr( "Normal" ) << tr( "LF" );

    // Initialize elements
    modeLabel = new QLabel( tr( "Mode" ) );
    modeComboBox = new QComboBox();
    if ( scope->toolTipVisible )
        modeComboBox->setToolTip( tr( "Select the trigger mode" ) );
    for ( Dso::TriggerMode mode : mSpec->triggerModes )
        modeComboBox->addItem( Dso::triggerModeString( mode ) );

    slopeLabel = new QLabel( tr( "Slope" ) );
    slopeComboBox = new QComboBox();
    if ( scope->toolTipVisible )
        slopeComboBox->setToolTip( tr( "Select positive, negative or both (alternating) slopes" ) );
    for ( Dso::Slope slope : Dso::SlopeEnum )
        slopeComboBox->addItem( Dso::slopeString( slope ) );

    sourceLabel = new QLabel( tr( "Source" ) );
    sourceComboBox = new QComboBox();
    if ( scope->toolTipVisible )
        sourceComboBox->setToolTip( tr( "Select the trigger channel (CH1, CH2, or MATH)" ) );
    sourceComboBox->addItems( sourceStandardStrings );
    smoothComboBox = new QComboBox();
    if ( scope->toolTipVisible )
        smoothComboBox->setToolTip( tr( "Trigger on fast, normal, or slow signals" ) );
    smoothComboBox->addItems( smoothStandardStrings );

    dockLayout = new QGridLayout();
    dockLayout->setColumnStretch( 0, 1 );

    const auto &tokens = OpenHantek::UiStyle::darkPalette();
    DockSection triggerModeSection = CreateDockSection( tr( "Trigger Engine" ), 3, QStringLiteral( "TRIG" ), tokens.accent );
    triggerModeSection.contentLayout->addWidget( modeLabel, 0, 0 );
    triggerModeSection.contentLayout->addWidget( modeComboBox, 0, 1, 1, 2 );
    dockLayout->addWidget( triggerModeSection.card, 0, 0 );

    DockSection triggerSourceSection = CreateDockSection( tr( "Source && Conditioning" ), 3, QString(), QColor() );
    triggerSourceSection.contentLayout->addWidget( sourceLabel, 0, 0 );
    triggerSourceSection.contentLayout->addWidget( sourceComboBox, 0, 1, 1, 2 );
    triggerSourceSection.contentLayout->addWidget( slopeLabel, 1, 0 );
    triggerSourceSection.contentLayout->addWidget( slopeComboBox, 1, 1 );
    triggerSourceSection.contentLayout->addWidget( smoothComboBox, 1, 2 );
    dockLayout->addWidget( triggerSourceSection.card, 1, 0 );

    dockWidget = new QWidget();
    SetupDockWidget( this, dockWidget, dockLayout );

    // Load settings into GUI
    loadSettings( scope );

    // Connect signals and slots
    connect( modeComboBox, static_cast< void ( QComboBox::* )( int ) >( &QComboBox::currentIndexChanged ), this,
             [ this ]( int index ) {
                 this->scope->trigger.mode = mSpec->triggerModes[ unsigned( index ) ];
                 emit modeChanged( this->scope->trigger.mode );
             } );
    connect( slopeComboBox, static_cast< void ( QComboBox::* )( int ) >( &QComboBox::currentIndexChanged ), this,
             [ this ]( int index ) {
                 this->scope->trigger.slope = Dso::Slope( index );
                 emit slopeChanged( this->scope->trigger.slope );
             } );
    connect( sourceComboBox, static_cast< void ( QComboBox::* )( int ) >( &QComboBox::currentIndexChanged ), this,
             [ this ]( int index ) {
                 this->scope->trigger.source = index;
                 emit sourceChanged( index );
             } );
    connect( smoothComboBox, static_cast< void ( QComboBox::* )( int ) >( &QComboBox::currentIndexChanged ), this,
             [ this ]( int index ) {
                 this->scope->trigger.smooth = index;
                 emit smoothChanged( index );
             } );
}

void TriggerDock::loadSettings( DsoSettingsScope *scope ) {
    if ( scope->verboseLevel > 2 )
        qDebug() << "  TDock::loadSettings()";
    // Set values
    if ( scope->trigger.mode != Dso::TriggerMode::ROLL && scope->horizontal.timebase < 0.2 ) // remove ROLL mode
        modeComboBox->setMaxCount( int( mSpec->triggerModes.size() ) - 1 );
    setMode( scope->trigger.mode );
    setSlope( scope->trigger.slope );
    setSource( scope->trigger.source );
    setSmooth( scope->trigger.smooth );
}


void TriggerDock::timebaseChanged( double timebase ) { // provide ROLL mode only if samplerate > 100 ms/div
    if ( scope->trigger.mode == Dso::TriggerMode::ROLL )
        return;
    if ( timebase > 0.1 && modeComboBox->count() == int( mSpec->triggerModes.size() ) - 1 ) { // add ROLL mode
        modeComboBox->setMaxCount( int( mSpec->triggerModes.size() ) );
        modeComboBox->addItem( Dso::triggerModeString( Dso::TriggerMode( mSpec->triggerModes.size() - 1 ) ) );
    } else if ( timebase <= 0.1 ) { // remove ROLL mode
        modeComboBox->setMaxCount( int( mSpec->triggerModes.size() ) - 1 );
    }
}


/// \brief Don't close the dock, just hide it
/// \param event The close event that should be handled.
void TriggerDock::closeEvent( QCloseEvent *event ) {
    hide();

    event->accept();
}

void TriggerDock::setMode( Dso::TriggerMode mode ) {
    if ( scope->verboseLevel > 2 )
        qDebug() << "  TDock::setMode()" << int( mode );
    int index = int( std::find( mSpec->triggerModes.begin(), mSpec->triggerModes.end(), mode ) - mSpec->triggerModes.begin() );
    QSignalBlocker blocker( modeComboBox );
    modeComboBox->setCurrentIndex( index );
    emit modeChanged( scope->trigger.mode );
}

void TriggerDock::setSlope( Dso::Slope slope ) {
    if ( scope->verboseLevel > 2 )
        qDebug() << "  TDock::setSlope()" << int( slope );
    QSignalBlocker blocker( slopeComboBox );
    slopeComboBox->setCurrentIndex( int( slope ) );
}

void TriggerDock::setSource( int id ) {
    if ( scope->verboseLevel > 2 )
        qDebug() << "  TDock::setSource()" << id;
    if ( id >= sourceStandardStrings.count() )
        return;
    QSignalBlocker blocker( sourceComboBox );
    sourceComboBox->setCurrentIndex( id );
}

void TriggerDock::setSmooth( int smooth ) {
    if ( scope->verboseLevel > 2 )
        qDebug() << "  TDock::setSmooth()" << smooth;
    if ( int( smooth ) >= smoothStandardStrings.count() )
        return;
    QSignalBlocker blocker( smoothComboBox );
    smoothComboBox->setCurrentIndex( int( smooth ) );
}
