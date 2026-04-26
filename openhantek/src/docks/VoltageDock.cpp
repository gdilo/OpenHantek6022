// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCloseEvent>
#include <QDebug>
#include <QDockWidget>
#include <QSignalBlocker>

#include <cmath>

#include "VoltageDock.h"
#include "dockwindows.h"
#include "ui/designtokens.h"
#include "utils/printutils.h"


template < typename... Args > struct SELECT {
    template < typename C, typename R > static constexpr auto OVERLOAD_OF( R ( C::*pmf )( Args... ) ) -> decltype( pmf ) {
        return pmf;
    }
};

namespace {

QColor colorForChannel( ChannelID channel ) {
    const auto &tokens = OpenHantek::UiStyle::darkPalette();
    switch ( channel ) {
    case 0:
        return tokens.ch1;
    case 1:
        return tokens.ch2;
    default:
        return tokens.math;
    }
}

QString titleForChannel( ChannelID channel, unsigned hardwareChannels ) {
    if ( channel < hardwareChannels )
        return QObject::tr( "Channel %1" ).arg( channel + 1 );
    return QObject::tr( "Math" );
}

QString badgeForChannel( ChannelID channel, unsigned hardwareChannels ) {
    if ( channel < hardwareChannels )
        return QStringLiteral( "CH%1" ).arg( channel + 1 );
    return QStringLiteral( "MATH" );
}

} // namespace


VoltageDock::VoltageDock( DsoSettingsScope *scope, const Dso::ControlSpecification *spec, QWidget *parent )
    : QDockWidget( tr( "Voltage" ), parent ), scope( scope ), spec( spec ) {

    if ( scope->verboseLevel > 1 )
        qDebug() << " VoltageDock::VoltageDock()";

    // Initialize lists for comboboxes
    for ( Dso::Coupling c : spec->couplings )
        if ( c == Dso::Coupling::DC || scope->hasACcoupling || scope->hasACmodification )
            couplingStrings.append( Dso::couplingString( c ) );

    for ( auto e : Dso::MathModeEnum ) {
        modeStrings.append( Dso::mathModeString( e ) );
    }

    updateGainStrings();
    for ( double mathGainStep : scope->mathGainSteps ) {
        mathGainStrings << valueToString( mathGainStep, UNIT_VOLTS, 0 );
    }

    dockLayout = new QGridLayout();
    dockLayout->setColumnStretch( 0, 1 );
    // Initialize elements
    int row = 0;
    for ( ChannelID channel = 0; channel < scope->voltage.size(); ++channel ) {
        ChannelBlock b;
        DockSection section = CreateDockSection( titleForChannel( channel, spec->channels ), 3,
                                                 badgeForChannel( channel, spec->channels ), colorForChannel( channel ) );

        if ( channel < spec->channels )
            b.usedCheckBox = new QCheckBox( tr( "CH&%1" ).arg( channel + 1 ) ); // define shortcut <ALT>1 / <ALT>2
        else
            b.usedCheckBox = new QCheckBox( tr( "MA&TH" ) );
        b.miscComboBox = new QComboBox();
        b.gainComboBox = new QComboBox();
        if ( scope->toolTipVisible )
            b.gainComboBox->setToolTip( tr( "Voltage range per vertical screen division" ) );
        b.invertCheckBox = new QCheckBox( tr( "Invert" ) );
        b.attnSpinBox = new QSpinBox();
        b.attnSpinBox->setStepType( QAbstractSpinBox::AdaptiveDecimalStepType );
        if ( scope->toolTipVisible )
            b.attnSpinBox->setToolTip( tr( "Set probe attenuation, scroll or type a value to select" ) );
        b.attnSpinBox->setMinimum( ATTENUATION_MIN );
        b.attnSpinBox->setMaximum( ATTENUATION_MAX );
        b.attnSpinBox->setPrefix( tr( "x" ) );

        channelBlocks.push_back( std::move( b ) );

        if ( channel < spec->channels ) {
            b.miscComboBox->addItems( couplingStrings );
            if ( scope->toolTipVisible )
                b.miscComboBox->setToolTip( tr( "Select DC or AC coupling" ) );
            b.gainComboBox->addItems( gainStrings );
        } else {
            b.miscComboBox->addItems( modeStrings );
            if ( scope->toolTipVisible )
                b.miscComboBox->setToolTip( tr( "Select the mathematical operation for this channel" ) );
            b.gainComboBox->addItems( mathGainStrings );
        }

        if ( channel < spec->channels ) {
            section.contentLayout->setColumnStretch( 0, 0 );
            section.contentLayout->setColumnStretch( 1, 1 );
            section.contentLayout->setColumnStretch( 2, 1 );
            section.contentLayout->addWidget( b.usedCheckBox, 0, 0 );
            section.contentLayout->addWidget( b.gainComboBox, 0, 1, 1, 2 );
            section.contentLayout->addWidget( b.invertCheckBox, 1, 0 );
            section.contentLayout->addWidget( b.attnSpinBox, 1, 1 );
            section.contentLayout->addWidget( b.miscComboBox, 1, 2 );
        } else { // MATH function, all in one row
            section.contentLayout->setColumnStretch( 0, 0 );
            section.contentLayout->setColumnStretch( 1, 1 );
            section.contentLayout->setColumnStretch( 2, 1 );
            section.contentLayout->addWidget( b.usedCheckBox, 0, 0 );
            section.contentLayout->addWidget( b.gainComboBox, 0, 1 );
            section.contentLayout->addWidget( b.miscComboBox, 0, 2 );
        }

        dockLayout->addWidget( section.card, row++, 0 );

        connect( b.gainComboBox, SELECT< int >::OVERLOAD_OF( &QComboBox::currentIndexChanged ), this,
                 [ this, channel ]( unsigned index ) {
                     this->scope->voltage[ channel ].gainStepIndex = index;
                     emit gainChanged( channel, this->scope->gain( channel ) );
                 } );
        connect(
            b.attnSpinBox, SELECT< int >::OVERLOAD_OF( &QSpinBox::valueChanged ), this, [ this, channel ]( unsigned attnValue ) {
                this->scope->voltage[ channel ].probeAttn = attnValue;
                setAttn( channel, attnValue );
                emit probeAttnChanged( channel, attnValue ); // make sure to set the probe first, since this will influence the gain
                emit gainChanged( channel, this->scope->gain( channel ) );
            } );
        connect( b.invertCheckBox, &QAbstractButton::toggled, this, [ this, channel ]( bool checked ) {
            this->scope->voltage[ channel ].inverted = checked;
            emit invertedChanged( channel, checked );
        } );
        connect( b.miscComboBox, SELECT< int >::OVERLOAD_OF( &QComboBox::currentIndexChanged ), this,
                 [ this, channel, spec, scope ]( unsigned index ) {
                     this->scope->voltage[ channel ].couplingOrMathIndex = index;
                     if ( channel < spec->channels ) { // CH1 & CH2
                         // setCoupling(channel, (unsigned)index);
                         emit couplingChanged( channel, scope->coupling( channel, spec ) );
                     } else { // MATH function changed
                         Dso::MathMode mathMode = Dso::getMathMode( this->scope->voltage[ channel ] );
                         setAttn( channel, this->scope->voltage[ channel ].probeAttn );
                         emit modeChanged( mathMode );
                         emit usedChannelChanged( channel, Dso::mathChannelsUsed( mathMode ) );
                     }
                 } );
        connect( b.usedCheckBox, &QCheckBox::toggled, this, [ this, channel ]( bool checked ) {
            this->scope->voltage[ channel ].used = checked;
            this->scope->voltage[ channel ].visible = checked;
            unsigned mask = 0;
            if ( checked ) {
                if ( channel < this->spec->channels )
                    mask = channel + 1;
                else
                    mask = Dso::mathChannelsUsed( Dso::MathMode( this->scope->voltage[ 2 ].couplingOrMathIndex ) );
            }
            emit usedChannelChanged( channel, mask ); // channel bit mask 0b01, 0b10, 0b11
        } );
    }

    // Load settings into GUI
    loadSettings( scope, spec );

    dockWidget = new QWidget();
    SetupDockWidget( this, dockWidget, dockLayout );
}


void VoltageDock::loadSettings( DsoSettingsScope *scope, const Dso::ControlSpecification *spec ) {
    if ( scope->verboseLevel > 2 )
        qDebug() << "  VDock::loadSettings()";
    for ( ChannelID channel = 0; channel < scope->voltage.size(); ++channel ) {
        if ( channel < spec->channels ) {
            if ( int( scope->voltage[ channel ].couplingOrMathIndex ) < couplingStrings.size() )
                setCoupling( channel, scope->voltage[ channel ].couplingOrMathIndex );
        } else {
            setMode( scope->voltage[ channel ].couplingOrMathIndex );
        }

        setGain( channel, scope->voltage[ channel ].gainStepIndex );
        setUsed( channel, scope->voltage[ channel ].used );
        scope->voltage[ channel ].visible = scope->voltage[ channel ].used;
        setAttn( channel, scope->voltage[ channel ].probeAttn );
        setInverted( channel, scope->voltage[ channel ].inverted );
    }
}


/// \brief Don't close the dock, just hide it
/// \param event The close event that should be handled.
void VoltageDock::closeEvent( QCloseEvent *event ) {
    hide();
    event->accept();
}


void VoltageDock::setCoupling( ChannelID channel, unsigned couplingIndex ) {
    if ( channel >= spec->channels )
        return;
    if ( couplingIndex >= spec->couplings.size() )
        return;
    if ( scope->verboseLevel > 2 )
        qDebug() << "  VDock::setCoupling()" << channel << couplingStrings[ int( couplingIndex ) ];
    QSignalBlocker blocker( channelBlocks[ channel ].miscComboBox );
    channelBlocks[ channel ].miscComboBox->setCurrentIndex( int( couplingIndex ) );
}


void VoltageDock::setGain( ChannelID channel, unsigned gainStepIndex ) {
    if ( channel >= scope->voltage.size() )
        return;
    if ( channel < spec->channels ) { // Voltage channel
        if ( gainStepIndex >= scope->gainSteps.size() )
            return;
        if ( scope->verboseLevel > 2 )
            qDebug() << "  VDock::setGain()" << channel << gainStrings[ int( gainStepIndex ) ];
    } else {
        if ( gainStepIndex >= scope->mathGainSteps.size() )
            return;
        if ( scope->verboseLevel > 2 )
            qDebug() << "  VDock::setGain()" << channel << mathGainStrings[ int( gainStepIndex ) ];
    }
    QSignalBlocker blocker( channelBlocks[ channel ].gainComboBox );
    channelBlocks[ channel ].gainComboBox->setCurrentIndex( int( gainStepIndex ) );
}


void VoltageDock::setAttn( ChannelID channel, double attnValue ) {
    if ( scope->verboseLevel > 2 )
        qDebug() << "  VDock::setAttn()" << channel << attnValue;
    if ( channel >= scope->voltage.size() )
        return;
    QSignalBlocker blocker( channelBlocks[ channel ].gainComboBox );
    int index = channelBlocks[ channel ].gainComboBox->currentIndex();

    channelBlocks[ channel ].gainComboBox->clear();
    // change unit to V² for the multiplying math functions
    if ( channel < spec->channels ) { // Voltage channel
        updateGainStrings( attnValue );
        channelBlocks[ channel ].gainComboBox->addItems( gainStrings );
    } else {
        mathGainStrings.clear();
        for ( double mathGainStep : scope->mathGainSteps )
            mathGainStrings << valueToString(
                mathGainStep * attnValue,
                Dso::mathModeUnit( Dso::MathMode( scope->voltage[ spec->channels ].couplingOrMathIndex ) ),
                -1 ); // auto format V or V²
        channelBlocks[ channel ].gainComboBox->addItems( mathGainStrings );
    }
    channelBlocks[ channel ].gainComboBox->setCurrentIndex( index );
    scope->voltage[ channel ].probeAttn = attnValue;
    channelBlocks[ channel ].attnSpinBox->setValue( int( attnValue ) );
}


void VoltageDock::setMode( unsigned mathModeIndex ) {
    if ( scope->verboseLevel > 2 )
        qDebug() << "  VDock::setMode()" << modeStrings[ int( mathModeIndex ) ];
    QSignalBlocker blocker( channelBlocks[ spec->channels ].miscComboBox );
    channelBlocks[ spec->channels ].miscComboBox->setCurrentIndex( int( mathModeIndex ) );
}


void VoltageDock::setUsed( ChannelID channel, bool used ) {
    if ( channel >= scope->voltage.size() )
        return;
    if ( scope->verboseLevel > 2 )
        qDebug() << "  VDock::setUsed()" << channel << used;
    QSignalBlocker blocker( channelBlocks[ channel ].usedCheckBox );
    channelBlocks[ channel ].usedCheckBox->setChecked( used );
}


void VoltageDock::setInverted( ChannelID channel, bool inverted ) {
    if ( channel >= scope->voltage.size() )
        return;
    if ( scope->verboseLevel > 2 )
        qDebug() << "  VDock::setInverted()" << channel << inverted;
    QSignalBlocker blocker( channelBlocks[ channel ].invertCheckBox );
    channelBlocks[ channel ].invertCheckBox->setChecked( inverted );
}


void VoltageDock::updateGainStrings( double attnValue ) {
    gainStrings.clear();
    for ( auto gainStep : spec->gain ) {
        gainStrings << valueToString( gainStep.Vdiv * attnValue, UNIT_VOLTS, 0 );
    }
}
