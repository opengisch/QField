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

/**
 * \ingroup app
 */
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

/**
 * \ingroup app
 */
class QfPluginManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY( QfPluginModel *pluginModel READ pluginModel NOTIFY pluginModelChanged )
    Q_PROPERTY( QList<QfPluginInformation> availableAppPlugins READ availableAppPlugins NOTIFY availableAppPluginsChanged )

  public:
    /**
     * Constructs a PluginManager with the given \a engine.
     */
    explicit QfPluginManager( QQmlEngine *engine );

    /**
     * Returns the list of available app plugins installed locally.
     */
    QList<QfPluginInformation> availableAppPlugins() const;

    /**
     * Loads a plugin from \a pluginPath and registers it under \a pluginName.
     * Optionally skips permission checks and marks it as a project plugin.
     */
    void loadPlugin( const QString &pluginPath, const QString &pluginName, bool skipPermissionCheck = false, bool isProjectPlugin = false );

    /**
     * Unloads the plugin loaded from \a pluginPath.
     */
    void unloadPlugin( const QString &pluginPath );

    /**
     * Unloads all currently loaded plugins.
     */
    void unloadPlugins();

    /**
     * Grants permission to the last plugin that requested it.
     * If \a permanent is true, saves this choice.
     */
    Q_INVOKABLE void grantRequestedPluginPermission( bool permanent = false );

    /**
     * Denies permission to the last plugin that requested it.
     * If \a permanent is true, saves this choice.
     */
    Q_INVOKABLE void denyRequestedPluginPermission( bool permanent = false );

    /**
     * Clears all saved plugin permissions except those explicitly enabled by the user.
     */
    Q_INVOKABLE void clearPluginPermissions();

    /**
     * Enables the application plugin identified by \a uuid.
     */
    Q_INVOKABLE void enableAppPlugin( const QString &uuid );

    /**
     * Disables the application plugin identified by \a uuid.
     */
    Q_INVOKABLE void disableAppPlugin( const QString &uuid );

    /**
     * Opens the configuration interface for the plugin identified by \a uuid.
     */
    Q_INVOKABLE void configureAppPlugin( const QString &uuid );

    /**
     * Returns true if the application plugin with \a uuid is currently enabled.
     */
    Q_INVOKABLE bool isAppPluginEnabled( const QString &uuid ) const;

    /**
     * Returns true if the application plugin with \a uuid is configurable.
     */
    Q_INVOKABLE bool isAppPluginConfigurable( const QString &uuid ) const;

    /**
     * Returns true if a plugin is currently enabled for a given project \a path.
     */
    Q_INVOKABLE bool isProjectPluginEnabled( const QString &path ) const;

    /**
     * Denies permission for a given project \a path to load a project plugin.
     */
    Q_INVOKABLE void denyProjectPluginPermission( const QString &path );

    /**
     * Restores and loads previously enabled application plugins.
     */
    void restoreAppPlugins();

    /**
     * Installs a plugin from the given \a url.
     */
    Q_INVOKABLE void installFromUrl( const QString &url );

    /**
     * Installs a plugin from a local zip file at \a path.
     * \note The zip file is removed once the installation attempt has completed.
     */
    Q_INVOKABLE void installFromFile( const QString &path );

    /**
     * Installs a plugin from the given repository \a uuid.
     */
    Q_INVOKABLE void installFromRepository( const QString &uuid );

    /**
     * Uninstalls the application plugin identified by \a uuid.
     */
    Q_INVOKABLE void uninstall( const QString &uuid );

    /**
     * Finds and returns the plugin path corresponding to a project at \a projectPath.
     * Returns an empty string if none is found.
     */
    static QString findProjectPlugin( const QString &projectPath );

    /**
     * Returns the plugin model used by this manager.
     */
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
