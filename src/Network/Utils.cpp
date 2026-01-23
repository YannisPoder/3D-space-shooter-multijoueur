#include "Utils.h"
#include <sstream>

std::string GetMacAddress()
{
	IP_ADAPTER_INFO adapterInfo[16];
	DWORD bufferSize = sizeof(adapterInfo);

	if (GetAdaptersInfo(adapterInfo, &bufferSize) != ERROR_SUCCESS)
		return "";

	PIP_ADAPTER_INFO adapter = adapterInfo;

	std::stringstream stream;
	for (int i = 0; i < adapter->AddressLength; ++i)
	{
		stream << std::hex << std::setfill('0') << std::setw(2) << (int)adapter->Address[i];
		stream << ":";
	}

	return stream.str();
}


u_int Crc32(const char* data, size_t length)
{
	static u_int table[256];
	static bool initialized = false;

	if (!initialized)
	{
		for (u_int i = 0; i < 256; i++)
		{
			u_int crc = i;
			for (int j = 0; j < 8; j++)
				crc = (crc >> 1) ^ (0xEDB88320 & (-(int)(crc & 1)));
			table[i] = crc;
		}
		initialized = true;
	}

	u_int crc = 0xFFFFFFFF;
	for (size_t i = 0; i < length; i++)
		crc = (crc >> 8) ^ table[(crc ^ (u_int8)data[i]) & 0xFF];

	return crc ^ 0xFFFFFFFF;
}

Network::Address::Address(sockaddr_in& addr)
{
	inet_ntop(AF_INET, &addr.sin_addr, ip, INET_ADDRSTRLEN);
	port = htons(addr.sin_port);
}

sockaddr_in Network::Address::ToSockAddrIn() const
{
	sockaddr_in addr;
	inet_pton(AF_INET, ip, &addr.sin_addr);
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	return addr;
}

bool operator==(const Network::Address& a, const Network::Address& b)
{
	return strcmp(a.ip, b.ip) == 0;
}

bool operator==(const sockaddr_in& a, const sockaddr_in& b)
{
	return a.sin_addr.s_addr == b.sin_addr.s_addr;
}