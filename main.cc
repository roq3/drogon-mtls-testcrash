#include <drogon/drogon.h>
using namespace drogon;

int main() {
    app().registerHandler("/test",
        [](const HttpRequestPtr&, std::function<void(const HttpResponsePtr&)>&& callback) {
            auto resp = HttpResponse::newHttpResponse();
            resp->setBody("OK");
            callback(resp);
        });

    app().registerHandler("/health",
        [](const HttpRequestPtr&, std::function<void(const HttpResponsePtr&)>&& callback) {
            auto resp = HttpResponse::newHttpResponse();
            resp->setBody("Server is running");
            callback(resp);
        });

    std::vector<std::pair<std::string, std::string>> ssl_config = {
        {"VerifyMode", "Require"},
        {"ClientCAFile", "/tmp/mtls_certs/ca.pem"}
    };

    app().setSSLFiles("/tmp/mtls_certs/server-cert.pem", "/tmp/mtls_certs/server-key.pem");
    app().addListener("0.0.0.0", 8443, true, "", "", false, ssl_config);
    app().addListener("0.0.0.0", 8080, false);  // HTTP listener for health check

    app().run();
    return 0;
}
