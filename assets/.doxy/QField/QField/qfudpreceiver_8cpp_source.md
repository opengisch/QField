

# File qfudpreceiver.cpp

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**positioning**](dir_a0fecca670957e90f44ebd037fd955ed.md) **>** [**qfudpreceiver.cpp**](qfudpreceiver_8cpp.md)

[Go to the documentation of this file](qfudpreceiver_8cpp.md)


```C++
/***************************************************************************
 qfudpreceiver.cpp - QfUdpReceiver

 ---------------------
 begin                : December 2022
 copyright            : (C) 2022 by Mathieu Pellerin
 email                : mathieu@opengis.ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qfudpreceiver.h"

#if defined( Q_OS_ANDROID ) || defined( Q_OS_LINUX )
#include <sys/socket.h>
#endif

QLatin1String QfUdpReceiver::identifier = QLatin1String( "udp" );

QfUdpReceiver::QfUdpReceiver( const QString &address, const int port, QObject *parent )
  : QfNmeaGnssReceiver( parent )
  , mAddress( address )
  , mPort( port )
  , mSocket( new QUdpSocket() )
  , mBuffer( new QBuffer() )
{
#if defined( Q_OS_ANDROID ) || defined( Q_OS_LINUX )
  int sockfd = socket( AF_INET, SOCK_DGRAM, 0 );
  int optval = 1;
  setsockopt( sockfd, SOL_SOCKET, SO_REUSEADDR,
              ( void * ) &optval, sizeof( optval ) );
  mSocket->setSocketDescriptor( sockfd, QUdpSocket::UnconnectedState );
#endif

  connect( mSocket, qOverload<QAbstractSocket::SocketError>( &QAbstractSocket::errorOccurred ), this, &QfUdpReceiver::handleError );
  connect( mSocket, &QUdpSocket::stateChanged, this, &QfUdpReceiver::handleStateChanged );

  connect( mSocket, &QUdpSocket::readyRead, this, [this]() {
    QByteArray datagram;
    while ( mSocket->hasPendingDatagrams() )
    {
      datagram.resize( int( mSocket->pendingDatagramSize() ) );
      mSocket->readDatagram( datagram.data(), datagram.size() );

      mBuffer->buffer().clear();
      mBuffer->seek( 0 );
      mBuffer->write( datagram );
      mBuffer->seek( 0 );
    }
  } );

  mReconnectTimer.setSingleShot( true );
  connect( &mReconnectTimer, &QTimer::timeout, this, [this]() {
    mSocket->connectToHost( mAddress, mPort, QUdpSocket::ReadOnly );
  } );

  setValid( !mAddress.isEmpty() && mPort > 0 );
  initNmeaConnection( mBuffer );
}

QfUdpReceiver::~QfUdpReceiver()
{
  disconnectDevice();
  mSocket->deleteLater();
  mSocket = nullptr;
  mBuffer->deleteLater();
  mBuffer = nullptr;
}

void QfUdpReceiver::handleConnectDevice()
{
  if ( mAddress.isEmpty() || mPort == 0 )
  {
    return;
  }
  qInfo() << QStringLiteral( "UdpReceiver: Initiating connection to address %1 (port %2)" ).arg( mAddress, QString::number( mPort ) );
  mConnectionFailureCount = 0;
  mReconnectOnDisconnect = true;
  mBuffer->open( QIODevice::ReadWrite );
  mSocket->bind( QHostAddress( mAddress ), mPort, QAbstractSocket::ShareAddress | QAbstractSocket::ReuseAddressHint );
}

void QfUdpReceiver::handleDisconnectDevice()
{
  mReconnectOnDisconnect = false;
  mReconnectTimer.stop();
  if ( mSocket->state() != QAbstractSocket::UnconnectedState )
  {
    mBuffer->close();
    mSocket->close();
  }
  else
  {
    // The socket state might not have been set to unconnected due to auto-reconnect, ensure it is updated
    setSocketState( QAbstractSocket::UnconnectedState );
  }
}

QString QfUdpReceiver::socketStateString()
{
  const QAbstractSocket::SocketState currentState = socketState();
  QString socketStateString = QfAbstractGnssReceiver::socketStateString();
  if ( currentState == QAbstractSocket::UnconnectedState && mReconnectOnDisconnect )
  {
    socketStateString.append( QStringLiteral( ": %1" ).arg( mSocket->errorString() ) );
  }
  return socketStateString;
}

void QfUdpReceiver::handleStateChanged( QAbstractSocket::SocketState state )
{
  switch ( state )
  {
    case QAbstractSocket::SocketState::UnconnectedState:
      if ( mReconnectOnDisconnect )
      {
        mReconnectTimer.start( 2000 );
        break;
      }
      break;

    case QAbstractSocket::BoundState:
#if QT_CONFIG( networkinterface )
      mSocket->joinMulticastGroup( QHostAddress( mAddress ) );
#endif
      break;

    case QAbstractSocket::ClosingState:
#if QT_CONFIG( networkinterface )
      mSocket->leaveMulticastGroup( QHostAddress( mAddress ) );
#endif
      break;

    case QAbstractSocket::HostLookupState:
    case QAbstractSocket::ConnectingState:
    case QAbstractSocket::ConnectedState:
    case QAbstractSocket::ListeningState:
      break;
  }

  setSocketState( state );
}

void QfUdpReceiver::handleError( QAbstractSocket::SocketError error )
{
  switch ( error )
  {
    case QAbstractSocket::HostNotFoundError:
      mLastError = tr( "Could not find the remote host" );
      break;
    case QAbstractSocket::NetworkError:
      mLastError = tr( "Attempt to read or write from socket returned an error" );
      break;
    case QAbstractSocket::ConnectionRefusedError:
      mLastError = tr( "The connection was refused by the remote host" );
      break;
    default:
      mLastError = tr( "UDP receiver error (%1)" ).arg( QMetaEnum::fromType<QAbstractSocket::SocketError>().valueToKey( error ) );
      break;
  }
  qInfo() << QStringLiteral( "UdpReceiver: Error: %1" ).arg( mLastError );

  if ( mReconnectOnDisconnect )
  {
    mConnectionFailureCount++;
  }

  if ( mConnectionFailureCount > 10 )
  {
    mReconnectOnDisconnect = false;
  }

  if ( !mReconnectOnDisconnect || mSocket->state() != QAbstractSocket::SocketState::UnconnectedState )
  {
    emit lastErrorChanged( mLastError );
  }
}
```


