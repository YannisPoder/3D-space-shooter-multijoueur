#include "pch.h"
#include <iostream>
#include <WinSock2.h>
#include <ws2tcpip.h>
#include <queue>
#include <conio.h>
#include <string>
#pragma comment(lib, "Ws2_32.lib")

class ByteArray
{
public :
	ByteArray()
	{
		_data = nullptr;
		_capacity = 0;
		_size = 0;
		_overCapacity = false;
	}

	ByteArray(u_int capacity, bool overCapacity = false)
	{
		_data = new char[capacity];
		_capacity = capacity;
		_overCapacity = overCapacity;
		_size = 0;
	}

	template<typename T>
	bool writeBack(T& value, u_int size = sizeof(T))
	{
		int newSize = _size + size;
		if (newSize > _capacity)
		{
			if (_overCapacity == false)
				return false;

			_capacity = newSize;
			char* newData = new char[_capacity];
			memcpy(newData, _data, _size);
			if (_data != nullptr)
				free(_data);
			_data = newData;
		}

		memcpy(_data + _size, &value, size);
		_size = newSize;
		return true;
	}

	template<typename T>
	bool writeFront(T& value, u_int size = sizeof(T))
	{
		int newSize = _size + size;
		if (newSize > _capacity)
		{
			if (_overCapacity == false)
				return false;

			_capacity = newSize;
		}

		char* newData = new char[_capacity];
		memcpy(newData, &value, size);
		memcpy(newData + size, _data, _size);
		if (_data != nullptr)
			free(_data);

		_data = newData;
		_size = newSize;
		return true;
	}

	void shrinkToFit()
	{
		if (_capacity == _size)
			return;

		_capacity = _size;
		char* newData = new char[_size];
		memcpy(newData, _data, _size);
		if (_data != nullptr)
			free(_data);
		_data = newData;
	}

	void reserve(u_int capacity)
	{
		_capacity = capacity;
		char* newData = new char[_capacity];

		memcpy(newData, _data, _size);
		if (_data != nullptr)
			free(_data);
		_data = newData;
	}

	u_int size()
	{
		return _size;
	}

	u_int capacity()
	{
		return _capacity;
	}

	char* data()
	{
		return _data;
	}

private :
	char* _data;
	u_int _size;
	u_int _capacity;
	bool _overCapacity;
};

class Package
{
public :
	struct PackageHeader
	{
		u_int magicNumber;
		u_int checksum = 0;
		u_int clientID = 0;
		u_int packageID = ++ID;
		byte flags = 0;
		u_int size = 0;

	private :
		static inline u_int ID = 0;
	};

	Package()
	{
		_data = ByteArray(1024);
	}

	void writeHeader(u_int clientID, byte flags)
	{
		_header.clientID = clientID;
		_header.flags = flags;
	}

	template<typename T>
	void writeBody(T& value, u_int size = sizeof(T))
	{
		_data.writeBack(value, size);
	}

	u_int size() { return _data.size(); }

	char* data() { return _data.data(); }

private :
	PackageHeader _header;
	ByteArray _data;
};

struct ReceiveQueue
{
	SOCKET socket;
	std::queue<std::pair<sockaddr_in, char*>> receiveQueue;
	LPCRITICAL_SECTION cs;

	ReceiveQueue()
	{
		socket = INVALID_SOCKET;
		cs = nullptr;
	}
};

DWORD WINAPI Receive(LPVOID ptr)
{
	ReceiveQueue* newPtr = (ReceiveQueue*)ptr;

	char* receive = new char[1024];
	while (true)
	{
		sockaddr_in recvAddr;
		int len = sizeof(recvAddr);
		int size = recvfrom(newPtr->socket, receive, 1024, 0, (sockaddr*)&recvAddr, &len);
		if (size > 0)
		{
			EnterCriticalSection(newPtr->cs);
			newPtr->receiveQueue.push(std::pair<sockaddr_in, char*>(recvAddr, receive));
			LeaveCriticalSection(newPtr->cs);

			receive = new char[1024];
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

int main()
{
	Sleep(1000);
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);

	SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s == INVALID_SOCKET)
	{
		std::cout << "Error while creating socket : " << WSAGetLastError() << std::endl;
		return 0;
	}

	sockaddr_in sendAddr;
	if (inet_pton(AF_INET, "10.10.137.11", &sendAddr.sin_addr) <= 0)
		return false;
	sendAddr.sin_family = AF_INET;
	sendAddr.sin_port = htons(1888);

	CRITICAL_SECTION cs;
	InitializeCriticalSection(&cs);

	ReceiveQueue context;
	context.socket = s;
	context.cs = &cs;

	HANDLE thread = CreateThread(
		nullptr,
		0,
		Receive,
		&context,
		CREATE_SUSPENDED,
		nullptr
	);

	if (thread == NULL)
		ExitProcess(1);

	ResumeThread(thread);

	while (true)
	{
		std::string buffer;
		std::getline(std::cin, buffer);
		if (sendto(s, buffer.c_str(), strlen(buffer.c_str()) + 1, 0, (sockaddr*)&sendAddr, sizeof(sendAddr)) != strlen(buffer.c_str()) + 1)
			return false;
	}

	closesocket(s);
	WSACleanup();

	return 0;
}