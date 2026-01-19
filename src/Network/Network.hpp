#pragma once
#include <WinSock2.h>
#include <ws2tcpip.h>
#include <queue>
#include <unordered_map>
#pragma comment(lib, "Ws2_32.lib")

#define MAGIC_NUMBER 0xABC

uint32_t crc32(const char* data, size_t length)
{
	static uint32_t table[256];
	static bool initialized = false;

	if (!initialized)
	{
		for (uint32_t i = 0; i < 256; i++)
		{
			uint32_t crc = i;
			for (int j = 0; j < 8; j++)
				crc = (crc >> 1) ^ (0xEDB88320 & (-(int)(crc & 1)));
			table[i] = crc;
		}
		initialized = true;
	}

	uint32_t crc = 0xFFFFFFFF;
	for (size_t i = 0; i < length; i++)
		crc = (crc >> 8) ^ table[(crc ^ (uint8_t)data[i]) & 0xFF];

	return crc ^ 0xFFFFFFFF;
}

namespace Network
{
	struct Address
	{
		char ip[23];
		int port;

		Address(sockaddr_in& addr)
		{
			inet_ntop(AF_INET, &addr.sin_addr, ip, INET_ADDRSTRLEN);
			port = htons(addr.sin_port);
		}

		sockaddr_in ToSockAddrIn() const
		{
			sockaddr_in addr;
			inet_pton(AF_INET, ip, &addr.sin_addr);
			addr.sin_family = AF_INET;
			addr.sin_port = htons(port);
			return addr;
		}
	};

	class ByteArray
	{
	public:
		ByteArray()
		{
			_data = nullptr;
			_capacity = 0;
			_size = 0;
			_overCapacity = false;
		}

		ByteArray(const ByteArray& _other)
		{
			_size = _other._size;
			_capacity = _other._capacity;
			_data = new char[_capacity];
			memcpy(_data, _other.data(), _size);
			_overCapacity = _other._overCapacity;
		}

		ByteArray(u_int capacity, bool overCapacity = false)
		{
			_data = new char[capacity];
			_capacity = capacity;
			_overCapacity = overCapacity;
			_size = 0;
		}

		ByteArray& operator=(const ByteArray& _other)
		{
			_size = _other._size;
			_capacity = _other._capacity;
			_data = new char[_capacity];
			memcpy(_data, _other.data(), _size);
			_overCapacity = _other._overCapacity;
			return *this;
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
					delete _data;
				_data = newData;
			}

			memcpy(_data + _size, &value, size);
			_size = newSize;
			return true;
		}


		template<typename T>
		bool writeBack(T&& value, u_int size = sizeof(T))
		{
			return writeBack(value, size);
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
				delete _data;

			_data = newData;
			_size = newSize;
			return true;
		}

		template<typename T>
		bool writeFront(T&& value, u_int size = sizeof(T))
		{
			return writeFront(value, size);
		}

		void shrinkToFit()
		{
			if (_capacity == _size)
				return;

			_capacity = _size;
			char* newData = new char[_size];
			memcpy(newData, _data, _size);
			if (_data != nullptr)
				delete _data;
			_data = newData;
		}

		void reserve(u_int capacity)
		{
			_capacity = capacity;
			char* newData = new char[_capacity];

			memcpy(newData, _data, _size);
			if (_data != nullptr)
				delete _data;
			_data = newData;
		}

		u_int size() const
		{
			return _size;
		}

		u_int capacity() const
		{
			return _capacity;
		}

		char* data() const
		{
			return _data;
		}

		~ByteArray()
		{
			if (_data != nullptr)
				delete _data;
		}

	private:
		char* _data;
		u_int _size;
		u_int _capacity;
		bool _overCapacity;
	};

	class Package
	{
	public:
		enum FLAGS : byte
		{
			SAFE = 0b00000001,
			UNSAFE = 0b00000010,
			QUESTION = 0b00000100,
			RESPONSE = 0b00001000
		};

		struct PackageHeader
		{
			u_int magicNumber = MAGIC_NUMBER;
			u_int checksum = 0;
			u_int clientID = 0;
			u_int packageID = ++ID;
			byte flags = 0;
			u_int bodySize = 0;

		private:
			static inline u_int ID = 0;
		};

		Package()
		{
			_data = ByteArray(1024);
		}

		Package(const Package& package)
		{
			_data = package._data;
			_header = package._header;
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

		template<typename T>
		void writeBody(T&& value, u_int size = sizeof(T))
		{
			writeBody(value, size);
		}

		u_int size() { return _data.size(); }

		char* data() { return _data.data(); }

		PackageHeader header() { return _header; }

		void compile()
		{
			_header.bodySize = _data.size();
			_data.reserve(1024 + sizeof(PackageHeader));
			char* data[16];
			memcpy(data, &_header.clientID, 16);
			_data.writeFront(data, 16);
			_header.checksum = crc32(_data.data(), _data.size());
			_data.writeFront(_header, 8);
		}

		static Package Parse(char* data)
		{
			Package package;
			memcpy(&package._header, data, sizeof(PackageHeader));
			package.writeBody(*(data + sizeof(PackageHeader)), package._header.bodySize);
			return package;
		}

	private:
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
		if (ptr == nullptr)
			return 0;

		ReceiveQueue* newPtr = (ReceiveQueue*)ptr;

		char* receive = new char[1024 + sizeof(Package::PackageHeader)];
		while (true)
		{
			sockaddr_in recvAddr;
			int len = sizeof(recvAddr);
			int size = recvfrom(newPtr->socket, receive, 1024 + sizeof(Package::PackageHeader), 0, (sockaddr*)&recvAddr, &len);
			if (size > 0)
			{
				EnterCriticalSection(newPtr->cs);
				newPtr->receiveQueue.push(std::pair<sockaddr_in, char*>(recvAddr, receive));
				LeaveCriticalSection(newPtr->cs);

				receive = new char[1024 + sizeof(Package::PackageHeader)];
			}
		}
		return 0;
	}

	class Manager
	{
	public:
		Manager()
		{
			s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
			if (s == INVALID_SOCKET)
				throw "Error while creating socket.";

			InitializeCriticalSection(&cs);
			receiveQueue.cs = &cs;
			receiveQueue.socket = s;

			hwnd = CreateThread
			(nullptr,
				0,
				Receive,
				&receiveQueue,
				CREATE_SUSPENDED,
				nullptr
			);

			if (hwnd == NULL)
				throw "Error while creating listening thread.";

			ResumeThread(hwnd);
		}

		void Bind(sockaddr_in& addr)
		{
			if (bind(s, (sockaddr*)&addr, sizeof(addr)) != 0)
				throw "Error while binding socket.";
		}

		bool SendPackage(Package& package, sockaddr_in& addr)
		{
			package.compile();
			int value = sendto(s, package.data(), package.size(), 0, (sockaddr*)&addr, sizeof(addr));
			if ((package.header().flags & (byte)Package::FLAGS::SAFE) != 0)
				safePackageVector.insert({ package.header().packageID, package });

			return value == package.size();
		}

		void Update()
		{
			std::queue<std::pair<sockaddr_in, char*>> newQueue;
			EnterCriticalSection(&cs);
			if (receiveQueue.receiveQueue.empty() == false)
			{
				newQueue = receiveQueue.receiveQueue;
				receiveQueue.receiveQueue = {};
			}
			LeaveCriticalSection(&cs);

			while (newQueue.empty() == false)
			{
				std::pair<sockaddr_in, char*> pair = newQueue.front();
				newQueue.pop();

				Package package = Package::Parse(pair.second);

				if (package.header().magicNumber != MAGIC_NUMBER)
				{
					delete pair.second;
					continue;
				}

				if (package.header().checksum != crc32(pair.second + 8, sizeof(Package::PackageHeader) - 8 + package.header().bodySize))
				{
					delete pair.second;
					continue;
				}

				if ((package.header().flags & (byte)Package::FLAGS::SAFE) != 0)
				{
					if ((package.header().flags & (byte)Package::FLAGS::RESPONSE) != 0)
					{
						//Send response
					}

					//Send response
				}

				delete pair.second;
				receivedPackageQueue.push(std::pair<sockaddr_in, Package>(pair.first, package));
			}
		}

		bool Pull(std::pair<sockaddr_in, Package>& out)
		{
			if (receivedPackageQueue.empty())
				return false;

			out = receivedPackageQueue.front();
			receivedPackageQueue.pop();
			return true;
		}

		~Manager()
		{
			CloseHandle(hwnd);
			closesocket(s);
			WSACleanup();
		}

	private:
		std::unordered_map<u_int, Package> safePackageVector;
		std::queue<std::pair<sockaddr_in, Package>> receivedPackageQueue;

		HANDLE hwnd = INVALID_HANDLE_VALUE;
		ReceiveQueue receiveQueue;
		CRITICAL_SECTION cs;
		SOCKET s = INVALID_SOCKET;
	};

	bool operator==(const Address& a, const Address& b)
	{
		return strcmp(a.ip, b.ip) == 0;
	}

	bool operator==(const sockaddr_in& a, const sockaddr_in& b)
	{
		return a.sin_addr.s_addr == b.sin_addr.s_addr;
	}
};