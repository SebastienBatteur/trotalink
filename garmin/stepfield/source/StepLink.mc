// Liaison Bluetooth vers le relais : recherche du service « étape », connexion, authentification
// facultative (« code montre »), écritures.
//
// Authentification (voir components/watchstep/include/watchstep.h) : si un code montre est saisi
// dans les paramètres du champ, on lit le défi (8 octets) du relais et on écrit les 8 premiers
// octets de HMAC-SHA256(code, "TLAUTH1" + défi). Les étapes ne partent qu'après la réponse « OK ».
import Toybox.Application;
import Toybox.BluetoothLowEnergy;
import Toybox.Cryptography;
import Toybox.Lang;
import Toybox.StringUtil;
import Toybox.System;

class StepLink extends BluetoothLowEnergy.BleDelegate {
    const SERVICE = BluetoothLowEnergy.stringToUuid("7a1b0001-3c6e-4f8a-9d2b-5e4f6a7b8c9d");
    const CHAR = BluetoothLowEnergy.stringToUuid("7a1b0002-3c6e-4f8a-9d2b-5e4f6a7b8c9d");
    const AUTH = BluetoothLowEnergy.stringToUuid("7a1b0003-3c6e-4f8a-9d2b-5e4f6a7b8c9d");
    const IDENT = BluetoothLowEnergy.stringToUuid("7a1b0004-3c6e-4f8a-9d2b-5e4f6a7b8c9d");

    var state = "recherche";
    var sent = 0;
    var _device = null;
    var _chr = null;
    var _auth = null;
    var _ident = null;       // caractéristique d'identification (relais d'avant l'essai : absente)
    var _identOk = false;    // message 'I' accepté sur cette connexion
    var _identTries = 0;     // essais (5 au plus, espacés de 5 s) : un refus ne bloque pas les étapes
    var _identAt = -100000;  // dernier essai (ms)
    var _authed = false;
    var _code = "";
    var _pending = false;
    var _pendingSince = 0;
    var _lastSend = -100000;
    var _lastKey = "";
    var _authRetryAt = -1;   // prochain essai d'authentification (ms), -1 : aucun
    var _rescanAt = -1;      // appairage impossible : reprise de la recherche (ms), -1 : aucune
    var _writeFails = 0;     // écritures d'étape refusées ou sans réponse, de suite
    var _authFails = 0;      // réponses refusées par le relais (code faux)

    function initialize() {
        BleDelegate.initialize();
        loadCode();
    }

    // Paramètre « Code montre » (app Garmin Connect → paramètres du champ).
    function loadCode() {
        var c = null;
        try {
            c = Application.Properties.getValue("watchCode");
        } catch (e) {
        }
        _code = (c instanceof String) ? trimSpaces(c) : "";
    }

    // Code changé pendant que le champ tourne : refaire l'authentification.
    function onSettingsChanged() {
        loadCode();
        _authed = false;
        _authFails = 0;
        _authRetryAt = -1;
        startAuth();
    }

    function start() {
        var profile = {
            :uuid => SERVICE,
            :characteristics => [
                { :uuid => CHAR, :descriptors => [] },
                { :uuid => AUTH, :descriptors => [] },
                { :uuid => IDENT, :descriptors => [] }
            ]
        };
        try {
            BluetoothLowEnergy.registerProfile(profile);
        } catch (e) {
            state = "profil " + e.getErrorMessage();
            logLine("registerProfile: " + e.getErrorMessage());
            return;
        }
        BluetoothLowEnergy.setScanState(BluetoothLowEnergy.SCAN_STATE_SCANNING);
    }

    function stop() {
        if (_device != null) {
            try { BluetoothLowEnergy.unpairDevice(_device); } catch (e) {}
        }
        BluetoothLowEnergy.setScanState(BluetoothLowEnergy.SCAN_STATE_OFF);
    }

    function onProfileRegister(uuid, status) {
        if (status != BluetoothLowEnergy.STATUS_SUCCESS) {
            state = "profil " + status;
        }
        logLine("profil enregistre: " + status);
    }

    function onScanResults(scanResults) {
        for (var r = scanResults.next(); r != null; r = scanResults.next()) {
            if (hasService(r)) {
                BluetoothLowEnergy.setScanState(BluetoothLowEnergy.SCAN_STATE_OFF);
                state = "connexion";
                logLine("relais trouve, appairage");
                try {
                    _device = BluetoothLowEnergy.pairDevice(r as BluetoothLowEnergy.ScanResult);
                } catch (e) {
                    state = "appairage refuse";
                    logLine("pairDevice: " + e.getErrorMessage());
                    _device = null;
                }
                if (_device == null) {
                    _rescanAt = System.getTimer() + 3000;   // sinon le champ resterait arrêté là
                }
                return;
            }
        }
    }

    function hasService(r) {
        var it = (r as BluetoothLowEnergy.ScanResult).getServiceUuids();
        for (var u = it.next(); u != null; u = it.next()) {
            if (u.equals(SERVICE)) {
                return true;
            }
        }
        return false;
    }

    function onConnectedStateChanged(device, cs) {
        _pending = false;
        _authed = false;
        _authRetryAt = -1;
        _authFails = 0;
        _identOk = false;
        _identTries = 0;
        _identAt = -100000;
        _writeFails = 0;
        _rescanAt = -1;
        if (cs == BluetoothLowEnergy.CONNECTION_STATE_CONNECTED) {
            _device = device;
            var svc = device.getService(SERVICE);
            _chr = (svc != null) ? svc.getCharacteristic(CHAR) : null;
            _auth = (svc != null) ? svc.getCharacteristic(AUTH) : null;
            _ident = (svc != null) ? svc.getCharacteristic(IDENT) : null;
            state = (_chr != null) ? "connecte" : "service absent";
            _lastKey = "";
            startAuth();
        } else {
            // La montre se reconnecte d'elle-même à un appareil appairé.
            _chr = null;
            _auth = null;
            _ident = null;
            state = "connexion";
        }
        logLine("ESP32 : " + state);
    }

    // Sans code (ou relais d'avant l'authentification) : pas de défi, les étapes partent.
    function startAuth() {
        if (_chr == null) {
            return;
        }
        if (_code.length() == 0 || _auth == null) {
            _authed = true;
            return;
        }
        try {
            _auth.requestRead();
            _pending = true;
            _pendingSince = System.getTimer();
            state = "code...";
        } catch (e) {
            state = "code: " + e.getErrorMessage();
            retryAuth(3000);   // requête déjà en cours (écriture d'étape) : on réessaie
        }
    }

    // Nouvel essai plus tard (update() le lance) : jamais bloqué sans authentification.
    function retryAuth(delayMs) {
        _pending = false;
        _authed = false;
        _authRetryAt = System.getTimer() + delayMs;
    }

    function onCharacteristicRead(characteristic, status, value) {
        _pending = false;
        if (!characteristic.getUuid().equals(AUTH)) {
            return;
        }
        if (status != BluetoothLowEnergy.STATUS_SUCCESS || value == null || value.size() != 8) {
            state = "defi " + status;
            retryAuth(3000);
            return;
        }
        var tag = authTag(_code, value);
        try {
            _auth.requestWrite(tag, { :writeType => BluetoothLowEnergy.WRITE_TYPE_WITH_RESPONSE });
            _pending = true;
            _pendingSince = System.getTimer();
        } catch (e) {
            state = "code: " + e.getErrorMessage();
            retryAuth(3000);
        }
    }

    function onCharacteristicWrite(characteristic, status) {
        _pending = false;
        var isAuth = characteristic.getUuid().equals(AUTH);
        if (characteristic.getUuid().equals(IDENT)) {
            logLine("identification: " + status);
            _identOk = (status == BluetoothLowEnergy.STATUS_SUCCESS);
            return;
        }
        if (status == BluetoothLowEnergy.STATUS_SUCCESS) {
            if (isAuth) {
                _authed = true;
                _authFails = 0;
                state = "connecte (code)";
            } else {
                sent++;
                _writeFails = 0;
            }
        } else if (isAuth) {
            // Code faux (ou liaison perturbée) : deux nouveaux essais espacés, puis on attend un
            // changement de paramètre (le relais coupe la liaison après 5 refus).
            _authFails++;
            state = "code montre faux";
            logLine("code montre refuse: " + status);
            if (_authFails < 3) {
                retryAuth(15000);
            }
        } else {
            // Relais protégé par un code (nouveau ou changé) : on refait l'authentification.
            state = (_code.length() == 0) ? "code montre ?" : "ecriture " + status;
            logLine("ecriture: " + status);
            stepLost();
            if (_code.length() > 0 && _authFails < 3) {
                retryAuth(3000);
            }
        }
    }

    // Étape perdue : renvoyée à la seconde suivante (3 fois de suite au plus, puis toutes les 5 s), sinon une
    // pause ou un arrêt du chrono arriverait 5 s trop tard.
    function stepLost() {
        _writeFails++;
        if (_writeFails <= 3) {
            _lastKey = "";
        }
    }

    // key : contenu du message sans numéro de séquence ; envoi au changement et toutes les 5 s.
    function update(msg, key, nowMs) {
        if (_chr == null && _rescanAt >= 0 && nowMs >= _rescanAt) {
            _rescanAt = -1;
            state = "recherche";
            BluetoothLowEnergy.setScanState(BluetoothLowEnergy.SCAN_STATE_SCANNING);
        }
        if (_chr == null) {
            return;
        }
        if (!_pending && !_authed && _authRetryAt >= 0 && nowMs >= _authRetryAt) {
            _authRetryAt = -1;
            startAuth();
            return;
        }
        if (_pending && nowMs - _pendingSince > 10000) {
            _pending = false;
            logLine("pas de reponse du relais en 10 s" + (_authed ? "" : " (code)"));
            if (!_authed) {
                startAuth();   // défi ou réponse perdus : on recommence
                return;
            }
            stepLost();
        }
        if (_pending || !_authed) {
            return;
        }
        if (_ident != null && !_identOk && _identTries < 5 && nowMs - _identAt >= 5000) {
            _identTries++;
            _identAt = nowMs;
            try {
                _ident.requestWrite(watchIdent(), { :writeType => BluetoothLowEnergy.WRITE_TYPE_WITH_RESPONSE });
                _pending = true;
                _pendingSince = nowMs;
                return;
            } catch (e) {
                logLine("identification: " + e.getErrorMessage());
            }
        }
        if (key.equals(_lastKey) && nowMs - _lastSend < 5000) {
            return;
        }
        try {
            _chr.requestWrite(msg, { :writeType => BluetoothLowEnergy.WRITE_TYPE_WITH_RESPONSE });
            _pending = true;
            _pendingSince = nowMs;
            _lastSend = nowMs;
            if (!key.equals(_lastKey)) {
                logLine("etape -> " + key);
            }
            _lastKey = key;
            if (state.equals("connecte") == false && state.equals("connecte (code)") == false && _chr != null) {
                state = "connecte";
            }
        } catch (e) {
            state = "ecriture: " + e.getErrorMessage();
            _pending = false;
            logLine("envoi impossible: " + e.getErrorMessage());
        }
    }
}

// Ligne du journal (GARMIN\APPS\LOGS\STEPFIELD.TXT) précédée de l'heure de la montre, pour la
// recaler sur le journal du boîtier.
function logLine(s as String) as Void {
    var c = System.getClockTime();
    System.println(c.hour.format("%02d") + ":" + c.min.format("%02d") + ":" + c.sec.format("%02d") + " " + s);
}

// Espaces au début et à la fin (clavier du téléphone) retirés.
function trimSpaces(s as String) as String {
    var a = s.toCharArray();
    var i = 0;
    var j = a.size();
    while (i < j && a[i] == ' ') { i++; }
    while (j > i && a[j - 1] == ' ') { j--; }
    return s.substring(i, j);
}

// Réponse au défi : 8 premiers octets de HMAC-SHA256(code, "TLAUTH1" + défi).
function authTag(code as String, nonce as ByteArray) as ByteArray {
    var opts = {
        :fromRepresentation => StringUtil.REPRESENTATION_STRING_PLAIN_TEXT,
        :toRepresentation => StringUtil.REPRESENTATION_BYTE_ARRAY
    };
    var key = StringUtil.convertEncodedString(code, opts) as ByteArray;
    var msg = StringUtil.convertEncodedString("TLAUTH1", opts) as ByteArray;
    var h = new Cryptography.HashBasedMessageAuthenticationCode({
        :algorithm => Cryptography.HASH_SHA256,
        :key => key
    });
    h.update(msg.addAll(nonce));
    return h.digest().slice(0, 8);
}
