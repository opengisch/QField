/***************************************************************************
  qfprojectinfo.h - QfProjectInfo

 ---------------------
 begin                : 14.2.2021
 copyright            : (C) 2021 by Mathieu Pellerin
 email                : nirvn dot asia at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/


#ifndef QFPROJECTINFO_H
#define QFPROJECTINFO_H

#include "qfcloudutils.h"
#include "qflayertreemodel.h"
#include "qfmarkupcollection.h"
#include "qfmarkupmanager.h"
#include "qftrackingmodel.h"
#include "qgsquickmapcanvasmap.h"
#include "qgsquickmapsettings.h"

#include <QObject>
#include <QSettings>
#include <QTimer>

class QfFlatLayerTreeModel;

/**
 * This class stores current projection information such as
 * extent and map theme in order for those to be saved and
 * afterwards restored when the project is re-opened.
 * \ingroup core
 */
class QfProjectInfo : public QObject
{
    Q_OBJECT

    /**
     * The file path associated with the currently opened project.
     */
    Q_PROPERTY( QString filePath READ filePath WRITE setFilePath NOTIFY filePathChanged )

    /**
     * The map settings object, used to keep track of details such as the map extent.
     */
    Q_PROPERTY( QgsQuickMapSettings *mapSettings READ mapSettings WRITE setMapSettings NOTIFY mapSettingsChanged )

    /**
     * The layer tree model object, used to keep track of details such as layer visibility, selected map theme, etc.
     */
    Q_PROPERTY( QfFlatLayerTreeModel *layerTree READ layerTree WRITE setLayerTree NOTIFY layerTreeChanged )

    /**
     * The markup manager used to keep track of collections.
     */
    Q_PROPERTY( QfMarkupManager *markups READ markupManager WRITE setMarkupManager NOTIFY markupManagerChanged )

    /**
     * The state mode (browse vs. digitizing) for the currently opened project.
     */
    Q_PROPERTY( QString stateMode READ stateMode WRITE setStateMode NOTIFY stateModeChanged )

    /**
     * The active layer for the currently opened project.
     */
    Q_PROPERTY( QgsMapLayer *activeLayer READ activeLayer WRITE setActiveLayer NOTIFY activeLayerChanged )

    /**
     * The active markup collection for the currently opened project.
     */
    Q_PROPERTY( QfMarkupCollection *activeCollection READ activeCollection WRITE setActiveCollection NOTIFY activeCollectionChanged )

    /**
     * The tracking model object, used to save and restore tracking session for individual vector layers.
     */
    Q_PROPERTY( QfTrackingModel *trackingModel READ trackingModel WRITE setTrackingModel NOTIFY trackingModelChanged )

    /**
     * The snapping enabled state for the currently opened project.
     */
    Q_PROPERTY( bool snappingEnabled READ snappingEnabled WRITE setSnappingEnabled NOTIFY snappingEnabledChanged )

    /**
     * Set cloud user information for offline usage.
     */
    Q_PROPERTY( QfCloudUserInformation cloudUserInformation READ cloudUserInformation WRITE setCloudUserInformation NOTIFY cloudUserInformationChanged )

  public:
    explicit QfProjectInfo( QObject *parent = nullptr );

    virtual ~QfProjectInfo() = default;

    //! \copydoc QfProjectInfo::filePath
    void setFilePath( const QString &filePath );

    //! \copydoc QfProjectInfo::filePath
    QString filePath() const;

    //! \copydoc QfProjectInfo::mapSettings
    void setMapSettings( QgsQuickMapSettings *mapSettings );

    //! \copydoc QfProjectInfo::mapSettings
    QgsQuickMapSettings *mapSettings() const;

    //! \copydoc QfProjectInfo::layerTree
    void setLayerTree( QfFlatLayerTreeModel *layerTree );

    //! \copydoc QfProjectInfo::layerTree
    QfFlatLayerTreeModel *layerTree() const;

    //! \copydoc QfProjectInfo::markupManager
    void setMarkupManager( QfMarkupManager *markupManager );

    //! \copydoc QfProjectInfo::markupManager
    QfMarkupManager *markupManager() const;

    //! \copydoc QfProjectInfo::trackingModel
    void setTrackingModel( QfTrackingModel *trackingModel );

    //! \copydoc QfProjectInfo::trackingModel
    QfTrackingModel *trackingModel() const;

    /**
     * Saves the \a layer style to the current project information settings
     */
    Q_INVOKABLE void saveLayerStyle( QgsMapLayer *layer );

    /**
     * Saves the current state (visibility and collapse status) of the layer tree
     */
    Q_INVOKABLE void saveLayerTreeState();

    /**
     * Saves the current snapping configuration settings
     */
    Q_INVOKABLE void saveLayerSnappingConfiguration( QgsMapLayer *layer );

    /**
     * Saves the vector \a layer fields that are remembered during feature additions
     */
    Q_INVOKABLE void saveLayerRememberedFields( QgsMapLayer *layer );

    /**
     * Saves the currently visible markup collections
     */
    Q_INVOKABLE void saveVisibleMarkupCollections();

    /**
     * Restores the currently visible markup collections
     */
    Q_INVOKABLE void restoreVisibleMarkupCollections();

    /**
     * Saves the state \a mode for the current project
     */
    void setStateMode( const QString &mode );

    /**
     * Returns the saved state mode for the current project
     */
    QString stateMode() const;

    /**
     * Saves the active \a layer within the current project
     */
    void setActiveLayer( QgsMapLayer *layer );

    /**
     * Returns the saved active layer for the current project
     * or nullptr if active layer was not saved or isn't present
     */
    QgsMapLayer *activeLayer() const;

    /**
     * Saves the active markup \a collection within the current project
     */
    void setActiveCollection( QfMarkupCollection *collection );

    /**
     * Returns the saved active markup collection for the current project
     * or nullptr if the active markup collection was not saved or isn't present
     */
    QfMarkupCollection *activeCollection() const;

    /**
     * Returns the saved snapping enabed state for the current project
     */
    bool snappingEnabled() const;

    /**
     * Saves the snapping \a enabled state for the current project
     */
    void setSnappingEnabled( bool enabled );

    /**
     * Returns the saved cloud user infomation for offline usage
     */
    QfCloudUserInformation cloudUserInformation() const;

    /**
     * Saves the cloud user infomation for offline usage
     */
    void setCloudUserInformation( const QfCloudUserInformation &cloudUserInformation );

    /**
     * Restores last saved cloud user information details attached to the current project
     */
    Q_INVOKABLE void restoreCloudUserInformation();

    //! Save an ongoing vector \a layer tracking session details
    Q_INVOKABLE void saveTracker( QgsVectorLayer *layer );

    //! Restore the last tracking session that occurred within a vector \a layer.
    Q_INVOKABLE QModelIndex restoreTracker( QgsVectorLayer *layer );

    Q_INVOKABLE void saveVariable( const QString &name, const QString &value );

    //! Restore various project settings
    static void restoreSettings( QString &projectFilePath, QgsProject *project, QgsQuickMapCanvasMap *mapCanvas, QfFlatLayerTreeModel *layerTree );

    //! Retrieves configuration of the title decoration
    Q_INVOKABLE QVariantMap getTitleDecorationConfiguration();

    //! Retrieves configuration of the copyright decoration
    Q_INVOKABLE QVariantMap getCopyrightDecorationConfiguration();

    //! Retrieves configuration of the image decoration
    Q_INVOKABLE QVariantMap getImageDecorationConfiguration();

    //! Retrieves configuration of the grid decoration
    Q_INVOKABLE QVariantMap getGridDecorationConfiguration();

    //! Retrieves the default active layer for a given map theme
    Q_INVOKABLE QgsMapLayer *getDefaultActiveLayerForMapTheme( const QString &mapTheme );

  signals:

    void filePathChanged();
    void mapSettingsChanged();
    void layerTreeChanged();
    void markupManagerChanged();
    void stateModeChanged();
    void activeLayerChanged();
    void activeCollectionChanged();
    void trackingModelChanged();
    void snappingEnabledChanged();
    void cloudUserInformationChanged();

  private slots:

    void extentChanged();
    void rotationChanged();
    void temporalStateChanged();
    void mapThemeChanged();

  private:
    void saveExtent();
    void saveRotation();
    void saveTemporalState();

    QSettings mSettings;
    QString mFilePath;

    QgsQuickMapSettings *mMapSettings = nullptr;
    QTimer mSaveExtentTimer;
    QTimer mSaveRotationTimer;
    QTimer mSaveTemporalStateTimer;

    QfFlatLayerTreeModel *mLayerTree = nullptr;
    QfTrackingModel *mTrackingModel = nullptr;
    QfMarkupManager *mMarkupManager = nullptr;

    bool mIsTemporal = false;
};

#endif // QFPROJECTINFO_H
