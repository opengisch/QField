/***************************************************************************
  qffeaturechecklistmodel.h - QfFeatureCheckListModel

 ---------------------
 begin                : August 2019
 copyright            : (C) 2019 by David Signer
 email                : david (at) opengis.ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QFFEATURECHECKLISTMODEL_H
#define QFFEATURECHECKLISTMODEL_H

#include "qffeaturelistmodel.h"

#include <QSortFilterProxyModel>
#include <qgsvectorlayer.h>

/**
 * \ingroup gui
 */
class QfFeatureCheckListModelBase : public QfFeatureListModel
{
    Q_OBJECT

  public:
    explicit QfFeatureCheckListModelBase( QObject *parent = nullptr );

    enum FeatureListRoles
    {
      CheckedRole = Qt::UserRole + 100 // do not overlap with the roles of the base model
    };

    virtual QVariant data( const QModelIndex &index, int role ) const override;
    virtual bool setData( const QModelIndex &index, const QVariant &value, int role ) override;

    QHash<int, QByteArray> roleNames() const override;

    /**
       * the attribute value. A QVariantList or an hstore formatted string, depending on the field type.
       */
    QVariant attributeValue() const;

    /**
       * the attribute value. A QVariantList or an hstore formatted string, depending on the field type.
       */
    void setAttributeValue( const QVariant &attributeValue );

    /**
       * the current attribute field
       */
    QgsField attributeField() const;

    /**
       * the current attribute field
       */
    void setAttributeField( const QgsField &field );

    /**
     * Whether multiple selected items are allowed
     */
    bool allowMulti() const;

    /**
     * Sets whether multiple selected items are allowed
     */
    void setAllowMulti( bool allowMulti );

    /**
      * Sets all element to either checked or unchecked state, depending on \a toggleChecked
      */
    Q_INVOKABLE void toggleCheckAll( bool toggleChecked = true );

  signals:
    void attributeValueChanged();
    void attributeFieldChanged();
    void allowMultiChanged();
    void listUpdated();

  private:
    void setChecked( const QModelIndex &idx );
    void setUnchecked( const QModelIndex &idx );
    QMetaType::Type fkType() const;

    QgsField mAttributeField;
    QStringList mCheckedEntries;
    bool mAllowMulti = false;
};

/**
 * A proxy model for filtering and sorting feature checklist items.
 *
 * This model enhances a source model (typically a QfFeatureCheckListModel) by allowing:
 * - Text-based filtering using a search term.
 * - Optional sorting that prioritizes checked items.
 * - Fuzzy and prefix-based matching for search refinement.
 *
 * Used in UI contexts where users interact with large lists of features and need
 * to quickly find and sort items by name or selection state.
 *
 * \ingroup core
 */
class QfFeatureCheckListModel : public QSortFilterProxyModel
{
    Q_OBJECT

    //! The vector layer to list
    Q_PROPERTY( QgsVectorLayer *currentLayer READ currentLayer WRITE setCurrentLayer NOTIFY currentLayerChanged )

    //! The primary key field
    Q_PROPERTY( QString keyField READ keyField WRITE setKeyField NOTIFY keyFieldChanged )

    //! The display value field
    Q_PROPERTY( QString displayValueField READ displayValueField WRITE setDisplayValueField NOTIFY displayValueFieldChanged )

    //! The grouping key field
    Q_PROPERTY( QString groupField READ groupField WRITE setGroupField NOTIFY groupFieldChanged )

    //! Set to TRUE if the group name will be displayed in the list
    Q_PROPERTY( bool displayGroupName READ displayGroupName WRITE setDisplayGroupName NOTIFY displayGroupNameChanged )

    //! Set to TRUE if features should be ordered by value
    Q_PROPERTY( bool orderByValue READ orderByValue WRITE setOrderByValue NOTIFY orderByValueChanged )

    //! Set to TRUE if features should be ordered by a field
    Q_PROPERTY( bool orderByField READ orderByField WRITE setOrderByField NOTIFY orderByFieldChanged )

    //! Field to sort features over
    Q_PROPERTY( QString orderByFieldName READ orderByFieldName WRITE setOrderByFieldName NOTIFY orderByFieldNameChanged )

    //! Set to TRUE if null values are allowed in the list
    Q_PROPERTY( bool addNull READ addNull WRITE setAddNull NOTIFY addNullChanged )

    //! Set to TRUE if each non-NULL key value should only be listed once
    Q_PROPERTY( bool uniqueValues READ uniqueValues WRITE setUniqueValues NOTIFY uniqueValuesChanged )

    //! Expression to filter features with. Empty string if no filter is applied.
    Q_PROPERTY( QString filterExpression READ filterExpression WRITE setFilterExpression NOTIFY filterExpressionChanged )

    //! The current form feature, used to evaluate expressions such as `current_value('attr1')`
    Q_PROPERTY( QgsFeature currentFormFeature READ currentFormFeature WRITE setCurrentFormFeature NOTIFY currentFormFeatureChanged )

    //! The application expression context scope generator used when filtering by expression
    Q_PROPERTY( QfAppExpressionContextScopesGenerator *appExpressionContextScopesGenerator READ appExpressionContextScopesGenerator WRITE setAppExpressionContextScopesGenerator NOTIFY appExpressionContextScopesGeneratorChanged )

    //! The attribute value to generate checklist
    Q_PROPERTY( QVariant attributeValue READ attributeValue WRITE setAttributeValue NOTIFY attributeValueChanged )

    //! The attribute field to have information about type (JSON/HSTORE) etc.
    Q_PROPERTY( QgsField attributeField READ attributeField WRITE setAttributeField NOTIFY attributeFieldChanged )

    //! The attribute field to have information about type (JSON/HSTORE) etc.
    Q_PROPERTY( bool allowMulti READ allowMulti WRITE setAllowMulti NOTIFY allowMultiChanged )

    //! The current search term used to filter items.
    Q_PROPERTY( QString searchTerm READ searchTerm WRITE setSearchTerm NOTIFY searchTermChanged )

    //! The sorting method.
    Q_PROPERTY( bool sortCheckedFirst READ sortCheckedFirst WRITE setSortCheckedFirst NOTIFY sortCheckedFirstChanged )

  public:
    explicit QfFeatureCheckListModel( QObject *parent = nullptr );

    Q_INVOKABLE QVariant dataFromRowIndex( int row, int role ) { return data( index( row, 0, QModelIndex() ), role ); }

    /**
    * Returns the first feature matching the key  \a value.
    */
    Q_INVOKABLE QgsFeature getFeatureFromKeyValue( const QVariant &value ) const;

    /**
    * Returns the first feature matching the feature  \a id.
    */
    Q_INVOKABLE QgsFeature getFeatureById( QgsFeatureId id ) const;

    /**
    * Get the row for a given key value.
    */
    Q_INVOKABLE int findKey( const QVariant &key ) const;

    /**
    * Get rows for a given filter string used to match display values.
    */
    Q_INVOKABLE QList<int> findDisplayValueMatches( const QString &filter ) const;

    /**
     * \copydoc QfFeatureListModel::reload
     */
    Q_INVOKABLE void reload();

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
    * Orders all the values alphabethically by their displayString.
    */
    bool orderByValue() const;

    /**
     * Orders all the values alphabethically by their displayString.
     */
    void setOrderByValue( bool orderByValue );

    /**
     * Orders all the values by a field.
     */
    bool orderByField() const;

    /**
     * Orders all the values by a field.
     */
    void setOrderByField( bool orderByField );

    /**
     * Orders all the values by a field.
     */
    QString orderByFieldName() const;

    /**
     * Orders all the values by a field.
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

    /**
     * the attribute value. A QVariantList or an hstore formatted string, depending on the field type.
     */
    QVariant attributeValue() const;

    /**
     * the attribute value. A QVariantList or an hstore formatted string, depending on the field type.
     */
    void setAttributeValue( const QVariant &attributeValue );

    /**
     * the current attribute field
     */
    QgsField attributeField() const;

    /**
     * the current attribute field
     */
    void setAttributeField( const QgsField &field );

    /**
    * Whether multiple selected items are allowed
    */
    bool allowMulti() const;

    /**
    * Sets whether multiple selected items are allowed
    */
    void setAllowMulti( bool allowMulti );

    /**
    * Sets all element to either checked or unchecked state, depending on \a toggleChecked
    */
    Q_INVOKABLE void toggleCheckAll( bool toggleChecked = true );

    /**
    * Returns the current search term used to filter items.
    */
    QString searchTerm() const;

    /**
     * Sets the search term for filtering and updates the filter.
     */
    void setSearchTerm( const QString &searchTerm );

    /**
     * Returns whether checked items are sorted to the top.
     */
    bool sortCheckedFirst() const;

    /**
     * Enables or disables sorting checked items first.
     */
    void setSortCheckedFirst( bool enabled );

    Q_INVOKABLE int rowCount( const QModelIndex &parent = QModelIndex() ) const override;

  protected:
    bool filterAcceptsRow( int sourceRow, const QModelIndex &sourceParent ) const override;
    bool lessThan( const QModelIndex &left, const QModelIndex &right ) const override;

  signals:
    // QfFeatureListModel signals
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

    // QfFeatureCheckListModel signals
    void attributeValueChanged();
    void attributeFieldChanged();
    void allowMultiChanged();
    void listUpdated();

    // Proxy-specific signals
    void sortCheckedFirstChanged();

  private:
    QfFeatureCheckListModelBase *mSourceModel = nullptr;
    bool mSortCheckedFirst = false;
};
#endif // QFFEATURECHECKLISTMODEL_H
