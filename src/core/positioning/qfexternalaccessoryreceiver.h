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

/**
 * The QfExternalAccessoryReceiver connects to an iOS external accessory and feeds
 * the QgsNmeaConnection over a proxy QIODevice using an EASession.
 * It receives QgsGpsInformation and converts it to QfGnssPositionInformation
 * \ingroup core
 */
class QfExternalAccessoryReceiver : public QfNmeaGnssReceiver
{
    Q_OBJECT

  public:
    explicit QfExternalAccessoryReceiver( const QString &serialNumber = QString(), QObject *parent = nullptr );
    ~QfExternalAccessoryReceiver() override;

    QfAbstractGnssReceiver::Capabilities capabilities() const override;

    static QLatin1String identifier;

  public slots:
    void onCorrectionDataReceived( const QByteArray &data ) override;

  private:
    void handleConnectDevice() override;
    void handleDisconnectDevice() override;

    void openSession();
    void closeSession();
    void writeOutputData();

    QString mSerialNumber;

    QBuffer *mBuffer = nullptr;

    QTimer mReconnectTimer;

    class SessionContainer;
    SessionContainer *mSession = nullptr;
};

#endif // QFEXTERNALACCESSORYRECEIVER_H
