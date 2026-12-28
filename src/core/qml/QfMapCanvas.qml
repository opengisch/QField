/***************************************************************************
                            QfMapCanvas.qml
                              -------------------
              begin                : 10.12.2014
              copyright            : (C) 2014 by Matthias Kuhn
              email                : matthias (at) opengis.ch
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/
import QtQuick
import QtQuick.Controls
import QtQml
import org.qgis
import org.qfield.core

/**
 * \ingroup qml_core
 */
Item {
  id: mapArea

  /// type:QgsQuickMapCanvasMap
  property alias mapCanvasWrapper: mapCanvasWrapper
  /// type:QgsQuickMapSettings
  property alias mapSettings: mapCanvasWrapper.mapSettings
  /// type:real
  property alias bottomMargin: mapCanvasWrapper.bottomMargin
  /// type:real
  property alias rightMargin: mapCanvasWrapper.rightMargin
  /// type:bool
  property alias isRendering: mapCanvasWrapper.isRendering
  /// type:bool
  property alias incrementalRendering: mapCanvasWrapper.incrementalRendering
  /// type:real
  property alias quality: mapCanvasWrapper.quality
  /// type:bool
  property alias smooth: mapCanvasWrapper.smooth
  /// type:bool
  property alias previewJobsEnabled: mapCanvasWrapper.previewJobsEnabled
  /// type:list<int>
  property alias previewJobsQuadrants: mapCanvasWrapper.previewJobsQuadrants
  /// type:bool
  property alias forceDeferredLayersRepaint: mapCanvasWrapper.forceDeferredLayersRepaint

  property bool interactive: true
  //! Treat mouse and touchpad input as touch screen input
  property bool mouseAsTouchScreen: false
  property bool hovered: false
  property bool freehandDigitizing: false
  property bool isMapRotationEnabled: false

  readonly property bool pinched: pinchHandler.active
  readonly property bool jumping: jumpDetails.enabled

  // for signals, type can be "stylus" for any device click or "touch"

  //! This signal is emitted independently of double tap / click
  signal clicked(var point, var type)

  //! This signal is emitted when a right mouse/stylus click occurs
  signal rightClicked(var point, var type)

  //! This signal is only emitted if there is no double tap/click coming after a short delay
  signal confirmedClicked(var point)

  signal longPressed(var point, var type)

  //! Emitted when a release happens after a long press
  signal longPressReleased(var type)

  //! Emitted when a zoom action is about to occur, allowing for pre-zoom adjustments
  signal aboutToWheelZoom

  //! This signal is emitted on a double tap
  signal doubleClicked(var point, var type)

  /**
   * Freezes the map canvas refreshes.
   *
   * In case of repeated geometry changes (animated resizes, pinch, pan...)
   * triggering refreshes all the time can cause severe performance impacts.
   *
   * If freeze is called, an internal counter is incremented and only when the
   * counter is 0, refreshes will happen.
   * It is therefore important to call freeze() and unfreeze() exactly the same
   * number of times.
   */
  function freeze(id) {
    const freezeIdx = mapCanvasWrapper.__freezecount.indexOf(id);
    if (freezeIdx == -1) {
      mapCanvasWrapper.__freezecount.push(id);
      mapCanvasWrapper.freeze = true;
    }
    if (id !== 'follow') {
      mapCanvasWrapper.stopRendering();
    }
  }

  function unfreeze(id) {
    const freezeIdx = mapCanvasWrapper.__freezecount.indexOf(id);
    if (freezeIdx != -1) {
      mapCanvasWrapper.__freezecount.splice(freezeIdx, 1);
    }
    mapCanvasWrapper.freeze = mapCanvasWrapper.__freezecount.length != 0;
  }

  function zoomIn(point) {
    mapCanvasWrapper.zoomByFactor(point, 0.67);
  }

  function zoomOut(point) {
    mapCanvasWrapper.zoomByFactor(point, 1.5);
  }

  function refresh(ignoreFreeze) {
    mapCanvasWrapper.refresh(ignoreFreeze === undefined ? false : ignoreFreeze);
  }

  function stopRendering() {
    mapCanvasWrapper.stopRendering();
  }

  /**
   * Internal helper to setup jump animation parameters
   */
  function _setupJump(scale, rotation, handleMargins, callback) {
    const currentCenter = mapCanvasWrapper.mapSettings.getCenter(true);
    const currentRotation = mapCanvasWrapper.mapSettings.rotation;
    jumpDetails.fromScale = mapCanvasWrapper.mapSettings.scale;
    jumpDetails.fromRotation = currentRotation;
    jumpDetails.fromX = currentCenter.x;
    jumpDetails.fromY = currentCenter.y;
    jumpDetails.toScale = !isNaN(scale) ? scale : -1;
    jumpDetails.completedCallback = callback;
    jumpDetails.toRotation = !isNaN(rotation) ? rotation : -1;
    jumpDetails.position = 0.0;
    jumpDetails.handleMargins = handleMargins;
    kineticHandler.stopAll();
    freeze('jumping');
    jumpDetails.enabled = true;
    jumpDetails.position = 1.0;
  }

  /**
   * Smoothly animates the map to a new center point
   */
  function jumpTo(point, scale = -1, rotation = -1, handleMargins = false, callback = null) {
    jumpDetails.positionSource = null;
    jumpDetails.toX = "x" in point ? point.x : 0;
    jumpDetails.toY = "y" in point ? point.y : 0;
    _setupJump(scale, rotation, handleMargins, callback);
  }

  /**
   * Jump and track a moving target
   */
  function jumpToPosition(positionSource, scale = -1, rotation = -1, handleMargins = false, callback = null) {
    jumpDetails.positionSource = positionSource;
    _setupJump(scale, rotation, handleMargins, callback);
  }

  Item {
    id: jumpDetails

    property bool enabled: false
    property double fromRotation: 0
    property double fromScale: 0
    property double fromX: 0
    property double fromY: 0
    property double toRotation: -1
    property double toScale: -1
    property double toX: 0
    property double toY: 0
    property var positionSource: null
    property double position: 0
    property bool handleMargins: false
    property var completedCallback: null

    onPositionChanged: {
      if (!enabled) {
        return;
      }
      const targetX = positionSource ? positionSource.projectedPosition.x : toX;
      const targetY = positionSource ? positionSource.projectedPosition.y : toY;
      const dx = targetX - fromX;
      const dy = targetY - fromY;
      const distance = Math.sqrt(dx * dx + dy * dy);
      if (distance === 0 && toRotation === -1 && toScale === -1) {
        enabled = false;
        positionSource = null;
        mapArea.unfreeze('jumping');
        return;
      }
      if (toRotation !== -1) {
        const progressRotation = fromRotation + (toRotation - fromRotation) * position;
        mapCanvasWrapper.mapSettings.rotation = progressRotation;
      }
      const progressX = fromX + dx * position;
      const progressY = fromY + dy * position;
      if (toScale !== -1) {
        const progressScale = fromScale + (toScale - fromScale) * position;
        mapCanvasWrapper.zoomScale(Qt.point(progressX, progressY), progressScale, jumpDetails.handleMargins);
      } else {
        mapCanvasWrapper.mapSettings.setCenter(Qt.point(progressX, progressY), jumpDetails.handleMargins);
      }
      if (position >= 1.0) {
        enabled = false;
        positionSource = null;
        mapArea.unfreeze('jumping');
        if (completedCallback && typeof completedCallback === 'function') {
          completedCallback();
          completedCallback = null;
        }
      }
    }

    Behavior on position {
      enabled: jumpDetails.enabled
      NumberAnimation {
        easing.type: Easing.InOutQuart
        duration: 500
      }
    }
  }

  QfKineticHandler {
    id: kineticHandler
    mapCanvas: mapArea
    mapCanvasWrapper: mapCanvasWrapper
  }

  MapCanvasMap {
    id: mapCanvasWrapper

    width: mapArea.width
    height: mapArea.height

    property list<string> __freezecount: []
    property int animationDuration: 50

    freeze: false

    Behavior on x {
      NumberAnimation {
        duration: mapCanvasWrapper.animationDuration
      }
    }
    Behavior on y {
      NumberAnimation {
        duration: mapCanvasWrapper.animationDuration
      }
    }
    Behavior on scale {
      NumberAnimation {
        duration: mapCanvasWrapper.animationDuration
      }
    }
    Behavior on rotation {
      NumberAnimation {
        duration: mapCanvasWrapper.animationDuration
      }
    }
  }

  // Without this, buttons over the map ignore the stylus
  PointHandler {
    acceptedDevices: PointerDevice.Stylus
    acceptedButtons: Qt.LeftButton | Qt.RightButton
  }

  TapHandler {
    id: stylusTapHandler
    enabled: interactive
    grabPermissions: PointerHandler.CanTakeOverFromHandlersOfDifferentType | PointerHandler.ApprovesTakeOverByAnything | PointerHandler.ApprovesCancellation
    acceptedDevices: !mouseAsTouchScreen ? PointerDevice.Stylus | PointerDevice.Mouse | PointerDevice.TouchPad : PointerDevice.Stylus
    acceptedButtons: Qt.LeftButton | Qt.RightButton

    property bool longPressActive: false

    onSingleTapped: (eventPoint, button) => {
      if (button === undefined) {
        button = eventPoint.event.button;
      }
      if (button === Qt.RightButton) {
        mapArea.rightClicked(point.position, "stylus");
      } else {
        mapArea.clicked(point.position, "stylus");
      }
    }

    onLongPressed: {
      mapArea.longPressed(point.position, "stylus");
      longPressActive = true;
    }

    onPressedChanged: {
      if (pressed) {
        kineticHandler.stopAll();
      }
      if (longPressActive)
        mapArea.longPressReleased("stylus");
      longPressActive = false;
    }
  }

  DragHandler {
    id: stylusDragHandler
    enabled: interactive && !freehandDigitizing
    target: null
    grabPermissions: PointerHandler.CanTakeOverFromHandlersOfDifferentType | PointerHandler.ApprovesTakeOverByHandlersOfDifferentType
    acceptedDevices: !mouseAsTouchScreen ? PointerDevice.Stylus | PointerDevice.Mouse | PointerDevice.TouchPad : PointerDevice.Stylus | PointerDevice.TouchPad
    acceptedButtons: Qt.NoButton | Qt.LeftButton
    dragThreshold: 5

    property var oldPos
    property real oldTranslationY: 0
    property real activeScale: 1.0

    property bool isZooming: false
    property bool isPanning: false
    property point zoomCenter

    onActiveChanged: {
      if (active) {
        kineticHandler.stopAll();
        if (mainTapHandler.doublePressed) {
          oldTranslationY = 0;
          activeScale = 1.0;
          zoomCenter = centroid.position;
          isZooming = true;
          kineticHandler.resetZoomSamples();
          kineticHandler.addZoomSample(1.0);
          freeze('zoom');
        } else {
          oldPos = centroid.position;
          isPanning = true;
          kineticHandler.resetPanSamples();
          kineticHandler.addPanSample(centroid.position.x, centroid.position.y);
          freeze('pan');
        }
      } else {
        if (isPanning) {
          kineticHandler.startPanInertia();
          unfreeze('pan');
        } else if (isZooming) {
          kineticHandler.startZoomInertia(centroid.position);
          unfreeze('zoom');
        }
        isZooming = false;
        isPanning = false;
      }
    }

    onCentroidChanged: {
      if (active) {
        if (isZooming) {
          activeScale += (1 - Math.pow(0.8, (translation.y - oldTranslationY) / 60));
          kineticHandler.addZoomSample(activeScale);
          mapCanvasWrapper.zoomByFactor(zoomCenter, Math.pow(0.8, (translation.y - oldTranslationY) / 60));
          oldTranslationY = translation.y;
        } else if (isPanning) {
          kineticHandler.addPanSample(centroid.position.x, centroid.position.y);
          mapCanvasWrapper.pan(centroid.position, oldPos);
          oldPos = centroid.position;
        }
      }
    }
  }

  Timer {
    id: timer
    interval: 350
    repeat: false

    property var tapPoint

    onTriggered: {
      mainTapHandler.doublePressed = false;
      confirmedClicked(tapPoint);
    }
  }

  TapHandler {
    id: mainTapHandler
    enabled: interactive && !hovered
    acceptedButtons: Qt.NoButton | Qt.LeftButton | Qt.RightButton
    grabPermissions: PointerHandler.CanTakeOverFromHandlersOfDifferentType | PointerHandler.ApprovesTakeOverByHandlersOfDifferentType
    acceptedDevices: !mouseAsTouchScreen ? PointerDevice.TouchScreen : PointerDevice.TouchScreen | PointerDevice.Mouse | PointerDevice.TouchPad

    property bool longPressActive: false
    property bool doublePressed: false

    onLongPressed: {
      mapArea.longPressed(Qt.point(point.position.x, point.position.y), "touch");
      longPressActive = true;
    }

    onPressedChanged: {
      if (pressed) {
        if (!pinchHandler.pinchReleasing) {
          kineticHandler.stopAll();
        }
        if (point.pressedButtons !== Qt.RightButton) {
          if (timer.running) {
            timer.stop();
            doublePressed = true;
          } else {
            doublePressed = false;
          }
        }
      }
    }

    onTapped: (eventPoint, button) => {
      if (button === Qt.RightButton) {
        mapArea.rightClicked(Qt.point(eventPoint.position.x, eventPoint.position.y), "touch");
      } else {
        if (!doublePressed) {
          timer.tapPoint = Qt.point(eventPoint.position.x, eventPoint.position.y);
          timer.restart();
        } else {
          mapArea.doubleClicked(point.position, "touch");
          doublePressed = false;
        }
      }
    }

    onCanceled: {
      timer.stop();
    }
  }

  DragHandler {
    id: mainDragHandler
    enabled: interactive && !hovered && !freehandDigitizing
    target: null
    acceptedButtons: Qt.NoButton | Qt.LeftButton
    grabPermissions: PointerHandler.CanTakeOverFromHandlersOfDifferentType | PointerHandler.ApprovesTakeOverByHandlersOfDifferentType
    acceptedDevices: !mouseAsTouchScreen ? PointerDevice.TouchScreen : PointerDevice.TouchScreen | PointerDevice.Mouse | PointerDevice.TouchPad
    dragThreshold: 5

    property var oldPos
    property real oldTranslationY: 0.0
    property real activeScale: 1.0

    property bool isZooming: false
    property bool isPanning: false
    property point zoomCenter

    onActiveChanged: {
      if (active) {
        if (!pinchHandler.pinchReleasing) {
          kineticHandler.stopAll();
        }
        if (mainTapHandler.doublePressed) {
          oldTranslationY = 0;
          activeScale = 1.0;
          zoomCenter = centroid.position;
          isZooming = true;
          kineticHandler.resetZoomSamples();
          kineticHandler.addZoomSample(1.0);
          freeze('zoom');
        } else {
          oldPos = centroid.position;
          isPanning = true;
          kineticHandler.resetPanSamples();
          kineticHandler.addPanSample(centroid.position.x, centroid.position.y);
          freeze('pan');
        }
      } else {
        if (isPanning) {
          kineticHandler.startPanInertia();
          unfreeze('pan');
        } else if (isZooming) {
          kineticHandler.startZoomInertia(centroid.position);
          unfreeze('zoom');
        }
        isZooming = false;
        isPanning = false;
      }
    }

    onCentroidChanged: {
      if (active) {
        if (isZooming) {
          activeScale += (1 - Math.pow(0.8, (translation.y - oldTranslationY) / 60));
          kineticHandler.addZoomSample(activeScale);
          mapCanvasWrapper.zoomByFactor(zoomCenter, Math.pow(0.8, (translation.y - oldTranslationY) / 60));
          oldTranslationY = translation.y;
        } else if (isPanning) {
          kineticHandler.addPanSample(centroid.position.x, centroid.position.y);
          mapCanvasWrapper.pan(centroid.position, oldPos);
          oldPos = centroid.position;
        }
      }
    }
  }

  DragHandler {
    id: secondaryDragHandler
    target: null
    enabled: interactive
    grabPermissions: PointerHandler.CanTakeOverFromItems | PointerHandler.CanTakeOverFromHandlersOfDifferentType | PointerHandler.ApprovesTakeOverByAnything
    acceptedDevices: PointerDevice.TouchPad | PointerDevice.Stylus | PointerDevice.Mouse
    acceptedButtons: Qt.RightButton
    dragThreshold: 10

    property real oldTranslationY
    property point zoomCenter

    onActiveChanged: {
      if (active) {
        oldTranslationY = 0;
        zoomCenter = centroid.position;
        freeze('zoom');
      } else {
        grabPermissions: PointerHandler.TakeOverForbidden;
        unfreeze('zoom');
      }
    }

    onTranslationChanged: {
      if (active) {
        mapCanvasWrapper.zoomByFactor(zoomCenter, Math.pow(0.8, (oldTranslationY - translation.y) / 60));
      }
      oldTranslationY = translation.y;
    }
  }

  DragHandler {
    target: null
    enabled: interactive
    acceptedDevices: PointerDevice.Stylus | PointerDevice.Mouse
    acceptedModifiers: Qt.NoModifier
    grabPermissions: PointerHandler.TakeOverForbidden
    acceptedButtons: Qt.MiddleButton

    property var oldPos

    onActiveChanged: {
      if (active) {
        freeze('pan');
        oldPos = centroid.position;
      } else {
        unfreeze('pan');
      }
    }

    onCentroidChanged: {
      if (active) {
        var oldPos1 = oldPos;
        oldPos = centroid.position;
        mapCanvasWrapper.pan(centroid.position, oldPos1);
      }
    }
  }

  DragHandler {
    target: null
    enabled: interactive && isMapRotationEnabled
    acceptedDevices: PointerDevice.Stylus | PointerDevice.Mouse
    acceptedModifiers: Qt.ShiftModifier
    grabPermissions: PointerHandler.TakeOverForbidden
    acceptedButtons: Qt.MiddleButton

    property real pressClickX: 0
    property real pressClickY: 0
    property real screenCenterX: 0
    property real screenCenterY: 0
    property real lastRotateAngle: 0

    onActiveChanged: {
      if (active) {
        freeze('rotate');
        pressClickX = centroid.position.x;
        pressClickY = centroid.position.y;
        screenCenterX = width / 2;
        screenCenterY = height / 2;
        lastRotateAngle = 0;
      } else {
        unfreeze('rotate');
      }
    }

    onTranslationChanged: {
      if (active) {
        if (lastRotateAngle != 0) {
          let newPositionX = pressClickX + translation.x;
          let newPositionY = pressClickY + translation.y;
          let angle = Math.atan2(newPositionY - screenCenterY, newPositionX - screenCenterX) - Math.atan2(pressClickY - screenCenterY, pressClickX - screenCenterX);
          if (angle != 0) {
            mapCanvasWrapper.rotate(angle * 180 / Math.PI - lastRotateAngle);
          }
          lastRotateAngle = angle * 180 / Math.PI;
        } else {
          let newPositionX = pressClickX + translation.x;
          let newPositionY = pressClickY + translation.y;
          let angle = Math.atan2(newPositionY - screenCenterY, newPositionX - screenCenterX) - Math.atan2(pressClickY - screenCenterY, pressClickX - screenCenterX);
          lastRotateAngle = angle * 180 / Math.PI;
        }
      }
    }
  }

  PinchHandler {
    id: pinchHandler
    enabled: interactive
    target: null
    acceptedButtons: Qt.NoButton | Qt.LeftButton
    grabPermissions: PointerHandler.CanTakeOverFromHandlersOfDifferentType | PointerHandler.ApprovesTakeOverByHandlersOfDifferentType
    acceptedDevices: PointerDevice.TouchScreen
    dragThreshold: 5

    property real rotationTreshold: 20.0

    property var oldPos
    property real oldScale: 1.0
    property real oldRotation: 0.0

    property bool rotationActive: false
    property bool rotationTresholdReached: false
    property bool pinchReleasing: false

    onActiveChanged: {
      if (active) {
        kineticHandler.stopAll();
        freeze('pinch');
        oldScale = 1.0;
        oldRotation = 0.0;
        rotationTresholdReached = false;
        oldPos = centroid.position;
        kineticHandler.resetPanSamples();
        kineticHandler.resetZoomSamples();
        kineticHandler.addPanSample(centroid.position.x, centroid.position.y);
        kineticHandler.addZoomSample(1.0);
      } else {
        pinchReleasing = true;
        kineticHandler.startPanInertia();
        kineticHandler.startZoomInertia(centroid.position);
        unfreeze('pinch');
        Qt.callLater(function () {
          pinchReleasing = false;
        });
      }
    }

    onCentroidChanged: {
      var oldPos1 = oldPos;
      oldPos = centroid.position;
      if (active) {
        kineticHandler.addPanSample(centroid.position.x, centroid.position.y);
        mapCanvasWrapper.pan(centroid.position, oldPos1);
      }
    }

    onRotationChanged: {
      if (active && isMapRotationEnabled) {
        if (rotationTresholdReached) {
          mapCanvasWrapper.rotate(rotation - oldRotation);
          oldRotation = rotation;
        } else if (Math.abs(rotation - oldRotation) > pinchHandler.rotationTreshold) {
          oldRotation = rotation;
          rotationTresholdReached = true;
        }
      }
    }

    onActiveScaleChanged: {
      if (active) {
        kineticHandler.addZoomSample(pinchHandler.activeScale);
        mapCanvasWrapper.zoomByFactor(pinchHandler.centroid.position, oldScale / pinchHandler.activeScale);
        mapCanvasWrapper.pan(pinchHandler.centroid.position, oldPos);
        oldScale = pinchHandler.activeScale;
      }
    }
  }

  WheelHandler {
    enabled: interactive
    target: null
    acceptedDevices: PointerDevice.AllDevices
    grabPermissions: PointerHandler.CanTakeOverFromHandlersOfDifferentType | PointerHandler.ApprovesTakeOverByItems

    onWheel: event => {
      aboutToWheelZoom();
      if (event.angleDelta.y > 0) {
        zoomIn(point.position);
      } else {
        zoomOut(point.position);
      }
    }
  }
}
