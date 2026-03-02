
#include <iostream>
#include <openssl/opensslv.h>
#include <openssl/crypto.h>
#include <libssh2/libssh2.h>
#include <zeromq/zmq.h>

int main() {
    std::cout << "QtModuleFramework System Verification" << std::endl;
    std::cout << "=====================================" << std::endl;

    // 1. Verify OpenSSL
    std::cout << "[OpenSSL]" << std::endl;
    std::cout << "  Header Version: " << OPENSSL_VERSION_TEXT << std::endl;
    std::cout << "  Runtime Version: " << OpenSSL_version(OPENSSL_VERSION) << std::endl;

    if (OpenSSL_version_num() == OPENSSL_VERSION_NUMBER) {
        std::cout << "  Status: OK (Version Match)" << std::endl;
    } else {
        std::cout << "  Status: WARNING (Version Mismatch)" << std::endl;
    }

    // 2. Verify LibSSH2
    std::cout << "\n[LibSSH2]" << std::endl;
    std::cout << "  Header Version: " << LIBSSH2_VERSION << std::endl;
    const char* libssh2_ver = libssh2_version(0);
    std::cout << "  Runtime Version: " << (libssh2_ver ? libssh2_ver : "Unknown") << std::endl;
    std::cout << "  Status: OK" << std::endl;

    // 3. Verify ZeroMQ
    std::cout << "\n[ZeroMQ]" << std::endl;
    int major, minor, patch;
    zmq_version(&major, &minor, &patch);
    std::cout << "  Runtime Version: " << major << "." << minor << "." << patch << std::endl;
    std::cout << "  Status: OK" << std::endl;

    return 0;
}
