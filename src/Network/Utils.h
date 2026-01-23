#pragma once
#include <utility>
#include <string>

#include <WinSock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")

#include <windows.h>

#include <initguid.h>
#include <iphlpapi.h>
#include <iomanip>
#pragma comment(lib, "iphlpapi.lib")

#define MAGIC_NUMBER 0xABC
#define MAX_SAFE_PACKAGE_SENDING 5
#define TIME_BETWEEN_SAFE_PACKAGE_SENDING 0.5f
#define PACKAGE_HEADER_SIZE 21
#define PACKAGE_BODY_SIZE 1024
#define PACKAGE_SIZE PACKAGE_BODY_SIZE + PACKAGE_HEADER_SIZE
#define COPY_N_PROGRESS_SRC(dest, src, size) memcpy(dest, src, size); src += size;
#define COPY_N_PROGRESS_DEST(dest, src, size) memcpy(dest, src, size); dest += size;

using u_int = unsigned int;
using u_int8 = unsigned char;

[[nodiscard]] u_int Crc32(const char* _data, size_t _length);

[[nodiscard]] std::string GetMacAddress();

namespace Network
{
    struct Address
    {
        char ip[23];
        int port;

        Address() = default;

        Address(const std::string& _ip, int _port) : port(_port)
        {
            memcpy(ip, _ip.c_str(), sizeof(ip) - 1);
            ip[sizeof(ip) - 1] = '\0';
        }

        Address(sockaddr_in& _addr);

        [[nodiscard]] sockaddr_in ToSockAddrIn() const;
    };
}

bool operator==(const Network::Address& _a, const Network::Address& _b);

bool operator==(const sockaddr_in& _a, const sockaddr_in& _b);