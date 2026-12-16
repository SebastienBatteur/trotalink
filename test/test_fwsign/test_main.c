#include <stdio.h>
#include <string.h>
#include <unity.h>
#include "fwsign.h"

void setUp(void) {}
void tearDown(void) {}
// Bloc 0 du secteur de signature d'une image sign�e par espsecure (cl� de test jetable).
static const char *BLOCK_HEX =
    "e70200008324f111390318f837758906660e3ce904c46a4208be54202eb22faa98a34e7413036c7780f8ba6488f42bbc"
    "a1f916a07ed87d27863e7d73d0fd60293ac9b5cd7f1ac961c35564e7758ca678842f9e845e247c299e8d34b3e66a522f"
    "871a661b8885a768064cd237208beaf79e504bd848bfd4c48e4fa95f22e57cc4474392e6698519b37b1761b6eab6ced9"
    "fdd428d367c094ce4d5ee76136fb0a5e837c00f48d8ac372466058f950b54f8ebbf0d54e09198452df731d43f1395476"
    "db0c458d4d9221933eab8cf1f4eba94d16c37e21302543be94f1de74f215c152cde8f9ddc8a494fa18aa1feebc7ef288"
    "237a892a5fe6c76b3c14ef05049250d051b3664265ca158af7cccf24cd7c704f2740f5d494e33839a4bdf891ac936bc8"
    "e1865c390fc319cde01c449cd642a7896f1fb9dfa4fc12b90e928494f4dc1fa82bf9f71dcc078e6c77288462076f8ab1"
    "92d9c0ae85c0f8abad2c4f9727a6a504c7c0fb4c33fc75bd586a83147887ef0b45d2bfae7fba6f4f41a2b653809522b7"
    "d96c3de99fec9e7212f4727155d8298f3b7ce565f785e85e34f1584e09521207098e2cf001000100901ba6ef8531d577"
    "265467dceadca1fcdbb86a72c6739b7f690887637de5d5e7a1d8ef0715660eb2327090c53fb63f8817924a4ab9a86185"
    "4ed405b8a8fc149dd39554de1e7df8ba0aa687124ecfb8e5d8ead589fa35afb2acc447764411bcda9ca2ea48a7f12ea6"
    "77bb0da0ac06259fbf5347e3d3bf6a60770b687d7f9dd3d6797c2e80f3eced94ae7c8d493628e12f11f9b0eb23e964f7"
    "e44ff698c152e1233833b59ebbc77dbf81487222378826a58552e02c1b30b37bbdaf68e1f75f81be9cc1a93f99c93aae"
    "a11c9c184caf7ce1552bdd807babaf565422f85b3be9f230057bb6fae814f881ec460bc545c108bc08cd7b60c2bd030c"
    "8d82fa3444fd950d4387321586f9c1e63f0b699c4930951c30060923e657c7b625d03fdcab50da5b069453dbd5b87f88"
    "c6648bbd626f3e4210241b427134da7a263e25b644249bad5f8291ca3db523a73f83e89775e8095eab6db451e747aa5e"
    "f6e04111b2d985f576105e6ca4a9966344d6bee0049db0e8be0a8a357915f616f3a5e310ee04aeaae5c0011db648b50c"
    "44dcc7cb183016cf424bbbc43b6d5a6b6ca680e7b3ccaae3f9fef85b676b851ef7a5e0d3d3d9510d52625d44fd60e77a"
    "cc9bdf857ab89e14c3ae997ca3a5f6b2d2a45eafc9d34c36980c9ffdf3d3e622b8488edc80ced30335168022ee883f59"
    "45d1229c358d5c778b9b8a6779e86b996f23348ba4ff8426d0c8d30a9dee8755e13de089b8e7ce24ec5a254de2debf52"
    "1120670ea724a0743d2f717ff4ff3439b1674cccd1b3551ca1fbc3928ca159416250268232e4720f127e05632f2fe552"
    "5141802445bbb6bd76061bc99543a3c8e5414d69d718375b3c9759e8b2487d739be5803ab7fac3e552c9808c892d238c"
    "8ae3ad8ddda1639c78c3c2052f587273a78234578defceb1381108e7a5919e189ae1c18b9258cd2bfa0e71345f223c15"
    "f171cf7978e4d65c39670586dbe52efe6337817586938d5addbdbf7a809e3511d2e740997b438ebab5a9f36a5d1ca3d0"
    "fbf2cda8e9b76dfd12fd3161dd2b34b53695303a5fed7006aba31b221297c00bfc52bd320e1e398e72e9a3befac5476d"
    "00000000000000000000000000000000"
    ;

static uint8_t sector[FWS_SECTOR];

static void load(void)
{
    memset(sector, 0xFF, sizeof sector);
    for (int i = 0; i < FWS_BLOCK_LEN; i++) {
        unsigned v;
        sscanf(BLOCK_HEX + 2 * i, "%2x", &v);
        sector[i] = (uint8_t)v;
    }
}

static void hex(const uint8_t *b, int n, char *out)
{
    for (int i = 0; i < n; i++) sprintf(out + 2 * i, "%02x", b[i]);
}

// Bloc réel : forme, CRC, empreinte de la clé égale à « espsecure digest-sbv2-public-key ».
static void test_real_block(void)
{
    load();
    const uint8_t *dg, *key, *sig;
    TEST_ASSERT_TRUE(fws_block(sector, 0, &dg, &key, &sig));
    TEST_ASSERT_EQUAL_PTR(sector + 4, dg);
    TEST_ASSERT_EQUAL_PTR(sector + 36, key);
    TEST_ASSERT_EQUAL_PTR(sector + 36 + FWS_KEY_STRUCT_LEN, sig);
    uint8_t kd[32];
    char h[65];
    fws_key_digest(key, kd);
    hex(kd, 32, h);
    TEST_ASSERT_EQUAL_STRING("d7ac9288ba642ce2b862f332aa8f67102f96a2cd79d0acb7623e84fd73087081", h);
    // e = 65537 (petit-boutiste après n)
    TEST_ASSERT_EQUAL_UINT8(0x01, key[384]);
    TEST_ASSERT_EQUAL_UINT8(0x00, key[385]);
    TEST_ASSERT_EQUAL_UINT8(0x01, key[386]);
    // Blocs 1 et 2 vides (0xFF) : absents.
    TEST_ASSERT_FALSE(fws_block(sector, 1, &dg, &key, &sig));
    TEST_ASSERT_FALSE(fws_block(sector, 2, &dg, &key, &sig));
    TEST_ASSERT_FALSE(fws_block(sector, 3, &dg, &key, &sig));
}

static void test_damaged_block(void)
{
    const uint8_t *dg, *key, *sig;
    load();
    sector[100] ^= 1;   // dans la clé : CRC faux
    TEST_ASSERT_FALSE(fws_block(sector, 0, &dg, &key, &sig));
    load();
    sector[0] = 0xE6;   // magie
    TEST_ASSERT_FALSE(fws_block(sector, 0, &dg, &key, &sig));
    load();
    sector[1] = 0x01;   // version du schéma
    TEST_ASSERT_FALSE(fws_block(sector, 0, &dg, &key, &sig));
}

static void test_versions(void)
{
    uint32_t v;
    TEST_ASSERT_TRUE(fws_parse_version("v1.2.3", &v));
    TEST_ASSERT_EQUAL_UINT32(1002003, v);
    TEST_ASSERT_TRUE(fws_parse_version("v0.10.0-4-gabc1234-dirty", &v));
    TEST_ASSERT_EQUAL_UINT32(10000, v);
    TEST_ASSERT_FALSE(fws_parse_version("abc1234-dirty", &v));
    TEST_ASSERT_FALSE(fws_parse_version("v1.2", &v));
    TEST_ASSERT_FALSE(fws_parse_version("", &v));
    TEST_ASSERT_FALSE(fws_parse_version(NULL, &v));

    TEST_ASSERT_TRUE(fws_version_older("v1.2.3", "v1.3.0"));
    TEST_ASSERT_TRUE(fws_version_older("v1.9.9", "v2.0.0-1-gabc"));
    TEST_ASSERT_FALSE(fws_version_older("v1.3.0", "v1.3.0"));         // réinstaller : permis
    TEST_ASSERT_FALSE(fws_version_older("v1.3.0-2-gabc", "v1.3.0"));  // même numéro
    TEST_ASSERT_FALSE(fws_version_older("v1.4.0", "v1.3.0"));
    TEST_ASSERT_FALSE(fws_version_older("abc1234", "v1.3.0"));        // développement : pas comparé
    TEST_ASSERT_FALSE(fws_version_older("v1.0.0", "abc1234-dirty"));
}

static void test_trusted_list(void)
{
    TEST_ASSERT_TRUE(fws_trusted_count() >= 0);
    for (int i = 0; i < fws_trusted_count(); i++) TEST_ASSERT_NOT_NULL(fws_trusted(i));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_real_block);
    RUN_TEST(test_damaged_block);
    RUN_TEST(test_versions);
    RUN_TEST(test_trusted_list);
    return UNITY_END();
}
