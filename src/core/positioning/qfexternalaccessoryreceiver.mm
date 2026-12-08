/***************************************************************************
  qfexternalaccessoryreceiver.mm - QfExternalAccessoryReceiver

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

#include "qfexternalaccessoryreceiver.h"

#include <QDebug>

#include <ExternalAccessory/ExternalAccessory.h>

static NSArray<NSString *> *const sNmeaProtocols = @[@"com.emlid.nmea"];

@interface ExternalAccessoryStreamDelegate : NSObject <NSStreamDelegate>
@property( nonatomic, copy ) void ( ^streamEventHandler )( NSStream *, NSStreamEvent );
@end

@implementation ExternalAccessoryStreamDelegate

- ( void )stream:( NSStream * )stream handleEvent:( NSStreamEvent )eventCode
{
  self.streamEventHandler( stream, eventCode );
}
@end

class QfExternalAccessoryReceiver::SessionContainer
{
  public:
    EASession *session = nil;
    ExternalAccessoryStreamDelegate *streamDelegate = nil;
};

QLatin1String QfExternalAccessoryReceiver::identifier = QLatin1String( "externalaccessory" );

QfExternalAccessoryReceiver::QfExternalAccessoryReceiver( const QString &serialNumber, QObject *parent )
  : QfNmeaGnssReceiver( parent )
  , mSerialNumber( serialNumber )
  , mBuffer( new QBuffer( this ) )
  , mSession( new SessionContainer() )
{
  mSession->streamDelegate = [[ExternalAccessoryStreamDelegate alloc] init];
  mSession->streamDelegate.streamEventHandler = ^( NSStream *stream, NSStreamEvent eventCode ) {
      switch ( eventCode )
      {
        case NSStreamEventHasBytesAvailable:
        {
          uint8_t bytes[1024];
          const NSInteger bytesRead = [( NSInputStream * ) stream read:bytes maxLength:sizeof( bytes )];
          if ( bytesRead > 0 )
          {
            // Keep the bytes the NMEA connection has not read yet, it reads on a queued signal
            mBuffer->buffer().remove( 0, mBuffer->pos() );
            mBuffer->seek( mBuffer->size() );
            mBuffer->write( reinterpret_cast<const char *>( bytes ), bytesRead );
            mBuffer->seek( 0 );
          }
          break;
        }

        case NSStreamEventErrorOccurred:
        case NSStreamEventEndEncountered:
          qInfo() << "ExternalAccessoryReceiver: Stream ended" << QString::fromNSString( stream.streamError.localizedDescription );
          closeSession();
          setSocketState( QAbstractSocket::ConnectingState );
          mReconnectTimer.start();
          break;

        default:
          break;
      }
  };

  mReconnectTimer.setSingleShot( true );
  mReconnectTimer.setInterval( 2000 );
  connect( &mReconnectTimer, &QTimer::timeout, this, &QfExternalAccessoryReceiver::openSession );

  initNmeaConnection( mBuffer );
  setValid( !mSerialNumber.isEmpty() );
}

QfExternalAccessoryReceiver::~QfExternalAccessoryReceiver()
{
  disconnectDevice();
  delete mSession;
}

void QfExternalAccessoryReceiver::handleConnectDevice()
{
  if ( mSerialNumber.isEmpty() )
  {
    return;
  }
  qInfo() << "ExternalAccessoryReceiver: Initiating connection to accessory:" << mSerialNumber;

  mReconnectTimer.stop();
  closeSession();
  openSession();
}

void QfExternalAccessoryReceiver::handleDisconnectDevice()
{
  mReconnectTimer.stop();
  closeSession();
  setSocketState( QAbstractSocket::UnconnectedState );
}

void QfExternalAccessoryReceiver::openSession()
{
  for ( EAAccessory *accessory in [[EAAccessoryManager sharedAccessoryManager] connectedAccessories] )
  {
    NSString *protocol = [accessory.protocolStrings firstObjectCommonWithArray:sNmeaProtocols];
    if ( protocol && QString::fromNSString( accessory.serialNumber ) == mSerialNumber )
    {
      mSession->session = [[EASession alloc] initWithAccessory:accessory forProtocol:protocol];
      break;
    }
  }

  if ( !mSession->session )
  {
    setSocketState( QAbstractSocket::ConnectingState );
    mReconnectTimer.start();
    return;
  }

  NSInputStream *inputStream = mSession->session.inputStream;
  inputStream.delegate = mSession->streamDelegate;
  [inputStream scheduleInRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
  [inputStream open];

  qInfo() << "ExternalAccessoryReceiver: Session opened with protocol" << QString::fromNSString( mSession->session.protocolString );
  mBuffer->open( QIODevice::ReadWrite | QIODevice::Truncate );
  setSocketState( QAbstractSocket::ConnectedState );
}

void QfExternalAccessoryReceiver::closeSession()
{
  NSInputStream *inputStream = mSession->session.inputStream;
  inputStream.delegate = nil;
  [inputStream close];
  [inputStream removeFromRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
  mSession->session = nil;

  mLastGnssPositionValid = false;
}
