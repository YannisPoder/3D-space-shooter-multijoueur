#include "Manager.h"

namespace Network
{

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
		return 1;
	}

	Manager::Manager()
	{
		if (created)
			throw std::logic_error("Manager already created");

		s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
		if (s == INVALID_SOCKET)
			throw std::runtime_error("Failed to create socket");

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
			throw std::runtime_error("Failed to create listening thread");

		ResumeThread(hwnd);
		created = true;

		id = 0; //TODO UUID generation

		time = std::chrono::high_resolution_clock::now();
	}

	void Manager::Bind(sockaddr_in& addr)
	{
		if (bind(s, (sockaddr*)&addr, sizeof(addr)) != 0)
			throw std::runtime_error("Failed to bind socket");
	}

	bool Manager::SendPackage(Package& package, sockaddr_in& addr)
	{
		package.compile(id);
		int value = sendto(s, package.data(), package.size(), 0, (sockaddr*)&addr, sizeof(addr));
		if ((package.header().flags & (byte)Package::FLAGS::QUESTION) != 0)
			safePackageMap.insert({ package.header().packageID, {addr, package, 0.f, 0} });

		return value == package.size();
	}

	void Manager::Update()
	{
		//Fetch new received package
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

			u_int crc = crc32(pair.second + 8, sizeof(Package::PackageHeader) - 8 + package.header().bodySize);
			if (package.header().checksum != crc)
			{
				delete pair.second;
				continue;
			}

			delete pair.second;

			if ((package.header().flags & (byte)Package::FLAGS::QUESTION) != 0)
			{
				Package responsePackage;
				responsePackage.writeHeader(Package::FLAGS::RESPONSE);
				responsePackage.writeBody(package.header().packageID);
				SendPackage(responsePackage, pair.first);
			}
			else if ((package.header().flags & (byte)Package::FLAGS::RESPONSE) != 0)
			{
				u_int id;
				memcpy(&id, package.data(), sizeof(u_int));
				if (safePackageMap.contains(id) == false)
					continue;
				safePackageMap.erase(id);
			}
			else
				receivedPackageQueue.push(std::pair<sockaddr_in, Package>(pair.first, package));
		}

		//Resend safe packages
		ActualizeSafePackages(DeltaTime());
	}

	bool Manager::Pull(std::pair<sockaddr_in, Package>& out)
	{
		if (receivedPackageQueue.empty())
			return false;

		out = receivedPackageQueue.front();
		receivedPackageQueue.pop();
		return true;
	}

	Manager::~Manager()
	{
		CloseHandle(hwnd);
		closesocket(s);
		WSACleanup();
	}

	void Manager::ActualizeSafePackages(float dt)
	{
		std::vector<u_int> toDelete;
		for (auto& [id, package] : safePackageMap)
		{
			package.time += dt;
			if (package.time > TIME_BETWEEN_SAFE_PACKAGE_SENDING)
			{
				if (package.nbrOfSend > MAX_SAFE_PACKAGE_SENDING)
					toDelete.push_back(id);
				else
					sendto(s, package.package.data(), package.package.size(), 0, (sockaddr*)&package.addr, sizeof(package.addr));

				package.time = 0.f;
				package.nbrOfSend++;
			}
		}

		// Delete too old package
		for (u_int id : toDelete)
			safePackageMap.erase(id);
	}

	float Manager::DeltaTime()
	{
		std::chrono::time_point<std::chrono::steady_clock> currentTime = std::chrono::high_resolution_clock::now();
		std::chrono::duration<float> delta = currentTime - time;
		time = currentTime;
		return delta.count();
	}

}