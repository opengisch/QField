import QtQuick
import QtQuick.Controls
import org.qfield.core
import org.qfield.gui
import org.qgis

QfEditorWidgetBase {
  id: relationEditorBase

  property var relationEditorModel: undefined

  property bool isChildAdditionAllowed: isActionEnabled('AddChildFeature') && relationEditorModel.relation.referencingLayer && relationEditorModel.relation.referencingLayer.supportsEditing && !relationEditorModel.relation.referencingLayer.readOnly && !QfLayerUtils.isFeatureAdditionLocked(relationEditorModel.relation.referencingLayer)
  property bool isChildEditingAllowed: relationEditorModel.relation.referencingLayer && relationEditorModel.relation.referencingLayer.supportsEditing
  property bool isChildDeletionAllowed: isActionEnabled('DeleteChildFeature') && relationEditorModel.relation.referencingLayer && relationEditorModel.relation.referencingLayer.supportsEditing

  property alias listView: listView
  property alias footer: footer
  property alias headerEntry: headerEntry

  property int itemHeight: QfTheme.toolButtonSize
  property int bottomMargin: 10
  property int maximumVisibleItems: 4
  property bool showAllItems: false
  property bool showSortButton: true
  property alias itemCount: listView.count

  // Generic container slots for subclass specific content
  property alias headerActions: headerActionsContainer.data
  property alias footerContent: footerContentContainer.data

  signal toggleSortAction

  Component.onCompleted: {
    if (currentLayer && currentLayer.customProperty('QFieldSync/relationship_maximum_visible') !== undefined) {
      var value = JSON.parse(currentLayer.customProperty('QFieldSync/relationship_maximum_visible'))[relationId];
      maximumVisibleItems = value !== undefined ? value : 4;
    } else {
      maximumVisibleItems = 4;
    }
  }

  height: {
    const cappedHeight = !showAllItems && maximumVisibleItems > 0 ? Math.min(maximumVisibleItems * relationEditorBase.itemHeight, listView.contentHeight) : listView.contentHeight;
    return cappedHeight + headerEntry.height + (footer.visible ? footer.height : 0) + 10;
  }
  enabled: true

  Rectangle {
    anchors.fill: parent
    anchors.bottomMargin: relationEditorBase.bottomMargin
    color: "transparent"
    border.color: QfTheme.controlBorderColor
    border.width: 1
    radius: 5
    clip: true

    Rectangle {
      id: headerEntry
      width: parent.width
      height: itemHeight
      color: QfTheme.controlBorderColor
      focus: true
      topLeftRadius: parent.radius
      topRightRadius: parent.radius
      bottomLeftRadius: itemCount === 0 ? parent.radius : 0
      bottomRightRadius: itemCount === 0 ? parent.radius : 0

      Text {
        text: qsTr("%n feature(s)", "", itemCount)
        anchors {
          leftMargin: 10
          left: parent.left
          right: addButtonRow.left
          verticalCenter: parent.verticalCenter
        }
        font: QfTheme.strongTipFont
        opacity: enabled ? 1 : 0.45
        color: QfTheme.mainTextColor
      }

      Row {
        id: addButtonRow
        anchors {
          top: parent.top
          right: parent.right
          rightMargin: 10
        }
        height: parent.height

        Item {
          id: headerActionsContainer
          width: childrenRect.width
          height: parent.height
        }

        QfToolButton {
          id: addButton
          width: parent.height
          height: parent.height
          enabled: isEnabled
          visible: enabled && isChildAdditionAllowed

          round: false
          iconSource: QfTheme.getThemeVectorIcon('ic_add_white_24dp')
          iconColor: enabled ? QfTheme.mainTextColor : 'grey'
          onClicked: {
            addingIndicator.running = true;
            addingTimer.restart();
          }
        }

        QfToolButton {
          id: sortButton
          width: parent.height
          height: parent.height
          visible: itemCount > 0 && relationEditorBase.showSortButton

          round: false
          iconSource: QfTheme.getThemeVectorIcon('ic_sort_white_24dp')
          iconColor: QfTheme.mainTextColor
          onClicked: {
            toggleSortAction();
          }
        }
      }

      BusyIndicator {
        id: addingIndicator
        anchors {
          top: parent.top
          right: parent.right
          rightMargin: 10
        }
        width: parent.height
        height: parent.height
        running: false
      }

      Timer {
        id: addingTimer

        property string printName: ''

        interval: 50
        repeat: false

        onTriggered: {
          if (!prepareParent()) {
            return;
          }

          if (relationEditorModel.relation.referencingLayer.geometryType() !== Qgis.GeometryType.Null) {
            displayToast(qsTr('Adding child feature in layer %1').arg(relationEditorModel.relation.referencingLayer.name));
            requestGeometry(relationEditor, relationEditorModel.relation.referencingLayer);
            return;
          }
          showAddFeaturePopup();
        }
      }
    }

    ListView {
      id: listView
      visible: count > 0
      anchors.top: headerEntry.bottom
      anchors.left: parent.left
      anchors.right: parent.right
      height: footer.visible ? parent.height - headerEntry.height - footer.height : parent.height - headerEntry.height
      focus: true
      clip: true
      boundsBehavior: Flickable.StopAtBounds
      highlightRangeMode: ListView.ApplyRange
      ScrollBar.vertical: QfScrollBar {}
    }

    Rectangle {
      id: footer
      anchors.bottom: parent.bottom
      anchors.left: parent.left
      anchors.right: parent.right
      height: visible ? itemHeight : 0
      visible: footerContentContainer.children.length > 0
      color: QfTheme.controlBorderColor
      bottomLeftRadius: 5
      bottomRightRadius: 5

      Item {
        id: footerContentContainer
        anchors.fill: parent
      }
    }

    BusyIndicator {
      id: busyIndicator
      anchors.centerIn: parent
      width: 36
      height: 36
      running: relationEditorModel.isLoading
    }
  }

  property QfDialog deleteDialog: QfDialog {
    id: deleteDialog
    parent: mainWindow.contentItem

    property var referencingFeatureId
    property string referencingFeatureDisplayMessage
    property string referencingLayerName: relationEditorModel.relation.referencingLayer ? relationEditorModel.relation.referencingLayer.name : ''
    property var nmReferencedFeatureId
    property string nmReferencedFeatureDisplayMessage
    property string nmReferencedLayerName: relationEditorModel.nmRelation.referencedLayer ? relationEditorModel.nmRelation.referencedLayer.name : ''
    property string nmReferencingLayerName

    z: 10000 // 1000s are embedded feature forms, use a higher value to insure feature form popups always show above embedded feature forms
    title: nmRelationId ? qsTr('Unlink Feature') : qsTr('Delete Feature')

    Label {
      width: parent.width
      wrapMode: Text.WordWrap
      text: nmRelationId ? qsTr('Should the feature <b>%1 (%2)</b> of layer <b>%3</b> be unlinked?<br><i>(The connection will be deleted on layer <b>%4</b>)</i>').arg(deleteDialog.nmReferencedFeatureDisplayMessage).arg(deleteDialog.nmReferencedFeatureId).arg(deleteDialog.nmReferencedLayerName).arg(deleteDialog.referencingLayerName) : qsTr('Should the feature <b>%1 (%2)</b> on layer <b>%3</b> be deleted?').arg(deleteDialog.referencingFeatureDisplayMessage).arg(deleteDialog.referencingFeatureId).arg(deleteDialog.referencingLayerName)
      font: QfTheme.defaultFont
    }

    onAccepted: {
      if (!relationEditorModel || !relationEditorModel.deleteFeature(referencingFeatureId)) {
        displayToast(qsTr("Failed to delete referencing feature"), 'error');
      }
      visible = false;
      form.model.applyRelationshipDefaultValues();
    }
    onRejected: {
      visible = false;
    }
  }

  property QfEmbeddedFeatureForm embeddedPopup: embeddedPopupLoader.item

  function ensureEmbeddedFormLoaded() {
    if (!embeddedPopupLoader.active) {
      embeddedPopupLoader.active = true;
    }
  }

  Loader {
    id: embeddedPopupLoader
    active: false

    sourceComponent: QfEmbeddedFeatureForm {
      embeddedLevel: form.embeddedLevel + 1
      digitizingToolbar: form.digitizingToolbar
      codeReader: form.codeReader

      onFeatureSaved: id => {
        relationEditorModel.featureFocus = id;
        form.model.applyRelationshipDefaultValues();
      }

      onOpened: {
        addingIndicator.running = false;
      }

      onRequestJumpToPoint: function (center, scale, handleMargins) {
        relationEditorBase.requestJumpToPoint(center, scale, handleMargins);
      }
    }
  }

  property Menu childMenu: QfMenu {
    id: childMenu
    title: qsTr("Child Menu")
    z: 10000 // 1000s are embedded feature forms, use a higher value to insure feature form popups always show above embedded feature forms

    property var entryReferencingFeature: undefined
    property string entryDisplayString: ""
    property var entryNmReferencedFeature: undefined
    property string entryNmReferencedFeatureDisplayMessage: ""

    onAboutToShow: {
      atlasMenuLoader.enabled = true;
    }

    topMargin: mainWindow.sceneTopMargin
    bottomMargin: mainWindow.sceneBottomMargin

    MenuItem {
      id: openFormChildFeature

      font: QfTheme.defaultFont
      width: parent.width
      height: 48
      leftPadding: QfTheme.menuItemLeftPadding
      icon.source: QfTheme.getThemeVectorIcon("ic_edit_attributes_white_24dp")

      text: qsTr("Open form")
      onTriggered: {
        showViewFeaturePopup(nmRelationId ? childMenu.entryNmReferencedFeature : childMenu.entryReferencingFeature);
      }
    }

    MenuItem {
      id: copyChildFeatureAttributes

      font: QfTheme.defaultFont
      width: parent.width
      height: 48
      leftPadding: QfTheme.menuItemLeftPadding
      icon.source: QfTheme.getThemeVectorIcon("ic_copy_black_24dp")

      text: qsTr("Copy feature attributes")
      onTriggered: {
        clipboardManager.copyFeatureToClipboard(childMenu.entryReferencingFeature, true);
      }
    }

    MenuItem {
      id: printAtlasChildFeature
      enabled: QfLayerUtils.isAtlasCoverageLayer(relationEditorModel.relation.referencingLayer)
      visible: enabled

      font: QfTheme.defaultFont
      width: parent.width
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding
      icon.source: QfTheme.getThemeVectorIcon("ic_print_black_24dp")

      text: qsTr("Print atlas feature to PDF")
      onTriggered: {
        childMenu.close();
        showAtlasMenu();
      }
    }

    MenuItem {
      id: deleteChildFeature
      enabled: true
      visible: isChildDeletionAllowed && childMenu.entryReferencingFeature !== undefined && !QfLayerUtils.isFeatureDeletionLocked(relationEditorModel.relation.referencingLayer, childMenu.entryReferencingFeature)

      font: QfTheme.defaultFont
      width: parent.width
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding
      icon.source: QfTheme.getThemeVectorIcon("ic_delete_forever_white_24dp")

      text: qsTr("Delete feature")
      onTriggered: {
        deleteDialog.referencingFeatureId = childMenu.entryReferencingFeature.id;
        deleteDialog.referencingFeatureDisplayMessage = childMenu.entryDisplayString;
        deleteDialog.nmReferencedFeatureId = childMenu.entryNmReferencedFeature !== undefined ? childMenu.entryNmReferencedFeature.id : 0;
        deleteDialog.nmReferencedFeatureDisplayMessage = childMenu.entryNmReferencedFeatureDisplayMessage;
        deleteDialog.visible = true;
      }
    }
  }

  // The loader is used to defer the cost involved in atlas-related item / model generation until the
  // menu is opened in order to avoid feature form popups always show above embedded feature forms
  Loader {
    id: atlasMenuLoader
    enabled: false
    sourceComponent: Component {
      QfMenu {
        id: atlasMenu

        property alias printInstantiator: atlasListInstantiator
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
            atlasCoverageLayer: relationEditorModel.relation.referencingLayer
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
            const ids = [childMenu.entryReferencingFeature.id];
            iface.printAtlasFeatures(printName, ids);
          }
        }
      }
    }
  }

  function showAtlasMenu() {
    if (atlasMenuLoader.item.printInstantiator.count > 1) {
      atlasMenuLoader.item.popup(menuButton.x + menuButton.width - atlasMenuLoader.item.width, menuButton.y);
    } else {
      displayToast(qsTr('Printing...'));
      atlasMenuLoader.item.printName = atlasMenuLoader.item.printInstantiator.model.titleAt(0);
      atlasMenuLoader.item.printTimer.restart();
    }
  }

  function isActionEnabled(buttonType) {
    const buttons = relationEditorWidgetConfig.buttons;
    if (buttons === undefined)
      return true;
    if (buttons === 'NoButton')
      return false;
    if (buttons === 'AllButtons')
      return true;
    if (buttons.split('|').indexOf(buttonType) >= 0)
      return true;
    return false;
  }

  function requestedGeometryReceived(geometry) {
    showAddFeaturePopup(geometry);
  }

  function showViewFeaturePopup(feature) {
    ensureEmbeddedFormLoaded();
    embeddedPopup.currentLayer = nmRelationId ? relationEditorModel.nmRelation.referencedLayer : relationEditorModel.relation.referencingLayer;
    embeddedPopup.state = isEnabled && isChildEditingAllowed && !QfLayerUtils.isAttributeEditingLocked(embeddedPopup.currentLayer, feature) ? 'Edit' : 'ReadOnly';
    embeddedPopup.linkedParentFeature = relationEditorModel.feature;
    embeddedPopup.linkedRelation = relationEditorModel.relation;
    embeddedPopup.linkedRelationOrderingField = relationEditorModel.orderingField !== undefined ? relationEditorModel.orderingField : "";
    embeddedPopup.feature = feature;
    embeddedPopup.open();
    if (isEnabled) {
      embeddedPopup.attributeFormModel.applyParentDefaultValues();
    }
  }

  function showAddFeaturePopup(geometry) {
    ensureEmbeddedFormLoaded();
    embeddedPopup.state = 'Add';
    embeddedPopup.currentLayer = relationEditorModel.relation.referencingLayer;
    embeddedPopup.linkedParentFeature = relationEditorModel.feature;
    embeddedPopup.linkedRelation = relationEditorModel.relation;
    if (relationEditorModel.orderingField) {
      embeddedPopup.linkedRelationOrderingField = relationEditorModel.orderingField;
    }
    if (geometry !== undefined) {
      embeddedPopup.applyGeometry(geometry);
    }
    embeddedPopup.open();
    embeddedPopup.attributeFormModel.applyParentDefaultValues();
  }

  function prepareParent() {
    let saved = form.state === 'Add' ? !form.setupOnly && save() : true;
    if (QfProjectUtils.transactionMode(qgisProject) !== Qgis.TransactionMode.Disabled) {
      // When a transaction mode is enabled, we must fallback to saving the parent feature to have provider-side issues
      if (!saved) {
        addingIndicator.running = false;
        displayToast(qsTr('Cannot add child feature: insure the parent feature meets all constraints and can be saved'), 'warning');
        return false;
      }
    }

    //this has to be checked after buffering because the primary could be a value that has been created on creating featurer (e.g. fid)
    if (!relationEditorModel.parentPrimariesAvailable) {
      addingIndicator.running = false;
      displayToast(qsTr('Cannot add child feature: attribute value linking parent and children is not set'), 'warning');
      return false;
    }

    return true;
  }
}
