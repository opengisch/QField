

# File QfNavigationBar.qml

[**File List**](files.md) **>** [**gui**](dir_99d0482cf009f9d97a0877749b817f19.md) **>** [**qml**](dir_fe94622d8d68495e133d6eeeba479fc2.md) **>** [**QfNavigationBar.qml**](QfNavigationBar_8qml.md)

[Go to the documentation of this file](QfNavigationBar_8qml.md)


```C++
/***************************************************************************
                            QfNavigationBar.qml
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
import org.qgis
import org.qfield.core
import org.qfield.gui

Rectangle {
  id: toolBar
  property string title: qsTr('Features')

  property bool multiSelection
  property bool allowDelete
  property bool isVertical: false

  property QfMultiFeatureListModel model
  property QfFeatureListModelSelection selection
  property QfFeatureListExtentController extentController

  property double topMargin: 0.0
  property double leftMargin: 0.0
  property double rightMargin: 0.0

  signal backClicked
  signal statusIndicatorClicked
  signal statusIndicatorDragged(var deltaX, var deltaY)
  signal statusIndicatorDragAcquired
  signal statusIndicatorDragReleased
  signal editAttributesButtonClicked
  signal editGeometryButtonClicked
  signal save
  signal cancel

  signal destinationClicked
  signal moveClicked
  signal duplicateClicked
  signal rotateClicked
  signal transferClicked
  signal deleteClicked

  signal toggleMultiSelection
  signal multiSelectAllClicked
  signal multiEditClicked
  signal multiMergeClicked
  signal multiMoveClicked
  signal multiDuplicateClicked
  signal multiDeleteClicked
  signal multiProcessingClicked

  signal processingRunClicked
  signal processingFeatureClicked

  anchors.top: parent.top
  anchors.topMargin: 5
  anchors.left: parent.left
  anchors.right: parent.right
  height: toolBar.topMargin + QfTheme.toolButtonSize + 10
  color: QfTheme.mainBackgroundColor
  clip: true

  states: [
    State {
      name: "Navigation"
    },
    State {
      name: "Indication"
    },
    State {
      name: "Edit"
    }
  ]

  state: "Indication"

  Rectangle {
    width: parent.width * 0.3
    height: 5
    radius: 10

    anchors.horizontalCenter: parent.horizontalCenter
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 1

    color: QfTheme.controlBorderColor
  }

  Item {
    anchors {
      fill: parent
      topMargin: toolBar.topMargin + 5
    }
    clip: true

    Text {
      // Insure that the text is always visually centered by using the same left and right margin
      property double balancedMargin: Math.max((saveButton.visible ? saveButton.width : 0) + (previousButton.visible ? previousButton.width : 0) + (nextButton.visible ? nextButton.width : 0) + (multiClearButton.visible ? multiClearButton.width : 0), (cancelButton.visible ? cancelButton.width : 0) + (editButton.visible ? editButton.width : 0) + (editGeomButton.visible ? editGeomButton.width : 0) + (multiEditButton.visible ? multiEditButton.width : 0) + (menuButton.visible ? menuButton.width : 0))
      font: QfTheme.strongFont
      color: QfTheme.mainTextColor
      anchors.left: parent.left
      anchors.right: parent.right
      anchors.top: parent.top
      anchors.leftMargin: 0 + balancedMargin + toolBar.leftMargin
      anchors.rightMargin: 0 + balancedMargin + toolBar.rightMargin
      height: QfTheme.toolButtonSize

      text: {
        if (model && selection && selection.focusedItem > -1 && (toolBar.state === 'Navigation' || toolBar.state === 'Edit')) {
          var featurePosition = model.count > 1 ? ((selection.focusedItem + 1) + '/' + model.count + ': ') : '';
          return featurePosition + QfFeatureUtils.displayName(selection.focusedLayer, selection.focusedFeature);
        } else {
          return toolBar.title;
        }
      }

      horizontalAlignment: Text.AlignHCenter
      verticalAlignment: Text.AlignVCenter
      fontSizeMode: Text.Fit
      wrapMode: Text.Wrap
      elide: Text.ElideRight

      DragHandler {
        enabled: true
        target: null
        acceptedButtons: Qt.LeftButton
        grabPermissions: PointerHandler.CanTakeOverFromAnything
        dragThreshold: 5

        property var oldPos

        onActiveChanged: {
          if (active) {
            toolBar.statusIndicatorDragAcquired();
            oldPos = centroid.scenePosition;
          } else {
            toolBar.statusIndicatorDragReleased();
          }
        }

        onCentroidChanged: {
          if (active) {
            var dx = centroid.scenePosition.x - oldPos.x;
            var dy = centroid.scenePosition.y - oldPos.y;
            if (dx !== 0 || dy !== 0) {
              toolBar.statusIndicatorDragged(centroid.scenePosition.x - oldPos.x, centroid.scenePosition.y - oldPos.y);
              oldPos = centroid.scenePosition;
            }
          }
        }
      }

      MouseArea {
        anchors.fill: parent

        onClicked: {
          toolBar.statusIndicatorClicked();
        }
      }
    }
  }

  QfToolButton {
    id: nextButton

    anchors.left: previousButton.right
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 5

    visible: toolBar.state === "Navigation"
    width: visible ? QfTheme.toolButtonSize : 0
    height: QfTheme.toolButtonSize
    clip: true

    iconSource: QfTheme.getThemeVectorIcon("ic_chevron_right_white_24dp")
    iconColor: QfTheme.mainTextColor

    enabled: toolBar.state === "Navigation"

    onClicked: {
      if (toolBar.model && (selection.focusedItem + 1) < toolBar.model.count) {
        selection.focusedItem = selection.focusedItem + 1;
      } else {
        selection.focusedItem = -1;
        backClicked();
      }
    }

    Behavior on width {
      PropertyAnimation {
        easing.type: Easing.OutQuart
      }
    }
  }

  QfToolButton {
    id: previousButton

    anchors.left: parent.left
    anchors.leftMargin: toolBar.leftMargin
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 5

    visible: enabled
    width: visible ? QfTheme.toolButtonSize : 0
    height: QfTheme.toolButtonSize
    clip: true

    iconSource: toolBar.state === "Navigation" ? QfTheme.getThemeVectorIcon("ic_chevron_left_white_24dp") : QfTheme.getThemeVectorIcon("ic_arrow_left_white_24dp")
    iconColor: QfTheme.mainTextColor

    enabled: toolBar.state !== "Edit" && !toolBar.multiSelection

    onClicked: {
      if (toolBar.model && (selection.focusedItem > 0)) {
        selection.focusedItem = selection.focusedItem - 1;
      } else {
        selection.focusedItem = -1;
        backClicked();
      }
    }

    Behavior on width {
      PropertyAnimation {
        easing.type: Easing.OutQuart
      }
    }
  }

  QfToolButton {
    id: saveButton

    anchors.left: parent.left
    anchors.leftMargin: toolBar.leftMargin
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 5

    visible: toolBar.state === "Edit" || toolBar.state === "ProcessingLaunch"
    width: visible ? QfTheme.toolButtonSize : 0
    height: QfTheme.toolButtonSize
    clip: true

    iconSource: QfTheme.getThemeVectorIcon("ic_check_white_24dp")
    iconColor: !featureForm.model.constraintsHardValid ? QfTheme.mainOverlayColor : QfTheme.mainTextColor
    bgcolor: !featureForm.model.constraintsHardValid ? QfTheme.errorColor : !featureForm.model.constraintsSoftValid ? QfTheme.warningColor : featureForm.model.hasConstraints ? QfTheme.goodColor : "transparent"
    borderColor: QfTheme.mainBackgroundColor
    roundborder: true
    round: true

    onClicked: {
      if (toolBar.state === "ProcessingLaunch") {
        processingRunClicked();
      } else {
        if (featureForm.model.constraintsHardValid) {
          toolBar.save();
        } else {
          displayToast("Hard constraints not satisfied", 'error');
        }
      }
    }
    Behavior on width {
      PropertyAnimation {
        easing.type: Easing.OutQuart
      }
    }
  }

  QfToolButton {
    id: cancelButton

    anchors.right: parent.right
    anchors.rightMargin: toolBar.rightMargin
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 5

    visible: !qfieldSettings.autoSave && toolBar.state === "Edit"
    width: visible ? QfTheme.toolButtonSize : 0
    height: QfTheme.toolButtonSize
    clip: true

    iconSource: QfTheme.getThemeVectorIcon("ic_clear_white_24dp")
    iconColor: QfTheme.mainTextColor

    onClicked: {
      toolBar.cancel();
    }

    Behavior on width {
      PropertyAnimation {
        easing.type: Easing.OutQuart
      }
    }
  }

  QfToolButton {
    id: editGeomButton

    property bool supportsGeometryEditing: false
    property bool readOnly: false

    visible: stateMachine.state === "digitize" && toolBar.state === "Navigation" && supportsGeometryEditing && !featureForm.model.featureModel.geometryEditingLocked && (projectInfo.editRights || editButton.isCreatedCloudFeature)

    anchors.right: editButton.left
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 5

    iconSource: QfTheme.getThemeVectorIcon("ic_edit_geometry_white_24dp")
    iconColor: QfTheme.mainTextColor

    width: visible ? QfTheme.toolButtonSize : 0
    height: QfTheme.toolButtonSize
    clip: true

    onClicked: {
      extentController.zoomToSelected(true);
      toolBar.editGeometryButtonClicked();
    }

    Behavior on width {
      PropertyAnimation {
        easing.type: Easing.OutQuart
      }
    }

    Connections {
      target: selection

      function onFocusedItemChanged() {
        editGeomButton.readOnly = selection.focusedLayer && selection.focusedLayer.readOnly;
      }
    }
  }

  QfToolButton {
    id: editButton

    property bool supportsEditing: false

    property bool isCreatedCloudFeature: false
    property bool isMarkupItem: false

    property bool isEditable: projectInfo.editRights || isMarkupItem
    property bool isInsertable: projectInfo.insertRights || isMarkupItem

    anchors.right: menuButton.left
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 5

    visible: toolBar.state === "Navigation" && supportsEditing && (isEditable || isCreatedCloudFeature) && !featureForm.model.featureModel.attributeEditingLocked
    width: visible ? QfTheme.toolButtonSize : 0
    height: QfTheme.toolButtonSize
    clip: true

    iconSource: QfTheme.getThemeVectorIcon("ic_edit_attributes_white_24dp")
    iconColor: QfTheme.mainTextColor

    onClicked: {
      toolBar.editAttributesButtonClicked();
    }

    Behavior on width {
      PropertyAnimation {
        easing.type: Easing.OutQuart
      }
    }

    Connections {
      target: selection

      function onFocusedItemChanged() {
        editButton.supportsEditing = selection.focusedLayer && selection.focusedLayer.supportsEditing;
        editButton.isMarkupItem = selection.focusedLayer && selection.focusedLayer.customProperty('QField/is_markup_collection') === true;
        editGeomButton.supportsGeometryEditing = !editButton.isMarkupItem && selection.focusedLayer && selection.focusedLayer.supportsEditing && !selection.focusedGeometry.isNull && (selection.focusedLayer.geometryType() !== Qgis.GeometryType.Point || WkbTypes.isMultiType(selection.focusedLayer.wkbType()));
      }
      function onFocusedFeatureChanged() {
        if (QfCloudUtils.getProjectId(qgisProject.fileName) !== '') {
          editButton.isCreatedCloudFeature = cloudProjectsModel.layerObserver.deltaFileWrapper.isCreatedFeature(selection.focusedLayer, selection.focusedFeature);
        } else {
          editButton.isCreatedCloudFeature = false;
        }
      }
    }
  }

  QfToolButton {
    id: menuButton

    anchors.right: parent.right
    anchors.rightMargin: toolBar.rightMargin
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 5

    visible: toolBar.state !== "Edit" && toolBar.state !== "Processing" && toolBar.state !== "ProcessingLaunch"
    width: visible ? QfTheme.toolButtonSize : 0
    height: QfTheme.toolButtonSize
    clip: true

    iconSource: QfTheme.getThemeVectorIcon("ic_dot_menu_black_24dp")
    iconColor: QfTheme.mainTextColor

    onClicked: {
      if (toolBar.state === "Indication") {
        featureListMenu.popup(menuButton.x + menuButton.width - featureListMenu.width, menuButton.y);
      } else if (toolBar.state === "Navigation") {
        featureMenu.popup(menuButton.x + menuButton.width - featureMenu.width, menuButton.y);
      }
    }

    Behavior on width {
      PropertyAnimation {
        easing.type: Easing.OutQuart
      }
    }
  }

  QfToolButton {
    id: multiClearButton

    anchors.left: saveButton.right
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 5

    visible: toolBar.multiSelection && toolBar.model && (toolBar.state === "Processing" || toolBar.state === "ProcessingLaunch" || toolBar.state === "Indication")
    width: visible ? QfTheme.toolButtonSize : 0
    height: QfTheme.toolButtonSize
    clip: true

    iconSource: QfTheme.getThemeVectorIcon("ic_clear_white_24dp")
    iconColor: QfTheme.mainTextColor

    enabled: (toolBar.multiSelection && toolBar.model)

    onClicked: toggleMultiSelection()

    Behavior on width {
      PropertyAnimation {
        easing.type: Easing.OutQuart
      }
    }
  }

  Text {
    id: multiSelectCount

    anchors.left: multiClearButton.right
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 5

    width: (toolBar.state === "Indication" && toolBar.multiSelection && toolBar.model ? QfTheme.toolButtonSize : 0)
    visible: width > 0
    height: QfTheme.toolButtonSize
    verticalAlignment: Text.AlignVCenter
    font: QfTheme.strongFont
    color: QfTheme.mainTextColor

    text: model.selectedFeatures.length < 100 ? model.selectedFeatures.length : '99+'

    enabled: multiClearButton.enabled
  }

  QfToolButton {
    id: multiEditButton

    anchors.right: menuButton.left
    anchors.top: parent.top
    anchors.topMargin: toolBar.topMargin + 5

    visible: editButton.isEditable && toolBar.state === "Indication" && toolBar.model && toolBar.model.canEditAttributesSelection && toolBar.model.selectedCount > 1
    width: visible ? QfTheme.toolButtonSize : 0
    height: QfTheme.toolButtonSize
    clip: true

    iconSource: QfTheme.getThemeVectorIcon("ic_edit_attributes_white_24dp")
    iconColor: QfTheme.mainTextColor

    enabled: editButton.isEditable && toolBar.model && toolBar.model.canEditAttributesSelection && toolBar.model.selectedCount > 1

    onClicked: {
      multiEditClicked();
    }

    Behavior on width {
      PropertyAnimation {
        easing.type: Easing.OutQuart
      }
    }
  }

  QfMenu {
    id: featureListMenu
    objectName: "featureListMenu"
    title: qsTr("Feature List Menu")

    topMargin: mainWindow.sceneTopMargin
    bottomMargin: mainWindow.sceneBottomMargin

    MenuItem {
      text: qsTr('Toggle feature selection')

      checkable: true
      checked: toolBar.multiSelection

      font: QfTheme.defaultFont
      height: 48
      leftPadding: QfTheme.menuItemCheckLeftPadding

      onTriggered: {
        toggleMultiSelection();
      }
    }

    MenuItem {
      text: qsTr('Select all features')
      enabled: toolBar.multiSelection && toolBar.model

      font: QfTheme.defaultFont
      height: 48
      leftPadding: QfTheme.menuItemIconlessLeftPadding

      onTriggered: multiSelectAllClicked()
    }

    MenuSeparator {
      width: parent.width
    }

    MenuItem {
      text: qsTr('Print atlas feature(s) to PDF')
      icon.source: QfTheme.getThemeVectorIcon("ic_print_black_24dp")
      enabled: toolBar.model && toolBar.model.selectedCount > 0 && QfLayerUtils.isAtlasCoverageLayer(toolBar.model.selectedLayer)
      visible: !editButton.isMarkupItem

      font: QfTheme.defaultFont
      height: !editButton.isMarkupItem ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: {
        featureListMenu.close();
        showAtlasMenu();
      }
    }

    MenuSeparator {
      enabled: !editButton.isMarkupItem && (mergeSelectedFeaturesBtn.visible || moveSelectedFeaturesBtn.visible || duplicateSelectedFeaturesBtn.visible || deleteSelectedFeaturesBtn.visible)
      visible: enabled
      width: parent.width
      height: enabled ? undefined : 0
    }

    MenuItem {
      id: mergeSelectedFeaturesBtn
      text: qsTr('Merge selected features')
      visible: !editButton.isMarkupItem
      height: !editButton.isMarkupItem ? 48 : 0
      icon.source: QfTheme.getThemeVectorIcon("ic_merge_features_white_24dp")
      enabled: editButton.isEditable && toolBar.model && toolBar.model.canMergeSelection && toolBar.model.selectedCount > 1

      font: QfTheme.defaultFont
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: multiMergeClicked()
    }

    MenuItem {
      id: moveSelectedFeaturesBtn
      text: qsTr('Move selected feature(s)')
      height: 48
      icon.source: QfTheme.getThemeVectorIcon("ic_move_white_24dp")
      enabled: editButton.isEditable && toolBar.model && toolBar.model.canMoveSelection

      font: QfTheme.defaultFont
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: multiMoveClicked()
    }

    MenuItem {
      id: duplicateSelectedFeaturesBtn
      text: qsTr('Duplicate selected feature(s)')
      height: 48
      icon.source: QfTheme.getThemeVectorIcon("ic_duplicate_black_24dp")
      enabled: editButton.isInsertable && toolBar.model && toolBar.model.canDuplicateSelection

      font: QfTheme.defaultFont
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: multiDuplicateClicked()
    }

    MenuItem {
      id: deleteSelectedFeaturesBtn
      text: qsTr('Delete selected feature(s)')
      icon.source: QfTheme.getThemeVectorIcon("ic_delete_forever_white_24dp")
      enabled: editButton.isEditable && toolBar.model && toolBar.model.canDeleteSelection
      visible: enabled
      height: enabled ? 48 : 0

      font: QfTheme.defaultFont
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: multiDeleteClicked()
    }

    MenuSeparator {
      width: parent.width
      enabled: !editButton.isMarkupItem
      visible: enabled
      height: enabled ? undefined : 0
    }

    MenuItem {
      id: processingSelectedFeaturesBtn
      text: qsTr('Process selected feature(s)')
      visible: !editButton.isMarkupItem
      height: !editButton.isMarkupItem ? 48 : 0
      icon.source: QfTheme.getThemeVectorIcon("ic_processing_black_24dp")
      enabled: editButton.isEditable && toolBar.model && toolBar.model.canProcessSelection

      font: QfTheme.defaultFont
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: multiProcessingClicked()
    }
  }

  QfMenu {
    id: featureMenu
    objectName: "featureMenu"
    title: qsTr("Feature Menu")

    topMargin: mainWindow.sceneTopMargin
    bottomMargin: mainWindow.sceneBottomMargin

    Row {
      id: featureMenuActionsToolbar
      leftPadding: 2
      rightPadding: 2
      spacing: 2
      height: QfTheme.toolButtonSize
      clip: true

      property color hoveredColor: Qt.hsla(QfTheme.mainTextColor.hslHue, QfTheme.mainTextColor.hslSaturation, QfTheme.mainTextColor.hslLightness, 0.2)

      QfToolButton {
        anchors.verticalCenter: parent.verticalCenter
        height: QfTheme.toolButtonSize
        width: QfTheme.toolButtonSize
        round: true
        iconSource: QfTheme.getThemeVectorIcon("ic_cut_black_24dp")
        iconColor: enabled ? QfTheme.mainTextColor : QfTheme.mainTextDisabledColor
        bgcolor: enabled && hovered ? parent.hoveredColor : "#00ffffff"
        enabled: deleteFeatureBtn.enabled

        onClicked: {
          clipboardManager.copyFeatureToClipboard(featureForm.model.featureModel.currentLayer, featureForm.model.featureModel.feature.id, true, true);
          mainWindow.displayToast(qsTr('Feature cut into clipboard'));
          featureMenu.close();
          selection.focusedItem = -1;
          backClicked();
          backClicked(); // Second back to close the features list
        }
      }

      QfToolButton {
        anchors.verticalCenter: parent.verticalCenter
        height: QfTheme.toolButtonSize
        width: QfTheme.toolButtonSize
        round: true
        iconSource: QfTheme.getThemeVectorIcon("ic_copy_black_24dp")
        iconColor: enabled ? QfTheme.mainTextColor : QfTheme.mainTextDisabledColor
        bgcolor: enabled && hovered ? parent.hoveredColor : "#00ffffff"

        onClicked: {
          clipboardManager.copyFeatureToClipboard(featureForm.model.featureModel.feature, true);
          mainWindow.displayToast(qsTr('Feature copied to clipboard'));
        }
      }

      QfToolButton {
        anchors.verticalCenter: parent.verticalCenter
        height: QfTheme.toolButtonSize
        width: QfTheme.toolButtonSize
        round: true
        iconSource: QfTheme.getThemeVectorIcon("ic_paste_black_24dp")
        iconColor: enabled ? QfTheme.mainTextColor : QfTheme.mainTextDisabledColor
        bgcolor: enabled && hovered ? parent.hoveredColor : "#00ffffff"
        enabled: clipboardManager && clipboardManager.holdsFeature && featureForm.model.featureModel.currentLayer && !featureForm.model.featureModel.currentLayer.readOnly

        onClicked: {
          var feature = clipboardManager.pasteFeatureFromClipboard();
          if (featureForm.model.featureModel.updateAttributesFromFeature(feature)) {
            featureForm.model.featureModel.save();
            mainWindow.displayToast(qsTr('Feature attributes updated from clipboard'));
          } else {
            mainWindow.displayToast(qsTr('No feature attributes were updated from clipboard'));
          }
        }
      }

      QfToolButton {
        enabled: !editButton.isMarkupItem && QfLayerUtils.isAtlasCoverageLayer(selection.focusedLayer)
        anchors.verticalCenter: parent.verticalCenter
        height: QfTheme.toolButtonSize
        width: QfTheme.toolButtonSize
        round: true
        iconSource: QfTheme.getThemeVectorIcon("ic_print_black_24dp")
        iconColor: enabled ? QfTheme.mainTextColor : QfTheme.mainTextDisabledColor
        bgcolor: enabled && hovered ? parent.hoveredColor : "#00ffffff"

        onClicked: {
          featureMenu.close();
          showAtlasMenu();
        }
      }

      QfToolButton {
        anchors.verticalCenter: parent.verticalCenter
        height: QfTheme.toolButtonSize
        width: QfTheme.toolButtonSize
        round: true
        iconSource: QfTheme.getThemeVectorIcon("ic_navigation_flag_purple_24dp")
        iconColor: enabled ? QfTheme.mainTextColor : QfTheme.mainTextDisabledColor
        bgcolor: enabled && hovered ? parent.hoveredColor : "#00ffffff"

        onClicked: {
          featureMenu.close();
          destinationClicked();
          mainWindow.displayToast(qsTr('Feature set as navigation destination'));
        }
      }
    }

    MenuSeparator {
      width: parent.width
    }

    MenuItem {
      text: qsTr('Zoom to feature')
      icon.source: QfTheme.getThemeVectorIcon("ic_fullscreen_white_24dp")

      font: QfTheme.defaultFont
      height: 48
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: extentController.zoomToSelected()
    }

    MenuItem {
      text: qsTr('Auto-zoom to feature')

      font: QfTheme.defaultFont
      height: 48
      leftPadding: QfTheme.menuItemCheckLeftPadding

      checkable: true
      checked: qfieldSettings.autoZoomToIdentifiedFeature

      onTriggered: qfieldSettings.autoZoomToIdentifiedFeature = !qfieldSettings.autoZoomToIdentifiedFeature
    }

    MenuSeparator {
      visible: moveFeatureBtn.visible || duplicateFeatureBtn.visible || deleteFeatureBtn.visible
      width: parent.width
      height: visible ? undefined : 0
    }

    MenuItem {
      id: processFeatureButton
      text: qsTr('Process feature')
      icon.source: QfTheme.getThemeVectorIcon("ic_processing_black_24dp")
      enabled: ((editButton.isEditable || editButton.isCreatedCloudFeature) && !editButton.isMarkupItem && (!selection.focusedLayer || !featureForm.model.featureModel.geometryEditingLocked))
      visible: enabled

      font: QfTheme.defaultFont
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: processingFeatureClicked()
    }

    MenuItem {
      id: moveFeatureBtn
      text: qsTr('Move feature')
      icon.source: QfTheme.getThemeVectorIcon("ic_move_white_24dp")
      enabled: ((editButton.isEditable || editButton.isCreatedCloudFeature) && (!selection.focusedLayer || !featureForm.model.featureModel.geometryEditingLocked))
      visible: enabled

      font: QfTheme.defaultFont
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: moveClicked()
    }

    MenuItem {
      id: duplicateFeatureBtn
      text: qsTr('Duplicate feature')
      icon.source: QfTheme.getThemeVectorIcon("ic_duplicate_black_24dp")
      enabled: (editButton.isInsertable && (!selection.focusedLayer || (!selection.focusedLayer.readOnly && !featureForm.model.featureModel.featureAdditionLocked)))
      visible: enabled

      font: QfTheme.defaultFont
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: duplicateClicked()
    }

    MenuItem {
      id: rotateFeatureBtn
      text: qsTr('Rotate feature')
      icon.source: QfTheme.getThemeVectorIcon("ic_rotate_white_24dp")
      // allow only rotation for line or polygon or multipoint
      property bool isGeometryCompatible: {
        const vl = selection.focusedLayer;
        const geometryType = vl ? vl.geometryType() : Qgis.GeometryType.Null;
        if (geometryType === Qgis.GeometryType.Line || geometryType === Qgis.GeometryType.Polygon || geometryType === Qgis.GeometryType.Unknown) {
          return true;
        } else if (geometryType === Qgis.GeometryType.Point && vl) {
          if (vl.wkbType() !== Qgis.WkbType.Point && vl.wkbType() !== Qgis.WkbType.PointZ && vl.wkbType() !== Qgis.WkbType.PointM && vl.wkbType() !== Qgis.WkbType.PointZM && vl.wkbType() !== Qgis.WkbType.Point25D) {
            return true;
          }
        }
        return false;
      }
      enabled: ((editButton.isEditable || editButton.isCreatedCloudFeature) && (!selection.focusedLayer || !featureForm.model.featureModel.geometryEditingLocked)) && isGeometryCompatible
      visible: enabled

      font: QfTheme.defaultFont
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: rotateClicked()
    }

    MenuItem {
      id: transferFeatureAttributesBtn
      text: qsTr('Update attributes from feature')
      icon.source: QfTheme.getThemeVectorIcon("ic_transfer_into_black_24dp")
      enabled: (editButton.isInsertable && !editButton.isMarkupItem && (!selection.focusedLayer || !featureForm.model.featureModel.attributeEditingLocked))
      visible: enabled

      font: QfTheme.defaultFont
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: transferClicked()
    }

    MenuItem {
      id: deleteFeatureBtn
      text: qsTr('Delete feature')
      icon.source: QfTheme.getThemeVectorIcon("ic_delete_forever_white_24dp")
      enabled: ((editButton.isEditable || editButton.isCreatedCloudFeature) && (!selection.focusedLayer || !featureForm.model.featureModel.featureDeletionLocked))
      visible: enabled

      font: QfTheme.defaultFont
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: deleteClicked()
    }
  }

  QfMenu {
    id: atlasMenu

    property alias printTimer: timer
    property alias printName: timer.printName

    title: qsTr("Print Atlas Feature(s)")

    signal enablePrintItem(int rows)

    topMargin: mainWindow.sceneTopMargin
    bottomMargin: mainWindow.sceneBottomMargin

    MenuItem {
      text: qsTr('Select template below')

      font: QfTheme.defaultFont
      height: 48
      leftPadding: QfTheme.menuItemLeftPadding

      enabled: false
    }

    Instantiator {
      id: atlasListInstantiator

      model: QfPrintLayoutListModel {
        project: qgisProject
        atlasCoverageLayer: toolBar.state === "Indication" ? model.selectedLayer : selection.focusedLayer
      }

      MenuItem {
        text: Title

        font: QfTheme.defaultFont
        height: 48
        leftPadding: QfTheme.menuItemLeftPadding

        onTriggered: {
          displayToast(qsTr('Printing...'));
          atlasMenu.printName = Title;
          atlasMenu.printTimer.restart();
        }
      }
      onObjectAdded: (index, object) => {
        atlasMenu.insertItem(index + 1, object);
      }
      onObjectRemoved: (index, object) => {
        atlasMenu.removeItem(object);
      }
    }

    Timer {
      id: timer

      property string printName: ''

      interval: 500
      repeat: false
      onTriggered: {
        let ids = [];
        if (toolBar.state === "Indication") {
          for (let i = 0; i < model.selectedFeatures.length; i++) {
            ids.push(model.selectedFeatures[i].id);
          }
        } else {
          ids.push(selection.focusedFeature.id);
        }
        iface.printAtlasFeatures(printName, ids);
      }
    }
  }

  function showAtlasMenu() {
    if (atlasListInstantiator.model.rowCount() > 1) {
      atlasMenu.popup(menuButton.x + menuButton.width - atlasMenu.width, menuButton.y);
    } else {
      displayToast(qsTr('Printing...'));
      atlasMenu.printName = atlasListInstantiator.model.titleAt(0);
      atlasMenu.printTimer.restart();
    }
  }
}
```


