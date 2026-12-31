/***************************************************************************
                        test_qml_editorwidgets.cpp
                        --------------------------
  begin                : Jul 2021
  copyright            : (C) 2021 by Mathieu Pellerin
  email                : mathieu@opengis.ch
***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "cogo/qfcogoregistry.h"
#include "qfappinterface.h"
#include "qfield.h"
#include "qfield_qml_init.h"
#include "qfplatformutilities.h"
#include "qgismobileapp.h"

#include <QQuickItem>
#include <QQuickWindow>
#include <qgis.h>
#include <qgsapplication.h>
#include <qgsproject.h>
#include <qpa/qwindowsysteminterface.h>
#include <qpa/qwindowsysteminterface_p.h>

#define REGISTER_SINGLETON( uri, _class, name ) qmlRegisterSingletonType<_class>( uri, 1, 0, name, []( QQmlEngine *engine, QJSEngine *scriptEngine ) -> QObject * { Q_UNUSED(engine); Q_UNUSED(scriptEngine); return new _class(); } )

class NmeaServer : public QObject
{
    Q_OBJECT

  public:
    enum Protocol
    {
      Udp,
      Tcp,
    };

    NmeaServer( const QString &filename,
                Protocol protocol,
                int port )
      : QObject()
      , mFilename( filename )
      , mProtocol( protocol )
      , mPort( port )
    {
    }

    void start( const QString &nmeaServerLocation )
    {
      // start a UDP server streaming NMEA strings (used in tst_positioning.qml)
      if ( nmeaServerLocation.isEmpty() )
        return;

      QString type;
      switch ( mProtocol )
      {
        case Protocol::Tcp:
          type = "tcp";
          break;
        case Protocol::Udp:
          type = "udp";
          break;
      }

      mServerProcess.setProgram( QStringLiteral( "python3" ) );
      mServerProcess.setArguments( QStringList() << QStringLiteral( "%1/nmeaserver.py" ).arg( nmeaServerLocation )
                                                 << QStringLiteral( "--type" )
                                                 << type
                                                 << QStringLiteral( "--port" )
                                                 << QString::number( mPort )
                                                 << QStringLiteral( "%1/%2" ).arg( nmeaServerLocation, mFilename ) );
      mServerProcess.start();
    }

    void kill()
    {
      // kill the server process
      mServerProcess.kill();

      if ( !mServerProcess.waitForFinished() )
        qDebug() << "Waiting for processes to terminate timed out";
    }

    QString dataDir() const { return mDataDir; }

  private:
    QString mDataDir;

    QProcess mServerProcess;

    QString mFilename;
    Protocol mProtocol;
    int mPort;
};

class StylusSimulator : public QObject
{
    Q_OBJECT

  public:
    explicit StylusSimulator( QObject *parent )
      : QObject( parent )
    {
      QWindowSystemInterfacePrivate::TabletEvent::setPlatformSynthesizesMouse( false );
    }

    Q_INVOKABLE void tap( QQuickItem *item )
    {
      const QPointF position = item->mapToScene( item->boundingRect().center() );
      sendEvent( item->window(), position, Qt::LeftButton );
      sendEvent( item->window(), position, Qt::NoButton );
    }

  private:
    void sendEvent( QWindow *window, const QPointF &position, Qt::MouseButtons buttons )
    {
      const qreal pressure = buttons ? 0.5 : 0.0;
      QWindowSystemInterface::handleTabletEvent( window, position, window->mapToGlobal( position ), static_cast<int>( QInputDevice::DeviceType::Stylus ), static_cast<int>( QPointingDevice::PointerType::Pen ), buttons, pressure, 0, 0, 0, 0, 0, 1 );
      QWindowSystemInterface::flushWindowSystemEvents();
    }
};

class Setup : public QObject
{
    Q_OBJECT

  private:
    NmeaServer mNmeaServerTrimbleR1 = NmeaServer( "TrimbleR1.txt", NmeaServer::Udp, 1958 );
    NmeaServer mNmeaServerHappy = NmeaServer( "happy.txt", NmeaServer::Tcp, 11111 );
    NmeaServer mNmeaServerHappyWithIMU = NmeaServer( "happyWithIMU.txt", NmeaServer::Udp, 1959 );
    NmeaServer mNmeaServerHappyMonch2WithIMU = NmeaServer( "happyMonch2WithIMU.txt", NmeaServer::Udp, 1960 );

    QString mDataDir;

  public:
    Setup()
    {
      qputenv( "QT_QUICK_CONTROLS_STYLE", QByteArray( "Material" ) );
      qputenv( "QT_QUICK_CONTROLS_MATERIAL_VARIANT", QByteArray( "Dense" ) );
    }

  public slots:
    void applicationAvailable()
    {
      const QStringList arguments = QCoreApplication::arguments();
      QString nmeaServerLocation;
      for ( int i = 0; i < arguments.size(); i++ )
      {
        if ( arguments[i] == QStringLiteral( "-input" ) )
        {
          if ( i + 1 < arguments.size() )
          {
            // the nmea server python script, relative to the absolute input path
            nmeaServerLocation = QString( "%1/../nmea_server" ).arg( arguments[i + 1] );
            mDataDir = QString( "%1/../testdata" ).arg( arguments[i + 1] );
          }
        }
      }

      // Start tcp/udp test servers
      mNmeaServerTrimbleR1.start( nmeaServerLocation );
      mNmeaServerHappy.start( nmeaServerLocation );
      mNmeaServerHappyWithIMU.start( nmeaServerLocation );
      mNmeaServerHappyMonch2WithIMU.start( nmeaServerLocation );

      QCoreApplication::setOrganizationName( "OPENGIS.ch" );
      QCoreApplication::setOrganizationDomain( "opengis.ch" );
      QCoreApplication::setApplicationName( Qfield::appName );

      QgsApplication::setPrefixPath( QGIS_PREFIX_PATH, true );

      QgsApplication::initQgis();
#ifdef RELATIVE_PREFIX_PATH
      QgsApplication::setPkgDataPath( QfPlatformUtilities::instance()->systemSharedDataLocation() + QStringLiteral( "/qgis" ) );
#endif
      QgsApplication::createDatabase();
    }

    void cleanupTestCase()
    {
      mNmeaServerTrimbleR1.kill();
      mNmeaServerHappy.kill();
      mNmeaServerHappyWithIMU.kill();
      mNmeaServerHappyMonch2WithIMU.kill();

      QgsApplication::exitQgis();
    }

    void qmlEngineAvailable( QQmlEngine *engine )
    {
      qmlInit( engine );

      QgisMobileapp::initDeclarative( engine );

      QgsProject::instance()->read( mDataDir + "/test_bees.qgz", Qgis::ProjectReadFlag::DontLoadProjectStyles | Qgis::ProjectReadFlag::DontLoad3DViews | Qgis::ProjectReadFlag::DontLoadLayouts );

      engine->rootContext()->setContextProperty( QStringLiteral( "qgisProject" ), QgsProject::instance() );
      engine->rootContext()->setContextProperty( QStringLiteral( "dataDir" ), mDataDir );
      engine->rootContext()->setContextProperty( QStringLiteral( "stylus" ), new StylusSimulator( engine ) );

      // QFieldCloud credentials
      engine->rootContext()->setContextProperty( QStringLiteral( "qfcUrl" ), QString::fromUtf8( qgetenv( "QFIELDCLOUD_URL" ) ) );
      engine->rootContext()->setContextProperty( QStringLiteral( "qfcUsername" ), QString::fromUtf8( qgetenv( "QFIELDCLOUD_USERNAME" ) ) );
      engine->rootContext()->setContextProperty( QStringLiteral( "qfcPassword" ), QString::fromUtf8( qgetenv( "QFIELDCLOUD_PASSWORD" ) ) );

      // QFieldCloud remote credentials
      engine->rootContext()->setContextProperty( QStringLiteral( "qfcRemoteUrl" ), QString::fromUtf8( qgetenv( "QFIELDCLOUD_REMOTE_URL" ) ) );
      engine->rootContext()->setContextProperty( QStringLiteral( "qfcRemoteUsername" ), QString::fromUtf8( qgetenv( "QFIELDCLOUD_REMOTE_USERNAME" ) ) );
      engine->rootContext()->setContextProperty( QStringLiteral( "qfcRemotePassword" ), QString::fromUtf8( qgetenv( "QFIELDCLOUD_REMOTE_PASSWORD" ) ) );

      QgsExifTools mExifTools;
      engine->rootContext()->setContextProperty( "ExifTools", QVariant::fromValue<QgsExifTools>( mExifTools ) );

      QfSettings mSettings;
      engine->rootContext()->setContextProperty( "settings", &mSettings );

      QfAppInterface *iface = new QfAppInterface( engine );
      iface->setParent( engine );
      QfAppInterface::setInstance( iface );
      engine->rootContext()->setContextProperty( QStringLiteral( "iface" ), iface );
      QfCogoRegistry *cogoRegistry = new QfCogoRegistry( engine );
      QfCogoRegistry::setInstance( cogoRegistry );
    }
};

QUICK_TEST_MAIN_WITH_SETUP( test_qml, Setup )

#include "test_qml.moc"
