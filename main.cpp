#include <iostream>
#include <thread>
#include <chrono>
#define HYDRO_ENABLE_SQLITE
#include "hydro/Full.h"
#include "hydro/test/Assertions.h"

using namespace hydro;

TEST(CryptoBase64Test)
{
    std::string original = "Hello, Hydro Library!";
    std::string encoded = crypto::Base64Encode(original);
    CHECK_EQ(encoded, "SGVsbG8sIEh5ZHJvIExpYnJhcnkh");
    
    std::string decoded = crypto::Base64Decode(encoded);
    CHECK_EQ(decoded, original);
}

TEST(CryptoMd5Test)
{
    std::string original = "hydro";
    std::string hash = crypto::Md5(original);
    std::cout << "Computed MD5: " << hash << std::endl;
    CHECK_EQ(hash, "904fa0d9bfac311f6f5f7166d993ca5f");
}

TEST(CryptoSha256Test)
{
    std::string original = "hydro";
    std::string hash = crypto::Sha256(original);
    CHECK_EQ(hash, "d926c30a7d873c4b897c90a016f8603e9f2758ff82830e0805e86ac72a49537e");
}

TEST(SqliteDbTest)
{
    db::SqliteDb db(":memory:");
    
    db.Execute("CREATE TABLE users (id INTEGER PRIMARY KEY, name TEXT, score REAL);");
    
    auto stmt = db.Prepare("INSERT INTO users (name, score) VALUES (?, ?);");
    stmt.Bind(1, "Alice");
    stmt.Bind(2, 95.5);
    stmt.Step();
    
    stmt.Reset();
    stmt.ClearBindings();
    stmt.Bind(1, "Bob");
    stmt.Bind(2, 88.0);
    stmt.Step();
    
    auto query = db.Prepare("SELECT name, score FROM users ORDER BY id;");

    CHECK(query.Step());
    CHECK_EQ(query.ColumnText(0), "Alice");
    CHECK_NEAR(query.ColumnDouble(1), 95.5, 0.001);
    
    CHECK(query.Step());
    CHECK_EQ(query.ColumnText(0), "Bob");
    CHECK_NEAR(query.ColumnDouble(1), 88.0, 0.001);
    
    CHECK(!query.Step());
}

TEST(HttpServerClientTest)
{
    uint16_t port = 8080;
    http::HttpServer server(port, 2);
    
    server.Get("/hello", [](const http::Request& req)
    {
        http::Response res;
        res.Status = 200;
        res.StatusMessage = "OK";
        res.Headers.push_back({"Content-Type", "text/plain"});
        res.Body = "Hello from server!";
        return res;
    });
    
    server.Post("/echo", [](const http::Request& req)
    {
        http::Response res;
        res.Status = 200;
        res.StatusMessage = "OK";
        res.Headers.push_back({"Content-Type", "text/plain"});
        res.Body = req.Body;
        return res;
    });
    
    server.Start();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    http::HttpClient client;
    http::Request reqGet;
    reqGet.Method = "GET";
    reqGet.Path = "/hello";
    
    http::Response resGet = client.Send(reqGet, "127.0.0.1", port);
    CHECK_EQ(resGet.Status, 200);
    CHECK_EQ(resGet.Body, "Hello from server!");
    CHECK_EQ(resGet.GetHeader("Content-Type"), "text/plain");
    
    http::Request reqPost;
    reqPost.Method = "POST";
    reqPost.Path = "/echo";
    reqPost.Body = "Test message body";
    reqPost.Headers.push_back({"Content-Type", "text/plain"});
    
    http::Response resPost = client.Send(reqPost, "127.0.0.1", port);
    CHECK_EQ(resPost.Status, 200);
    CHECK_EQ(resPost.Body, "Test message body");
    
    server.Stop();
}

int main()
{
    auto result = testlib::RunAll();
    return testlib::Report(result);
}
