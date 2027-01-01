/***************************************************************************
  qffeaturelistmodel.h - QfFeatureListModel

 ---------------------
 begin                : 1.2.2017
 copyright            : (C) 2017 by Matthias Kuhn
 email                : matthias@opengis.ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QFFEATURELISTMODEL_H
#define QFFEATURELISTMODEL_H

#include "qfappexpressioncontextscopesgenerator.h"
#include "qffeatureexpressionvaluesgatherer.h"

#include <QAbstractItemModel>
#include <QTimer>
#include <qfstringutils.h>
#include <qgsfeature.h>
#include <qgsstringutils.h>

class QgsVectorLayer;

/**
 * Provides access to a list of features from a layer.
 * For each feature, the display expression is exposed as DisplayRole
 * and a keyField as KeyFieldRole for a unique identifier.
 * If a displayValueField is set it replaces the display expression of the layer.
 * \ingroup core
 */
class QfFeatureListModel : public QAbstractItemModel
{
    Q_OBJECT

    /**
     * The vector layer to list
     */
    Q_PROPERTY( QgsVectorLayer *currentLayer READ currentLayer WRITE setCurrentLayer NOTIFY currentLayerChanged )

    /**
     * The primary key field
     */
    Q_PROPERTY( QString keyField READ keyField WRITE setKeyField NOTIFY keyFieldChanged )

    /**
     * The display value field
     */
    Q_PROPERTY( QString displayValueField READ displayValueField WRITE setDisplayValueField NOTIFY displayValueFieldChanged )

    /**
     * The grouping key field
     */
    Q_PROPERTY( QString groupField READ groupField WRITE setGroupField NOTIFY groupFieldChanged )

    /**
     * Set to TRUE if the group name will be displayed in the list
     */
    Q_PROPERTY( bool displayGroupName READ displayGroupName WRITE setDisplayGroupName NOTIFY displayGroupNameChanged )

    /**
     * Set to TRUE if features should be ordered by value
     */
    Q_PROPERTY( bool orderByValue READ orderByValue WRITE setOrderByValue NOTIFY orderByValueChanged )

    /**
     * Set to TRUE if features should be ordered by a field
     */
    Q_PROPERTY( bool orderByField READ orderByField WRITE setOrderByField NOTIFY orderByFieldChanged )

    /**
     * Name of field to order features by
     */
    Q_PROPERTY( QString orderByFieldName READ orderByFieldName WRITE setOrderByFieldName NOTIFY orderByFieldNameChanged )

    /**
     * Set to TRUE if null values are allowed in the list
     */
    Q_PROPERTY( bool addNull READ addNull WRITE setAddNull NOTIFY addNullChanged )

    /**
     * Set to TRUE if each non-NULL key value should only be listed once
     */
    Q_PROPERTY( bool uniqueValues READ uniqueValues WRITE setUniqueValues NOTIFY uniqueValuesChanged )

    /**
     * Expression to filter features with. Empty string if no filter is applied.
     */
    Q_PROPERTY( QString filterExpression READ filterExpression WRITE setFilterExpression NOTIFY filterExpressionChanged )

    /**
     * The current search term used to filter items.
     */
    Q_PROPERTY( QString searchTerm READ searchTerm WRITE setSearchTerm NOTIFY searchTermChanged )

    /**
     * The current form feature, used to evaluate expressions such as `current_value('attr1')`
     */
    Q_PROPERTY( QgsFeature currentFormFeature READ currentFormFeature WRITE setCurrentFormFeature NOTIFY currentFormFeatureChanged )

    /**
     * The application expression context scope generator used when filtering by expression
     */
    Q_PROPERTY( QfAppExpressionContextScopesGenerator *appExpressionContextScopesGenerator READ appExpressionContextScopesGenerator WRITE setAppExpressionContextScopesGenerator NOTIFY appExpressionContextScopesGeneratorChanged )

  public:
    enum FeatureListRoles
    {
      KeyFieldRole = Qt::UserRole + 1,
      DisplayStringRole,
      GroupFieldRole,
      FeatureIdRole,
    };

    Q_ENUM( FeatureListRoles )

    explicit QfFeatureListModel( QObject *parent = nullptr );
    ~QfFeatureListModel();

    virtual QModelIndex index( int row, int column, const QModelIndex &parent ) const override;
    virtual QModelIndex parent( const QModelIndex &child ) const override;
    virtual int rowCount( const QModelIndex &parent = QModelIndex() ) const override;
    virtual int columnCount( const QModelIndex &parent ) const override;
    virtual QVariant data( const QModelIndex &index, int role ) const override;

    Q_INVOKABLE QVariant dataFromRowIndex( int row, int role ) { return data( index( row, 0, QModelIndex() ), role ); }

    /**
     * Returns the first feature matching the key  \a value.
     */
    Q_INVOKABLE QgsFeature getFeatureFromKeyValue( const QVariant &value ) const;

    /**
     * Returns the first feature matching the key  \a id.
     */
    Q_INVOKABLE QgsFeature getFeatureById( QgsFeatureId id ) const;

    virtual QHash<int, QByteArray> roleNames() const override;

    QgsVectorLayer *currentLayer() const;
    void setCurrentLayer( QgsVectorLayer *currentLayer );

    QString keyField() const;
    void setKeyField( const QString &keyField );

    QString displayValueField() const;
    void setDisplayValueField( const QString &displayValueField );

    QString groupField() const;
    void setGroupField( const QString &groupField );

    bool displayGroupName() const;
    void setDisplayGroupName( bool displayGroupName );

    /**
     * Get the row for a given key value.
     */
    Q_INVOKABLE int findKey( const QVariant &key ) const;

    /**
     * Get rows for a given filter string used to match display values.
     */
    Q_INVOKABLE QList<int> findDisplayValueMatches( const QString &filter ) const;

    /**
     * Reloads the values from the layer, for example when the form showing them is opened again and
     * the filter expression reads data from other layers that may have changed since.
     */
    Q_INVOKABLE void reload();

    /**
     * Orders all the values alphabethically by their displayString.
     */
    bool orderByValue() const;

    /**
       * Orders all the values alphabethically by their displayString.
       */
    void setOrderByValue( bool orderByValue );

    /**
     * Orders all the values alphabethically by a field
     */
    bool orderByField() const;

    /**
     * Orders all the values alphabethically by a field
     */
    void setOrderByField( bool orderByField );

    /**
     * Orders all the values by another field.
     */
    QString orderByFieldName() const;

    /**
     * Orders all the values by another field.
     */
    void setOrderByFieldName( const QString &orderByFieldName );

    /**
       * Add a NULL value as the first entry.
       */
    bool addNull() const;

    /**
       * Add a NULL value as the first entry.
       */
    void setAddNull( bool addNull );

    /**
     * Returns TRUE if each non-NULL key value is only listed once.
     */
    bool uniqueValues() const;

    /**
     * Sets whether each non-NULL key value is only listed once.
     */
    void setUniqueValues( bool uniqueValues );

    /**
     * Expression to filter features with. Empty string if no filter is applied.
     */
    QString filterExpression() const;

    /**
     * Sets an expression to filter features with. Empty string if no filter is applied.
     */
    void setFilterExpression( const QString &filterExpression );

    /**
    * Returns the current search term used to filter items.
    */
    QString searchTerm() const;

    /**
     * Sets the search term for filtering and updates the filter.
     */
    void setSearchTerm( const QString &searchTerm );

    /**
     * The current form feature, used to evaluate expressions such as `current_value('attr1')`
     */
    QgsFeature currentFormFeature() const;

    /**
     * Sets the current form feature, used to evaluate expressions such as `current_value('attr1')`
     */
    void setCurrentFormFeature( const QgsFeature &feature );

    /**
     * Returns the application expression context scope generator used when filtering by expression
     */
    QfAppExpressionContextScopesGenerator *appExpressionContextScopesGenerator() const;

    /**
     * Sets the application expression context scope generator used when filtering by expression
     */
    void setAppExpressionContextScopesGenerator( QfAppExpressionContextScopesGenerator *generator );

  signals:
    void currentLayerChanged();
    void keyFieldChanged();
    void displayValueFieldChanged();
    void groupFieldChanged();
    void displayGroupNameChanged();
    void orderByValueChanged();
    void orderByFieldChanged();
    void orderByFieldNameChanged();
    void addNullChanged();
    void uniqueValuesChanged();
    void filterExpressionChanged();
    void searchTermChanged();
    void currentFormFeatureChanged();
    void appExpressionContextScopesGeneratorChanged();

  private slots:
    void onFeatureAdded();
    void onAttributeValueChanged( QgsFeatureId fid, int idx, const QVariant &value );
    void onFeatureDeleted();

    void gatherFeatureList();

    /**
       * Reloads a layer. This will normally be triggered
       * by \see reloadLayer and should not be called directly.
       */
    void processFeatureList();

  private:
    struct Entry
    {
        Entry( const QString &displayString, const QVariant &key, const QVariant &group, const QgsFeatureId &fid, const QString &orderByValue )
          : displayString( displayString )
          , key( key )
          , group( group )
          , fid( fid )
          , orderByValue( orderByValue )
          , fuzzyScore( 0 )
        {}

        Entry() = default;

        QString displayString;
        QVariant key;
        QVariant group;
        QgsFeatureId fid;
        QString orderByValue;
        double fuzzyScore = 0.0;
    };
    Entry entryFromRow( int row );

    /**
       * Triggers a reload of the values from the layer.
       * To avoid having the (expensive) reload operation happening for
       * every property change, it will only execute this after a very short delay.
       * This allows changing multiple properties at once and have a single reload
       * in the end.
       */
    void reloadLayer();

    void cleanupGatherer();

    QPointer<QgsVectorLayer> mCurrentLayer;

    QfFeatureExpressionValuesGatherer *mGatherer = nullptr;

    QList<Entry> mEntries;
    QString mKeyField;
    QString mDisplayValueField;
    QString mGroupField;
    bool mDisplayGroupName = false;
    bool mOrderByValue = false;
    bool mOrderByField = false;
    QString mOrderByFieldName;
    bool mAddNull = false;
    bool mUniqueValues = false;
    QString mFilterExpression;
    QString mSearchTerm;
    QgsFeature mCurrentFormFeature;
    QPointer<QfAppExpressionContextScopesGenerator> mAppExpressionContextScopesGenerator;

    QTimer mReloadTimer;

    friend class QfFeatureCheckListModel;
    friend class QfFeatureCheckListModelBase;
};

#endif // QFFEATURELISTMODEL_H
