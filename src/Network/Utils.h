#pragma once
#include <utility>
#include <WinSock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")

#define MAGIC_NUMBER 0xABC
#define MAX_SAFE_PACKAGE_SENDING 3
#define TIME_BETWEEN_SAFE_PACKAGE_SENDING 3.0f

using u_int = unsigned int;
using u_int8 = unsigned char;

u_int crc32(const char* data, size_t length);

namespace Network
{
	struct Address
	{
		char ip[23];
		int port;

		Address(sockaddr_in& addr);

		sockaddr_in ToSockAddrIn() const;
	};
}

bool operator==(const Network::Address& a, const Network::Address& b);

bool operator==(const sockaddr_in& a, const sockaddr_in& b);