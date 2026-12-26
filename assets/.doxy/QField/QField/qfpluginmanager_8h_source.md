

# File qfpluginmanager.h

[**File List**](files.md) **>** [**app**](dir_5194e5fea318fda12687127c23f8aba1.md) **>** [**qfpluginmanager.h**](qfpluginmanager_8h.md)

[Go to the documentation of this file](qfpluginmanager_8h.md)


```C++
/***************************************************************************
 qfpluginmanager.h - QfPluginManager

 ---------------------
 begin                : 14.05.2024
 copyright            : (C) 2024 by Mathieu Pellerin
 email                : mathieu (at) opengis.ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QFPLUGINMANAGER_H
#define QFPLUGINMANAGER_H

#include "qfpluginmodel.h"

#include <QObject>
#include <QQmlEngine>
#include <QTranslator>

class QfPluginInformation
{
    Q_GADGET

    Q_PROPERTY( QString uuid MEMBER uuid )
    Q_PROPERTY( QString name MEMBER name )
    Q_PROPERTY( QString description MEMBER description )
    Q_PROPERTY( QString author MEMBER author )
    Q_PROPERTY( QString homepage MEMBER homepage )
    Q_PROPERTY( QString icon MEMBER icon )
    Q_PROPERTY( QString version MEMBER version )
    Q_PROPERTY( bool bundled MEMBER bundled )

  public:
    QfPluginInformation( const QString &uuid = QString(), const QString &name = QString(), const QString &description = QString(), const QString &author = QString(), const QString &homepage = QString(), const QString &icon = QString() )
      : uuid( uuid )
      , name( name )
      , description( description )
      , author( author )
      , homepage( homepage )
      , icon( icon )
    {}
    ~QfPluginInformation() = default;

    QString uuid;
    QString name;
    QString description;
    QString author;
    QString homepage;
    QString icon;

    bool locallyAvailable = false;
    QString path;
    QString version;

    bool remotelyAvailable = false;
    bool updateAvailable = false;
    QString downloadLink;
    QString remoteVersion;

    bool bundled = false;
    bool trusted = false;
    bool enabled = false;
    bool configurable = false;
};

Q_DECLARE_METATYPE( QfPluginInformation )


class QfPluginManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY( QfPluginModel *pluginModel READ pluginModel NOTIFY pluginModelChanged )
    Q_PROPERTY( QList<QfPluginInformation> availableAppPlugins READ availableAppPlugins NOTIFY availableAppPluginsChanged )

  public:
    explicit QfPluginManager( QQmlEngine *engine );

    QList<QfPluginInformation> availableAppPlugins() const;

    void loadPlugin( const QString &pluginPath, const QString &pluginName, bool skipPermissionCheck = false, bool isProjectPlugin = false );

    void unloadPlugin( const QString &pluginPath );

    void unloadPlugins();

    Q_INVOKABLE void grantRequestedPluginPermission( bool permanent = false );

    Q_INVOKABLE void denyRequestedPluginPermission( bool permanent = false );

    Q_INVOKABLE void clearPluginPermissions();

    Q_INVOKABLE void enableAppPlugin( const QString &uuid );

    Q_INVOKABLE void disableAppPlugin( const QString &uuid );

    Q_INVOKABLE void configureAppPlugin( const QString &uuid );

    Q_INVOKABLE bool isAppPluginEnabled( const QString &uuid ) const;

    Q_INVOKABLE bool isAppPluginConfigurable( const QString &uuid ) const;

    Q_INVOKABLE bool isProjectPluginEnabled( const QString &path ) const;

    Q_INVOKABLE void denyProjectPluginPermission( const QString &path );

    void restoreAppPlugins();

    Q_INVOKABLE void installFromUrl( const QString &url );

    Q_INVOKABLE void installFromFile( const QString &path );

    Q_INVOKABLE void installFromRepository( const QString &uuid );

    Q_INVOKABLE void uninstall( const QString &uuid );

    static QString findProjectPlugin( const QString &projectPath );

    QfPluginModel *pluginModel() const;


  signals:
    void pluginPermissionRequested( const QString &pluginName, bool isProjectPlugin );

    void appPluginEnabled( const QString &uuid );
    void appPluginDisabled( const QString &uuid );

    void projectPluginEnabled();

    void installTriggered( const QString &name );
    void installProgress( double progress );
    void installEnded( const QString &uuid = QString(), const QString &error = QString() );

    void availableAppPluginsChanged();
    void pluginModelChanged();

  private slots:
    void handlePluginDestroyed( const QString &pluginUuid );
    void handleWarnings( const QList<QQmlError> &warnings );
    void callPluginMethod( const QString &uuid, const QString &methodName ) const;

  private:
    void installFromZip( const QString &filePath, const QString &url );

    QQmlEngine *mEngine = nullptr;
    QMap<QString, QPointer<QObject>> mLoadedPlugins;
    QMap<QString, QTranslator *> mLoadedPluginTranslators;

    QString mPermissionRequestPluginPath;

    QfPluginModel *mPluginModel = nullptr;

    QString mPendingInstallFilePath;
    QString mPendingInstallUrl;
};

#endif // QFPLUGINMANAGER_H
```


