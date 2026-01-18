# mTLS Crash Test for Drogon

This project demonstrates a crash in Drogon when using mTLS (mutual TLS) with `VerifyMode` set to `Require` without `ClientCAFile` in OpenSSL 3.0.13.

## Problem Description

When Drogon is configured with mTLS and `VerifyMode = Require` but no `ClientCAFile` is specified in the SSL configuration commands, the server crashes during TLS handshake when a client connects with a certificate.

**Symptoms:**
- Server starts successfully
- HTTP requests work fine
- mTLS requests result in `curl: (52) Empty reply from server`
- HTTPS listener becomes unresponsive for mTLS connections
- Process may become zombie or crash

**Root Cause:**
In OpenSSL 3.0.13, `SSL_CONF_cmd` fails when `VerifyMode` is set to `Require` without a proper CA file for client certificate verification. Drogon's `ListenerManager.cc` passes SSL configuration commands directly to `setConfCmds()` without extracting and handling `ClientCAFile` separately.

## Environment Setup

### Using Docker (Recommended)

1. Build the Docker image:
```bash
docker build -t mtls-test .
```

2. Run the container:
```bash
docker run -d --name mtls-test-container -p 8443:8443 -p 8080:8080 mtls-test
```

3. Enter the container:
```bash
docker exec -it mtls-test-container bash
```

4. Run the test:
```bash
cd /workspace/mtls_test/build
./mtls_test
```

### Manual Setup

1. Install dependencies:
```bash
# Ubuntu/Debian
sudo apt update
sudo apt install -y cmake g++ libjsoncpp-dev libssl-dev libuuid1 zlib1g-dev libbrotli-dev

# macOS with Homebrew
brew install cmake jsoncpp openssl uuid zlib brotli
```

2. Build Drogon:
```bash
cd /path/to/drogon
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
sudo make install
```

3. Build the test:
```bash
cd mtls_test
mkdir build && cd build
cmake ..
make
```

## Testing the Crash

1. Start the server:
```bash
./mtls_test
```

2. Test HTTP health check (should work):
```bash
curl http://localhost:8080/health
# Response: Server is running
```

3. Test mTLS (will crash):
```bash
curl -k --cert /tmp/mtls_certs/client-cert.pem --key /tmp/mtls_certs/client-key.pem https://localhost:8443/test
# Response: curl: (52) Empty reply from server
```

## The Fix

The issue is in `drogon/lib/src/ListenerManager.cc`. The SSL configuration commands are passed directly to `setConfCmds()`, but `ClientCAFile` needs to be extracted and handled separately.

**Fixed code (around line 145-155):**

```cpp
auto cmds = sslConfCmds;
std::copy(listener.sslConfCmds_.begin(),
          listener.sslConfCmds_.end(),
          std::back_inserter(cmds));

// Extract ClientCAFile from cmds to avoid crash in OpenSSL 3.0.13
std::string caFile;
auto it = std::find_if(cmds.begin(), cmds.end(),
    [](const std::pair<std::string, std::string>& p) {
        return p.first == "ClientCAFile";
    });
if (it != cmds.end()) {
    caFile = it->second;
    cmds.erase(it);
}

auto policy = trantor::TLSPolicy::defaultServerPolicy(cert, key);
if (!caFile.empty()) {
    policy->setCaPath(caFile);
}
policy->setConfCmds(cmds).setUseOldTLS(listener.useOldTLS_);
```

**Key changes:**
1. Extract `ClientCAFile` from the commands list before calling `setConfCmds()`
2. Use `setCaPath()` to set the CA file path separately
3. Remove `ClientCAFile` from cmds to prevent OpenSSL crash

## Verification

After applying the fix:

1. Rebuild Drogon
2. Rebuild and run the test
3. mTLS requests should return "OK" instead of crashing

## Files

- `main.cc`: Test application with mTLS configuration
- `Dockerfile`: Docker environment for testing
- `CMakeLists.txt`: Build configuration
- `/tmp/mtls_certs/`: Generated certificates for testing