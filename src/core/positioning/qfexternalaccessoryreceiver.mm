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
#include "qfield.h"

#include <QDebug>

#include <ExternalAccessory/ExternalAccessory.h>

static NSString *const sEmlidNmeaProtocol = @"com.emlid.nmea";
static NSString *const sEmlidCorrectionsProtocol = @"com.emlid.corrections";
static NSString *const sBadElfProtocol = @"com.bad-elf.gnss";
static NSArray<NSString *> *const sNmeaProtocols = @[sEmlidNmeaProtocol, sBadElfProtocol];

// Bad Elf receivers wait for this message before streaming NMEA sentences, see
// https://github.com/BadElf/gps-sdk/wiki/Integration-Guide:-iOS-&-iPadOS
static QByteArray badElfSessionMessage()
{
  const QString bundleIdentifier = QString::fromNSString( [[NSBundle mainBundle] bundleIdentifier] );
  const QByteArray sentence = QStringLiteral( "PBEJS,{\"method\":\"session\",\"params\":{\"appName\":\"%1\",\"appId\":\"%2\",\"appVersion\":\"%3\",\"msgs\":\"NMEA\"}}" ).arg( Qfield::appName, bundleIdentifier, Qfield::appVersion ).toUtf8();
  char checksum = 0;
  for ( const char character : sentence )
  {
    checksum ^= character;
  }
  return "$" + sentence + "*" + QByteArray::number( static_cast<uchar>( checksum ), 16 ).rightJustified( 2, '0' ).toUpper() + "\r\n";
}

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
    EASession *correctionsSession = nil;
    NSOutputStream *outputStream = nil;
    ExternalAccessoryStreamDelegate *streamDelegate = nil;
    QByteArray outputData;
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

        case NSStreamEventHasSpaceAvailable:
          writeOutputData();
          break;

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

QfAbstractGnssReceiver::Capabilities QfExternalAccessoryReceiver::capabilities() const
{
  return QfAbstractGnssReceiver::Capabilities() | QfAbstractGnssReceiver::OrthometricAltitude | QfAbstractGnssReceiver::Logging | QfAbstractGnssReceiver::NtripCorrection;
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

  if ( [mSession->session.protocolString isEqualToString:sBadElfProtocol] )
  {
    mSession->outputData = badElfSessionMessage();
    mSession->outputStream = mSession->session.outputStream;
  }
  else if ( [mSession->session.protocolString isEqualToString:sEmlidNmeaProtocol] )
  {
    mSession->correctionsSession = [[EASession alloc] initWithAccessory:mSession->session.accessory forProtocol:sEmlidCorrectionsProtocol];
    mSession->outputStream = mSession->correctionsSession.outputStream;
  }

  NSStream *streams[] = { mSession->session.inputStream, mSession->outputStream };
  for ( NSStream *stream : streams )
  {
    stream.delegate = mSession->streamDelegate;
    [stream scheduleInRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
    [stream open];
  }

  qInfo() << "ExternalAccessoryReceiver: Session opened with protocol" << QString::fromNSString( mSession->session.protocolString );
  mBuffer->open( QIODevice::ReadWrite | QIODevice::Truncate );
  setSocketState( QAbstractSocket::ConnectedState );
}

void QfExternalAccessoryReceiver::closeSession()
{
  if ( !mSession->session )
  {
    return;
  }

  NSStream *streams[] = { mSession->session.inputStream, mSession->outputStream };
  for ( NSStream *stream : streams )
  {
    stream.delegate = nil;
    [stream close];
    [stream removeFromRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
  }
  mSession->session = nil;
  mSession->correctionsSession = nil;
  mSession->outputStream = nil;
  mSession->outputData.clear();

  mLastGnssPositionValid = false;
}

void QfExternalAccessoryReceiver::writeOutputData()
{
  if ( mSession->outputData.isEmpty() || !mSession->outputStream.hasSpaceAvailable )
  {
    return;
  }

  const NSInteger bytesWritten = [mSession->outputStream write:reinterpret_cast<const uint8_t *>( mSession->outputData.constData() ) maxLength:mSession->outputData.size()];
  if ( bytesWritten > 0 )
  {
    mSession->outputData.remove( 0, bytesWritten );
  }
}

void QfExternalAccessoryReceiver::onCorrectionDataReceived( const QByteArray &data )
{
  if ( !mSession->outputStream )
  {
    return;
  }

  mSession->outputData.append( data );
  writeOutputData();
}
