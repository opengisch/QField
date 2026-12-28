/***************************************************************************
  qfsnappingresult.h - QfSnappingResult

 ---------------------
 begin                : 8.10.2016
 copyright            : (C) 2016 by Matthias Kuhn
 email                : matthias@opengis.ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/
#ifndef QFSNAPPINGRESULT_H
#define QFSNAPPINGRESULT_H

#include <qgspoint.h>
#include <qgspointlocator.h>
#include <qgsvectorlayer.h>

/**
 * \ingroup core
 */
class QfSnappingResult
{
    Q_GADGET
    Q_PROPERTY( QgsPoint point READ point WRITE setPoint )
    Q_PROPERTY( bool isValid READ isValid )

  public:
    /**
     * The type of a snap result or the filter type for a snap request.
     * \note Must be kept in sync with QgsPointLocator::Type
     */
    enum Type
    {
      Invalid = 0,                                            //!< Invalid
      Vertex = 1 << 0,                                        //!< Snapped to a vertex. Can be a vertex of the geometry or an intersection.
      Edge = 1 << 1,                                          //!< Snapped to an edge
      Area = 1 << 2,                                          //!< Snapped to an area
      Centroid = 1 << 3,                                      //!< Snapped to a centroid
      MiddleOfSegment = 1 << 4,                               //!< Snapped to the middle of a segment
      LineEndpoint = 1 << 5,                                  //!< Start or end points of lines only
      All = Vertex | Edge | Area | Centroid | MiddleOfSegment //!< Combination of all types. Note LineEndpoint is not included as endpoints made redundant by the presence of the Vertex flag.
    };

    Q_DECLARE_FLAGS( Types, Type )

    //! construct invalid match
    QfSnappingResult();

    QfSnappingResult( Type t, QgsVectorLayer *vl, QgsFeatureId fid, double dist, const QgsPoint &pt, int vertexIndex = 0, const QgsPoint *edgePoints = nullptr );

    bool operator==( const QfSnappingResult &other ) const;
    bool operator!=( const QfSnappingResult &other ) const { return !operator==( other ); }

    explicit QfSnappingResult( const QgsPointLocator::Match &match );

    Type type() const;

    bool isValid() const;
    bool hasVertex() const;
    bool hasEdge() const;
    bool hasArea() const;

    //! for vertex / edge match
    //! units depending on what class returns it (geom.cache: layer units, map canvas snapper: dest crs units)
    double distance() const;

    //! for vertex / edge match
    //! coords depending on what class returns it (geom.cache: layer coords, map canvas snapper: dest coords)
    QgsPoint point() const;

    //! to set the point individually (e.g. after emmiting Z)
    void setPoint( const QgsPoint point );

    //! for vertex / edge match (first vertex of the edge)
    int vertexIndex() const;

    /**
     * The vector layer where the snap occurred.
     * Will be null if the snap happened on an intersection.
     */
    QgsVectorLayer *layer() const;

    /**
     * The id of the feature to which the snapped geometry belongs.
     */
    QgsFeatureId featureId() const;

    //! Only for a valid edge match - obtain endpoints of the edge
    void edgePoints( QgsPoint &pt1, QgsPoint &pt2 ) const;

  private:
    Type mType;
    double mDist;
    QgsPoint mPoint;
    QPointer<QgsVectorLayer> mLayer;
    QgsFeatureId mFid;
    int mVertexIndex; // e.g. vertex index
    QgsPoint mEdgePoints[2];
};

#endif // QFSNAPPINGRESULT_H
