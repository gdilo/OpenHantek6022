// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QColor>
#include <QDockWidget>
#include <QGridLayout>
#include <QLabel>
#include <QLayout>
#include <QString>
#include <QToolButton>
#include <QWidget>

#include "dockconstants.h"
#include "viewconstants.h"


struct DockSection {
    QWidget *card = nullptr;
    QToolButton *toggleButton = nullptr;
    QLabel *badgeLabel = nullptr;
    QWidget *contentWidget = nullptr;
    QGridLayout *contentLayout = nullptr;
};

void registerDockMetaTypes();
void SetupDockWidget( QDockWidget *dockWindow, QWidget *dockWidget, QLayout *layout );
DockSection CreateDockSection( const QString &title, int columnCount, const QString &badgeText = QString(),
                               const QColor &badgeColor = QColor(), bool expanded = true );
