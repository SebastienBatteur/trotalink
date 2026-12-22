// Test (simulateur, monkeyc --unit-test) : même réponse que le relais (components/watchstep,
// test/test_sha256 : valeur calculée par Python hmac).
import Toybox.Lang;
import Toybox.StringUtil;
import Toybox.Test;

(:test)
function authTagMatchesRelay(logger as Test.Logger) as Boolean {
    var tag = authTag("tapis42", [1, 2, 3, 4, 5, 6, 7, 8]b);
    var hex = StringUtil.convertEncodedString(tag, {
        :fromRepresentation => StringUtil.REPRESENTATION_BYTE_ARRAY,
        :toRepresentation => StringUtil.REPRESENTATION_STRING_HEX
    });
    logger.debug("tag " + hex);
    return hex.equals("015ea5953c39df1c");
}

// Message d'identification 'I' : même vecteur que test/test_sha256 (test_watch_ident) :
// pièce 006-B4313-00, firmware 19.15, uniqueIdentifier « tapis-uid-test ».
(:test)
function identMessageMatchesRelay(logger as Test.Logger) as Boolean {
    var m = identMessage(identPart("006-B4313-00"), identFw([19, 15]), identHash("tapis-uid-test"));
    var hex = StringUtil.convertEncodedString(m, {
        :fromRepresentation => StringUtil.REPRESENTATION_BYTE_ARRAY,
        :toRepresentation => StringUtil.REPRESENTATION_STRING_HEX
    });
    logger.debug("ident " + hex);
    return hex.equals("490142343331337b073402ccec92f5035200000f");
}

(:test)
function identUnknownValues(logger as Test.Logger) as Boolean {
    var z = identHash(null);
    var ok = identPart(null).equals("00000") && identPart("006-b4313-00").equals("B4313") &&
             identPart("B4313").equals("00000") && identPart("006-B43#3-00").equals("00000") &&
             identFw(null) == 0 && identFw([19]) == 0 && identFw([9, 5]) == 905 && z.size() == 8;
    for (var i = 0; i < z.size(); i++) {
        ok = ok && z[i] == 0;
    }
    var m = identMessage("00000", 0, z);
    ok = ok && m.size() == 20 && m[19] == identCrc8(m, 19) && m[17] == 0 && m[18] == 0;
    logger.debug("inconnus " + ok);
    return ok;
}

// État du boîtier : même vecteur que test/test_link (test_watch_status).
(:test)
function statusFlagsMatchRelay(logger as Test.Logger) as Boolean {
    return statusFlags([0x53, 0x01, 0x0B, 0xBD]b) == 0x0B && statusFlags([0x53, 0x01, 0x0B, 0xBC]b) == -1 &&
           statusFlags([0x53, 0x01, 0x0B]b) == -1 && statusFlags(null) == -1;
}
