// Champ « Etape tapis » : lit l'étape en cours et la suivante, les convertit,
// et les envoie au relais (message de 20 octets, voir CLAUDE.md).
import Toybox.Activity;
import Toybox.Graphics;
import Toybox.Lang;
import Toybox.System;
import Toybox.UserProfile;
import Toybox.WatchUi;

class StepFieldView extends WatchUi.DataField {
    // types envoyés
    const T_NONE = 0;
    const T_SPEED = 1;
    const T_HR = 2;
    const D_OPEN = 0;
    const D_TIME = 1;
    const D_DIST = 2;

    var _link;
    var _index = 0;
    var _seq = 0;
    var _prevKey = "";
    var _line2 = "";
    var _err = null;
    var _timerNull = 0;      // lectures vides de suite (1 par seconde)
    var _timer = 0;          // dernier état du chrono lu

    // Textes affichés, dans la langue de la montre (anglais si elle n'est pas traduite). L'état de la
    // liaison reste en français dans le code et le journal : il n'est traduit qu'à l'affichage.
    var _tNoTarget;
    var _tNoWorkout;
    var _tSent;
    var _tHr;
    var _tState;
    var _tTmMissing;
    var _tTmRestart;

    function initialize(link) {
        DataField.initialize();
        _link = link;
        _tNoTarget = WatchUi.loadResource(Rez.Strings.NoTarget);
        _tNoWorkout = WatchUi.loadResource(Rez.Strings.NoWorkout);
        _tSent = WatchUi.loadResource(Rez.Strings.Sent);
        _tHr = WatchUi.loadResource(Rez.Strings.HR);
        _tTmMissing = WatchUi.loadResource(Rez.Strings.TmMissing);
        _tTmRestart = WatchUi.loadResource(Rez.Strings.TmRestart);
        // Début de l'état -> texte ; le plus long d'abord quand deux commencent pareil.
        _tState = [
            ["recherche", WatchUi.loadResource(Rez.Strings.Searching)],
            ["connexion", WatchUi.loadResource(Rez.Strings.Connecting)],
            ["connecte (code)", WatchUi.loadResource(Rez.Strings.ConnectedCode)],
            ["connecte", WatchUi.loadResource(Rez.Strings.Connected)],
            ["service absent", WatchUi.loadResource(Rez.Strings.NoService)],
            ["appairage refuse", WatchUi.loadResource(Rez.Strings.PairRefused)],
            ["code montre faux", WatchUi.loadResource(Rez.Strings.WrongCode)],
            ["code montre ?", WatchUi.loadResource(Rez.Strings.CodeNeeded)],
            ["profil", WatchUi.loadResource(Rez.Strings.Profile)],
            ["defi", WatchUi.loadResource(Rez.Strings.Challenge)],
            ["ecriture", WatchUi.loadResource(Rez.Strings.WriteErr)]
        ];
    }

    // État traduit, suivi du détail éventuel (« ecriture 8 » -> « write error 8 »).
    function stateText(st) {
        for (var i = 0; i < _tState.size(); i++) {
            var k = _tState[i][0];
            if (st.find(k) == 0) {
                return _tState[i][1] + st.substring(k.length(), st.length());
            }
        }
        return st;
    }

    var _stepDone = false;

    // Signale aussi deux étapes identiques qui se suivent.
    function onWorkoutStepComplete() {
        _stepDone = true;
    }

    function onTimerReset() {
        _index = 0;
    }

    // Une étape -> [type, dureeType, bas, haut, duree]
    function convert(info) {
        if (info == null) {
            return [T_NONE, D_OPEN, 0, 0, 0];
        }
        var s = info.step;
        if (s instanceof Activity.WorkoutIntervalStep) {
            var rest = (info.intensity == Activity.WORKOUT_INTENSITY_REST
                || info.intensity == Activity.WORKOUT_INTENSITY_RECOVERY);
            s = (rest && s.restStep != null) ? s.restStep : s.activeStep;
        }
        if (s == null) {
            return [T_NONE, D_OPEN, 0, 0, 0];
        }
        var dt = D_OPEN;
        var dur = 0;
        if (s.durationType == Activity.WORKOUT_STEP_DURATION_TIME) {
            dt = D_TIME;
            dur = s.durationValue;
        } else if (s.durationType == Activity.WORKOUT_STEP_DURATION_DISTANCE) {
            dt = D_DIST;
            dur = s.durationValue;
        }
        dur = (dur == null) ? 0 : dur.toNumber();
        if (dur > 65535) { dur = 65535; }
        if (dur < 0) { dur = 0; }

        var t = T_NONE;
        var lo = 0;
        var hi = 0;
        var vlo = s.targetValueLow;
        var vhi = s.targetValueHigh;
        if (vlo == null) { vlo = 0; }
        if (vhi == null) { vhi = 0; }
        if (s.targetType == Activity.WORKOUT_STEP_TARGET_SPEED && vhi > 0) {
            // m/s -> centièmes de km/h
            t = T_SPEED;
            lo = (vlo * 360.0 + 0.5).toNumber();
            hi = (vhi * 360.0 + 0.5).toNumber();
        } else if (s.targetType == Activity.WORKOUT_STEP_TARGET_HEART_RATE) {
            if (vlo > 100) {
                // FC personnalisée : valeur + 100
                t = T_HR;
                lo = vlo.toNumber() - 100;
                hi = vhi.toNumber() - 100;
            } else if (vlo >= 1 && vlo <= 5) {
                // zone : bornes lues dans les zones de la montre
                var z = UserProfile.getHeartRateZones(UserProfile.HR_ZONE_SPORT_RUNNING);
                var n = vlo.toNumber();
                if (z != null && z.size() > n) {
                    t = T_HR;
                    lo = z[n - 1];
                    hi = z[n];
                }
            }
        }
        if (t != T_NONE && hi <= 0) { hi = lo; }
        if (lo > hi) {
            var x = lo; lo = hi; hi = x;
        }
        // Le boîtier refuse un message entier si une cible est impossible (plus de 30 km/h ou de 250 bpm) : la
        // pause et l'arrêt du chrono n'arriveraient plus.
        if (t == T_SPEED) {
            if (lo < 0) { lo = 0; }
            if (lo > 3000) { lo = 3000; }
            if (hi > 3000) { hi = 3000; }
        } else if (t == T_HR && (lo <= 0 || hi > 250)) {
            t = T_NONE;
            lo = 0;
            hi = 0;
        }
        return [t, dt, lo, hi, dur];
    }

    function crc8(b, n) {
        var c = 0;
        for (var i = 0; i < n; i++) {
            c = c ^ b[i];
            for (var k = 0; k < 8; k++) {
                c = ((c & 0x80) != 0) ? (((c << 1) ^ 0x07) & 0xFF) : ((c << 1) & 0xFF);
            }
        }
        return c;
    }

    function put16(b, i, v) {
        b[i] = v & 0xFF;
        b[i + 1] = (v >> 8) & 0xFF;
    }

    function label(c) {
        if (c[0] == T_SPEED) {
            return (c[2] / 100.0).format("%.1f") + "-" + (c[3] / 100.0).format("%.1f") + " km/h";
        }
        if (c[0] == T_HR) {
            return _tHr + " " + c[2] + "-" + c[3];
        }
        return _tNoTarget;
    }

    function compute(info) {
        var cur = null;
        var nxt = null;
        _err = null;
        try {
            cur = Activity.getCurrentWorkoutStep();
            nxt = Activity.getNextWorkoutStep();
        } catch (e) {
            _err = e.getErrorMessage();
        }
        // Chrono illisible un instant : le dernier état connu. « 0 » (absent) arrêterait la bande.
        if (info != null && info.timerState != null) {
            _timer = info.timerState;
            _timerNull = 0;
        } else if (_timerNull < 10) {
            _timerNull++;
        } else {
            _timer = 0;   // illisible depuis 10 s : on ne prétend plus que le chrono tourne
        }
        var timer = _timer;
        var c = convert(cur);
        var n = convert(nxt);
        var active = (cur != null);
        var nextValid = (nxt != null);

        var key = active + "|" + c.toString() + "|" + (cur != null ? cur.name : "");
        if (active && !_prevKey.equals("") && (_stepDone || !key.equals(_prevKey))) {
            _index++;
        }
        _stepDone = false;
        if (!active) {
            _index = 0;
        }
        _prevKey = key;

        var b = new [20]b;
        // Message v3, 20 octets (une écriture simple est limitée à 20 octets) : voir CLAUDE.md.
        b[0] = 0x54;
        b[1] = 3;
        b[2] = _seq & 0xFF;
        b[3] = (active ? 1 : 0) | (nextValid ? 2 : 0) | ((timer & 0x0F) << 4);
        b[4] = _index & 0xFF;
        b[5] = (c[0] & 0x0F) | ((c[1] & 0x0F) << 4);
        put16(b, 6, c[2]);
        put16(b, 8, c[3]);
        put16(b, 10, c[4]);
        b[12] = (n[0] & 0x0F) | ((n[1] & 0x0F) << 4);
        put16(b, 13, n[2]);
        put16(b, 15, n[3]);
        put16(b, 17, n[4]);
        b[19] = crc8(b, 19);

        var sendKey = timer + "|" + _index + "|" + key + "|" + n.toString() + "|" + nextValid;
        _link.update(b, sendKey, System.getTimer());
        _seq = (_seq + 1) & 0xFF;
        _line2 = active ? ((_index + 1) + ": " + label(c)) : _tNoWorkout;
        if (_err != null) {
            _line2 = "exception " + _err;
        }
        return null;
    }

    function onUpdate(dc) {
        var bg = getBackgroundColor();
        var fg = (bg == Graphics.COLOR_BLACK) ? Graphics.COLOR_WHITE : Graphics.COLOR_BLACK;
        dc.setColor(fg, bg);
        dc.clear();
        var w = dc.getWidth();
        var h = dc.getHeight();
        var f = Graphics.FONT_XTINY;
        var lh = dc.getFontHeight(f);
        var y = (h - 3 * lh) / 2;
        // Charte Trotalink : bleu de l'icône une fois connecté, orange (point de l'icône) en cas
        // d'erreur, couleur du texte sinon. Teintes plus claires sur fond noir.
        var st = _link.state;
        var dark = (bg == Graphics.COLOR_BLACK);
        var c = fg;
        if (st.find("connecte") == 0) {
            c = dark ? 0x60A5FA : 0x2563EB;
        } else if (st.find("refuse") != null || st.find("faux") != null || st.find("ecriture") == 0) {
            c = dark ? 0xFB923C : 0xC2410C;
        }
        dc.setColor(c, Graphics.COLOR_TRANSPARENT);
        dc.drawText(w / 2, y, f, stateText(st), Graphics.TEXT_JUSTIFY_CENTER);
        dc.setColor(fg, Graphics.COLOR_TRANSPARENT);
        dc.drawText(w / 2, y + lh, f, _line2, Graphics.TEXT_JUSTIFY_CENTER);
        // 3e ligne : tapis non connecté (rouge : la bande ne partira pas), départ refusé alors que le tapis est
        // revenu (bleu : relancer le chrono), sinon le compteur d'envois.
        var tf = _link.tmFlags;
        var line3 = _tSent + " " + _link.sent;
        if (tf >= 0 && (tf & 1) != 0 && (tf & 2) == 0) {
            dc.setColor(dark ? 0xF87171 : 0xDC2626, Graphics.COLOR_TRANSPARENT);
            line3 = _tTmMissing;
        } else if (tf >= 0 && (tf & 1) != 0 && (tf & 4) != 0) {
            dc.setColor(dark ? 0x60A5FA : 0x2563EB, Graphics.COLOR_TRANSPARENT);
            line3 = _tTmRestart;
        }
        dc.drawText(w / 2, y + 2 * lh, f, line3, Graphics.TEXT_JUSTIFY_CENTER);
    }
}
