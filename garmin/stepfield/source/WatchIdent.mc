// SPDX-License-Identifier: AGPL-3.0-or-later
// Message d'identification de la montre (spécification d'essai, § 5.2 ; même format que
// components/watchstep, ws_ident_*), écrit une fois par connexion sur 7a1b0004-…, après
// l'authentification si un code montre est réglé. 20 octets :
// 'I', version 1, partie centrale du numéro de pièce (« 006-B4313-00 » → « B4313 », « 00000 » si
// inconnue), firmware u16 LE (majeur × 100 + mineur), 8 premiers octets de
// SHA-256(uniqueIdentifier), 2 octets réservés (0), CRC-8 (poly 0x07) des octets 0 à 18.
// L'uniqueIdentifier brut ne quitte jamais la montre.
import Toybox.Cryptography;
import Toybox.Lang;
import Toybox.StringUtil;
import Toybox.System;

function identCrc8(b as ByteArray, n as Number) as Number {
    var c = 0;
    for (var i = 0; i < n; i++) {
        c = c ^ b[i];
        for (var k = 0; k < 8; k++) {
            c = ((c & 0x80) != 0) ? (((c << 1) ^ 0x07) & 0xFF) : ((c << 1) & 0xFF);
        }
    }
    return c;
}

// « 006-B4313-00 » → « B4313 » ; « 00000 » si le format n'est pas reconnu.
function identPart(pn) as String {
    if (!(pn instanceof String) || pn.length() != 12) {
        return "00000";
    }
    var mid = pn.substring(4, 9).toUpper();
    var ok = pn.substring(3, 4).equals("-") && pn.substring(9, 10).equals("-");
    var a = mid.toCharArray();
    for (var i = 0; i < a.size() && ok; i++) {
        var c = a[i].toNumber();
        ok = (c >= 48 && c <= 57) || (c >= 65 && c <= 90);
    }
    return ok ? mid : "00000";
}

// [majeur, mineur] → majeur × 100 + mineur (0 si inconnu).
function identFw(v) as Number {
    if (!(v instanceof Array) || v.size() < 2) {
        return 0;
    }
    var maj = v[0], min = v[1];
    if (!(maj instanceof Number) || !(min instanceof Number) || maj < 0 || maj > 655 || min < 0 || min > 99) {
        return 0;
    }
    return maj * 100 + min;
}

// 8 premiers octets de SHA-256(uid), ou 8 zéros si l'identifiant est absent.
function identHash(uid) as ByteArray {
    if (!(uid instanceof String) || uid.length() == 0) {
        return new [8]b;
    }
    var bytes = StringUtil.convertEncodedString(uid, {
        :fromRepresentation => StringUtil.REPRESENTATION_STRING_PLAIN_TEXT,
        :toRepresentation => StringUtil.REPRESENTATION_BYTE_ARRAY
    }) as ByteArray;
    var h = new Cryptography.Hash({ :algorithm => Cryptography.HASH_SHA256 });
    h.update(bytes);
    return h.digest().slice(0, 8);
}

function identMessage(part as String, fw as Number, hash as ByteArray) as ByteArray {
    var b = new [20]b;
    b[0] = 0x49;   // 'I'
    b[1] = 1;
    var p = part.toCharArray();
    for (var i = 0; i < 5; i++) {
        b[2 + i] = p[i].toNumber();
    }
    b[7] = fw & 0xFF;
    b[8] = (fw >> 8) & 0xFF;
    for (var i = 0; i < 8; i++) {
        b[9 + i] = hash[i];
    }
    b[19] = identCrc8(b, 19);
    return b;
}

// Message de cette montre. partNumber n'existe qu'à partir d'un certain niveau d'API : « 00000 »
// sinon (la page demande alors le modèle).
function watchIdent() as ByteArray {
    var ds = System.getDeviceSettings();
    var pn = null;
    if (ds has :partNumber) {
        pn = ds.partNumber;
    }
    var fw = null;
    if (ds has :firmwareVersion) {
        fw = ds.firmwareVersion;
    }
    var uid = null;
    if (ds has :uniqueIdentifier) {
        uid = ds.uniqueIdentifier;
    }
    return identMessage(identPart(pn), identFw(fw), identHash(uid));
}
