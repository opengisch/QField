/***************************************************************************
                            qffeaturelistmodel.cpp
                              -------------------
              begin                : 10.12.2014
              copyright            : (C) 2014 by Matthias Kuhn
              email                : matthias.kuhn (at) opengis.ch
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QFMULTIFEATURELISTMODEL_H
#define QFMULTIFEATURELISTMODEL_H

#include "qfidentifytool.h"
#include "qfmultifeaturelistmodelbase.h"

#include <QAbstractItemModel>
#include <QSortFilterProxyModel>
#include <qgsfeaturerequest.h>

/**
 * \ingroup core
 */
class QfMultiFeatureListModel : public QSortFilterProxyModel
{
    Q_OBJECT

    Q_PROPERTY( int count READ count NOTIFY countChanged )
    Q_PROPERTY( QList<QgsFeature> selectedFeatures READ selectedFeatures NOTIFY selectedCountChanged )
    Q_PROPERTY( QgsVectorLayer *selectedLayer READ selectedLayer NOTIFY selectedLayerChanged )
    Q_PROPERTY( int selectedCount READ selectedCount NOTIFY selectedCountChanged )
    Q_PROPERTY( bool canEditAttributesSelection READ canEditAttributesSelection NOTIFY selectedCountChanged )
    Q_PROPERTY( bool canMergeSelection READ canMergeSelection NOTIFY selectedCountChanged )
    Q_PROPERTY( bool canDeleteSelection READ canDeleteSelection NOTIFY selectedCountChanged )
    Q_PROPERTY( bool canDuplicateSelection READ canDuplicateSelection NOTIFY selectedCountChanged )
    Q_PROPERTY( bool canMoveSelection READ canMoveSelection NOTIFY selectedCountChanged )
    Q_PROPERTY( bool canRotateSelection READ canRotateSelection NOTIFY selectedCountChanged )
    Q_PROPERTY( bool canProcessSelection READ canProcessSelection NOTIFY selectedCountChanged )

  public:
    enum FeatureListRoles
    {
      FeatureIdRole = Qt::UserRole + 1,
      FeatureSelectedRole,
      FeatureNameRole,
      FeatureRole,
      LayerNameRole,
      LayerRole,
      GeometryRole,
      CrsRole,
      DeleteFeatureRole,
      EditGeometryRole,
      ConditionalTextColorRole,
      ConditionalBackgroundColorRole,
      ConditionalFontBoldRole,
      ConditionalFontItalicRole,
      ConditionalFontUnderlineRole,
      ConditionalFontStrikeOutRole,
      ExtrusionRole,
    };

    explicit QfMultiFeatureListModel( QObject *parent = nullptr );

    /**
     * Resets the model to contain features found from a list of \a requests.
     */
    void setFeatures( const QMap<QgsVectorLayer *, QgsFeatureRequest> &requests );

    /**
     * Resets the model to contain features found from a \a vl with the possibility of filtering by a \a filter expression
     * and/or an \a extent.
     */
    Q_INVOKABLE void setFeatures( QgsVectorLayer *vl, const QString &filter, const QgsRectangle &extent = QgsRectangle() );

    /**
     * Resets the model to contain the content of \a markupCollection.
     */
    Q_INVOKABLE void setFeatures( QfMarkupCollection *markupCollection );

    /**
     * Appends features from a list of \a results.
     */
    void appendFeatures( const QList<QfIdentifyTool::IdentifyResult> &results );

    /**
     * Resets the model to either an empty feature list or one that contains only the selected features.
     * \param keepSelected if set to TRUE, selected features will be kept when resetting the model.
     */
    Q_INVOKABLE void clear( const bool keepSelected = false );

    /**
     * Selects all features of the layer within which one or more features are currently selected.
     * If no feature is selected, the layer of the first feature in the model is used.
     */
    Q_INVOKABLE void selectAll();

    /**
     * Empties the list of selected features.
     */
    Q_INVOKABLE void clearSelection();

    /**
     * Returns the number of features in the model.
     */
    int count() const;

    /**
     * Returns the number of selected features in the model.
     */
    int selectedCount() const;

    //! Returns TRUE if the selected features can have their attributes value changed
    bool canEditAttributesSelection() const;

    //! Returns TRUE if the selected features can be merged
    bool canMergeSelection() const;

    //! Returns TRUE if the selected features can be deleted
    bool canDeleteSelection() const;

    //! Returns TRUE if the selected features can be duplicated onto their associated layer
    bool canDuplicateSelection() const;

    //! Returns TRUE if the selected features' geometry can be moved
    bool canMoveSelection() const;

    //! Returns TRUE if the selected features' geometry can be rotated
    bool canRotateSelection() const;

    //! Returns TRUE if the selected features can run processing algorithms
    bool canProcessSelection() const;

    /**
     * Merges selected features by updating the first seleted feature's geometry
     * to a combination (i.e. union) of geometries of all selected features.
     *
     * All but the first feature will then be removed from the vector layer containing
     * the selected features.
     */
    Q_INVOKABLE bool mergeSelection();

    /**
     * Deletes a feature from a vector layer
     *
     * \param layer The layer from which a feature will be removed
     * \param fid The id of the feature to remove
     */
    Q_INVOKABLE bool deleteFeature( QgsVectorLayer *layer, QgsFeatureId fid );

    //! Deletes selected features
    Q_INVOKABLE bool deleteSelection();

    /**
     * Duplicates a feature on a given layer
     *
     * \param layer The layer within which the feature will be duplicated
     * \param feature The feature to be duplicated
     */
    Q_INVOKABLE bool duplicateFeature( QgsVectorLayer *layer, const QgsFeature &feature );

    //! Duplicates selected features onto their associated layer
    Q_INVOKABLE bool duplicateSelection();

    /**
     * Moves selected feature(s) geometry by \a x and \a y. For a single feature with a singlepart point
     * geometry containing Z and/or M values will adopt non-null values from the \a destinationPoint.
     */
    Q_INVOKABLE bool moveSelection( const double x, const double y, const QgsPoint &destinationPoint );

    //! Rotate selected features along a given \a vector.
    Q_INVOKABLE bool rotateSelection( const double angle );

    /**
     * Toggles the selection state of a given item.
     * \param item the item's row number
     */
    Q_INVOKABLE void toggleSelectedItem( int item );

    /**
     * Returns the list of currently selected features.
     */
    QList<QgsFeature> selectedFeatures();

    /**
     * Returns the vector layer within which one or more features are currently selected
     */
    QgsVectorLayer *selectedLayer();

  signals:

    void countChanged();

    void selectedCountChanged();

    void selectedLayerChanged();

  protected:
    virtual bool filterAcceptsRow( int source_row, const QModelIndex &source_parent ) const override;

    void adjustFilterToSelectedCount();

  private:
    QfMultiFeatureListModelBase *mSourceModel = nullptr;

    QPointer<QgsVectorLayer> mFilterLayer;
};

#endif // QFMULTIFEATURELISTMODEL_H
