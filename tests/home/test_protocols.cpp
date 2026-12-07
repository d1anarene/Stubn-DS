// SHA-256, digest authentication, JSON and HTTP for Stubn Home.

#include <string>

#include "http.hpp"
#include "json.hpp"
#include "sha256.hpp"
#include "test.hpp"

using namespace home;

TEST(sha256_matches_fips_vectors) {
    CHECK_EQ(Sha256::hex("abc"),
             std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    CHECK_EQ(Sha256::hex(""),
             std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    CHECK_EQ(Sha256::hex("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"),
             std::string("248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
    CHECK_EQ(Sha256::hex(std::string(1000000, 'a')),
             std::string("cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"));
}

TEST(digest_matches_rfc7616_example) {
    const DigestChallenge ch = parseDigestChallenge(
        "Digest realm=\"http-auth@example.org\", qop=\"auth, auth-int\", algorithm=SHA-256, "
        "nonce=\"7ypf/xlj9XXwfDPEoM4URrv/xwf94BcCAzFZH4GiTo0v\", "
        "opaque=\"FQhe/qaU925kfnzjCev0ciny7QMkPqMAFRtzCUYo5tdS\"");
    CHECK(ch.valid());
    CHECK(ch.qopAuth);
    CHECK_EQ(ch.algorithm, std::string("SHA-256"));
    const std::string auth =
        digestAuthorization(ch, "Mufasa", "Circle of Life", "GET", "/dir/index.html",
                            "f2/wE4q74E6zIJEtWaHKaf5wv/H5QzzpXusqGemxURZJ", 1);
    CHECK(auth.find(
              "response=\"753927fa0e85d155564e2e272a28d1802ca10daf4496794697cf8db5856cb6c1\"") !=
          std::string::npos);
    CHECK(auth.find("nc=00000001") != std::string::npos);
    CHECK(auth.find("opaque=\"FQhe") != std::string::npos);
    CHECK(!parseDigestChallenge("Basic realm=\"x\"").valid());
}

TEST(json_finds_values_by_path) {
    const std::string doc = R"({"entity_id":"light.stube","state":"on","attributes":{
        "friendly_name":"Stube \"Decke\" \u00e4\ud83d\ude00","brightness":128,"list":[1,{"a":2}],
        "unit_of_measurement":"\u00b0C","x":null},"output":false,"apower":12.5})";
    CHECK_EQ(json::string(doc, "state").value_or(""), std::string("on"));
    CHECK_EQ(json::string(doc, "attributes.friendly_name").value_or(""),
             std::string("Stube \"Decke\" \xC3\xA4\xF0\x9F\x98\x80"));
    CHECK_EQ(json::string(doc, "attributes.unit_of_measurement").value_or(""),
             std::string("\xC2\xB0"
                         "C"));
    CHECK_EQ(json::integer(doc, "attributes.brightness").value_or(-1), 128);
    CHECK_EQ(json::boolean(doc, "output").value_or(true), false);
    CHECK_EQ(json::number(doc, "apower").value_or(""), std::string("12.5"));
    CHECK_EQ(json::integer(doc, "apower").value_or(-1), 12);
    CHECK(!json::find(doc, "attributes.missing"));
    CHECK(!json::string(doc, "attributes.brightness"));
    CHECK(!json::find("{\"a\":", "a"));
    CHECK(!json::find("[1,2]", "a"));
    std::string deep;
    for (int i = 0; i < 100; ++i) deep += "[";
    CHECK(!json::find("{\"a\":" + deep + "}", "b"));
    CHECK_EQ(json::quote("a\"b\\c\n\x01"), std::string("\"a\\\"b\\\\c\\n\\u0001\""));
}

TEST(http_request_has_the_needed_headers) {
    http::Request r;
    r.method = "POST";
    r.host = "192.168.1.10";
    r.port = 8123;
    r.path = "/api/services/light/turn_on";
    r.authorization = "Bearer abc";
    r.body = "{\"entity_id\":\"light.stube\"}";
    const std::string s = r.serialize();
    CHECK(s.rfind("POST /api/services/light/turn_on HTTP/1.1\r\nHost: 192.168.1.10:8123\r\n", 0) ==
          0);
    CHECK(s.find("Authorization: Bearer abc\r\n") != std::string::npos);
    CHECK(s.find("Content-Length: 27\r\n") != std::string::npos);
    CHECK(s.find("Connection: close\r\n") != std::string::npos);
    CHECK(s.size() >= 27 && s.substr(s.size() - 27) == r.body);
}

TEST(http_response_with_length_in_pieces) {
    const std::string raw =
        "HTTP/1.1 200 OK\r\ncontent-length: 11\r\nWWW-Authenticate: Digest "
        "realm=\"r\"\r\n\r\nhello world";
    http::Response r;
    for (char c : raw) r.feed(std::string_view(&c, 1));
    CHECK_EQ(r.state(), http::Response::State::Done);
    CHECK_EQ(r.status(), 200);
    CHECK_EQ(r.body(), std::string("hello world"));
    CHECK_EQ(std::string(r.header("www-authenticate")), std::string("Digest realm=\"r\""));
}

TEST(http_response_chunked_and_close_delimited) {
    http::Response c;
    c.feed("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhel");
    CHECK_EQ(c.state(), http::Response::State::Body);
    c.feed("lo\r\n6;ext=1\r\n world\r\n0\r\n\r\n");
    CHECK_EQ(c.state(), http::Response::State::Done);
    CHECK_EQ(c.body(), std::string("hello world"));

    http::Response u;
    u.feed("HTTP/1.0 200 OK\r\n\r\nuntil close");
    CHECK_EQ(u.state(), http::Response::State::Body);
    CHECK_EQ(u.closed(), http::Response::State::Done);
    CHECK_EQ(u.body(), std::string("until close"));

    http::Response cut;
    cut.feed("HTTP/1.1 200 OK\r\nContent-Length: 50\r\n\r\nshort");
    CHECK_EQ(cut.closed(), http::Response::State::Bad);

    http::Response bad;
    bad.feed("SSH-2.0-OpenSSH\r\n\r\n");
    CHECK_EQ(bad.state(), http::Response::State::Bad);
    http::Response huge;
    huge.feed("HTTP/1.1 200 OK\r\nContent-Length: 99999999\r\n\r\n");
    CHECK_EQ(huge.state(), http::Response::State::Bad);
    http::Response badChunk;
    badChunk.feed("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\n");
    CHECK_EQ(badChunk.state(), http::Response::State::Bad);
}

TEST_MAIN()
