import Toybox.Application;
import Toybox.BluetoothLowEnergy;
import Toybox.Lang;
import Toybox.WatchUi;

class StepFieldApp extends Application.AppBase {
    var _link = null;

    function initialize() {
        AppBase.initialize();
    }

    function onStart(state) {
        _link = new StepLink();
        BluetoothLowEnergy.setDelegate(_link);
        _link.start();
    }

    function onStop(state) {
        if (_link != null) {
            _link.stop();
        }
    }

    // Paramètres changés depuis l'app Garmin Connect (code montre).
    function onSettingsChanged() {
        if (_link != null) {
            _link.onSettingsChanged();
        }
        WatchUi.requestUpdate();
    }

    function getInitialView() {
        return [new StepFieldView(_link)];
    }
}
