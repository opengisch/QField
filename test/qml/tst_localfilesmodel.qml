import QtQuick
import QtTest
import org.qfield.gui

TestCase {
  name: "LocalFilesModel"

  QfLocalFilesModel {
    id: localFilesModel
  }

  SignalSpy {
    id: inSelectionModeSpy
    target: localFilesModel
    signalName: "inSelectionModeChanged"
  }

  function init() {
    localFilesModel.resetToPath(dataDir + "/control_images");
    inSelectionModeSpy.clear();
  }

  function test_01_toggleSelectionMode() {
    compare(localFilesModel.inSelectionMode, false);

    localFilesModel.inSelectionMode = true;
    compare(localFilesModel.inSelectionMode, true);
    compare(localFilesModel.selectedCount, 0);
    compare(inSelectionModeSpy.count, 1);

    localFilesModel.selectAll();
    compare(localFilesModel.selectedCount, localFilesModel.rowCount());
    compare(inSelectionModeSpy.count, 1);

    localFilesModel.inSelectionMode = false;
    compare(localFilesModel.inSelectionMode, false);
    compare(localFilesModel.selectedCount, 0);
    compare(inSelectionModeSpy.count, 2);
  }

  function test_02_checkingItemsDrivesSelectionMode() {
    localFilesModel.setChecked(0, true);
    compare(localFilesModel.inSelectionMode, true);
    compare(localFilesModel.selectedCount, 1);

    localFilesModel.setChecked(0, false);
    compare(localFilesModel.inSelectionMode, false);
    compare(localFilesModel.selectedCount, 0);
  }

  function test_03_changingFolderLeavesSelectionMode() {
    localFilesModel.selectAll();
    compare(localFilesModel.inSelectionMode, true);

    localFilesModel.resetToPath(dataDir);
    compare(localFilesModel.inSelectionMode, false);
    compare(localFilesModel.selectedCount, 0);
  }

  function test_04_selectionModeUnavailableInRoot() {
    localFilesModel.resetToRoot();
    localFilesModel.inSelectionMode = true;
    compare(localFilesModel.inSelectionMode, false);
  }
}
