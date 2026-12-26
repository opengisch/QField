

# File qfexternalaccessoryreceiver.h

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**positioning**](dir_a0fecca670957e90f44ebd037fd955ed.md) **>** [**qfexternalaccessoryreceiver.h**](qfexternalaccessoryreceiver_8h.md)

[Go to the documentation of this file](qfexternalaccessoryreceiver_8h.md)


```C++
/***************************************************************************
  qfexternalaccessoryreceiver.h - QfExternalAccessoryReceiver

 ---------------------
 begin                : December 2026
 copyright            : (C) 2026 by Mohsen Dehghanzadeh
 email                : mohsen@opengis.ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QFEXTERNALACCESSORYRECEIVER_H
#define QFEXTERNALACCESSORYRECEIVER_H

#include "qfnmeagnssreceiver.h"

#include <QBuffer>
#include <QTimer>

class QfExternalAccessoryReceiver : public QfNmeaGnssReceiver
{
    Q_OBJECT

  public:
    explicit QfExternalAccessoryReceiver( const QString &serialNumber = QString(), QObject *parent = nullptr );
    ~QfExternalAccessoryReceiver() override;

    static QLatin1String identifier;

  private:
    void handleConnectDevice() override;
    void handleDisconnectDevice() override;

    void openSession();
    void closeSession();

    QString mSerialNumber;

    QBuffer *mBuffer = nullptr;

    QTimer mReconnectTimer;

    class SessionContainer;
    SessionContainer *mSession = nullptr;
};

#endif // QFEXTERNALACCESSORYRECEIVER_H
```


