#include "Manager.h"

namespace Network
{

	DWORD WINAPI Receive(LPVOID _ptr)
	{
		if (_ptr == nullptr)
			return 0;

		ReceiveQueue* newPtr = (ReceiveQueue*)_ptr;

		char* receive = new char[PACKAGE_SIZE];
		while (newPtr->is_running.load())
		{
			sockaddr_in recvAddr;
			int len = sizeof(recvAddr);
			int size = recvfrom(newPtr->socket, receive, PACKAGE_SIZE, 0, (sockaddr*)&recvAddr, &len);
			if (size > 0)
			{
				EnterCriticalSection(newPtr->cs);
				newPtr->receiveQueue.emplace(recvAddr, receive);
				LeaveCriticalSection(newPtr->cs);

				receive = new char[PACKAGE_SIZE];
			}
		}
		delete[] receive;
		return 1;
	}

	Manager::Manager()
	{
		if (s_created)
			throw std::logic_error("Manager already created");

		if (WSAStartup(MAKEWORD(2, 2), &m_data) != 0)
			throw std::runtime_error("Failed to initialize library");

		m_s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
		if (m_s == INVALID_SOCKET)
			throw std::runtime_error("Failed to create socket");

		InitializeCriticalSection(&m_cs);
		m_receiveQueue.cs = &m_cs;
		m_receiveQueue.socket = m_s;

		m_hwnd = CreateThread
		(	nullptr,
			0,
			Receive,
			&m_receiveQueue,
			CREATE_SUSPENDED,
			nullptr
		);

		if (m_hwnd == NULL)
			throw std::runtime_error("Failed to create listening thread");

		ResumeThread(m_hwnd);
		s_created = true;

		std::string macAddr = GetMacAddress();
		m_id = Crc32(macAddr.c_str(), macAddr.size() + 1);

		m_time = std::chrono::high_resolution_clock::now();
	}

	void Manager::Bind(Address& _addr)
	{
		sockaddr_in sAddr = _addr.ToSockAddrIn();
		if (bind(m_s, (sockaddr*)&sAddr, sizeof(sAddr)) != 0)
			throw std::runtime_error("Failed to bind socket");
	}

	bool Manager::SendPackage(Package package, Address& addr)
	{
		sockaddr_in sAddr = addr.ToSockAddrIn();
		package.Compile(m_id);
		int value = sendto(m_s, package.Data(), package.Size(), 0, (sockaddr*)&sAddr, sizeof(sAddr));
		if ((package.Header().flags & (byte)Package::FLAGS::QUESTION) != 0)
			m_safePackageMap.insert({ package.Header().packageID, SafePackage(sAddr, std::move(package), 0.f, 0) });

		return value == package.Size();
	}

	void Manager::Update()
	{
		//Fetch new received package
		std::queue<std::pair<sockaddr_in, char*>> newQueue;
		EnterCriticalSection(&m_cs);
		if (m_receiveQueue.receiveQueue.empty() == false)
		{
			newQueue = m_receiveQueue.receiveQueue;
			m_receiveQueue.receiveQueue = {};
		}
		LeaveCriticalSection(&m_cs);

		while (newQueue.empty() == false)
		{
			std::pair<sockaddr_in, char*> pair = newQueue.front();
			newQueue.pop();

			Address addr(pair.first);

			Package package = Package::Parse(pair.second);

			if (package.Header().magicNumber != MAGIC_NUMBER)
			{
				delete pair.second;
				continue;
			}

			if (package.Header().bodySize > PACKAGE_BODY_SIZE)
			{
				delete pair.second;
				continue;
			}

			u_int crc = Crc32(pair.second + 8, PACKAGE_HEADER_SIZE - 8 + package.Header().bodySize);
			if (package.Header().checksum != crc)
			{
				delete pair.second;
				continue;
			}

			delete pair.second;

			if ((package.Header().flags & (byte)Package::FLAGS::QUESTION) != 0)
			{
				Package responsePackage;
				responsePackage.WriteHeader(Package::FLAGS::RESPONSE);
				responsePackage.WriteBody(package.Header().packageID);
				SendPackage(responsePackage, addr);
			}

			if ((package.Header().flags & (byte)Package::FLAGS::RESPONSE) != 0)
			{
				u_int id;
				memcpy(&id, package.Data(), sizeof(u_int));
				if (m_safePackageMap.contains(id) == false)
					continue;
				m_safePackageMap.erase(id);
			}
			else
				m_receivedPackageQueue.emplace(addr, package);
		}

		//Resend safe packages
		ActualizeSafePackages(DeltaTime());
	}

	bool Manager::Pull(std::pair<Address, Package>& _out)
	{
		if (m_receivedPackageQueue.empty())
			return false;

		_out = m_receivedPackageQueue.front();
		m_receivedPackageQueue.pop();
		return true;
	}

	void Manager::ActualizeSafePackages(float _dt)
	{
		std::vector<u_int> idToDelete;
		for (auto& [id, package] : m_safePackageMap)
		{
			package.time += _dt;
			if (package.time > TIME_BETWEEN_SAFE_PACKAGE_SENDING)
			{
				if (package.nbrOfSend > MAX_SAFE_PACKAGE_SENDING)
					idToDelete.push_back(id);
				else
				{
					Address sAddr(package.addr);
					sendto(m_s, package.package.Data(), package.package.Size(), 0, (sockaddr*)&sAddr, sizeof(sAddr));
				}

				package.time = 0.f;
				package.nbrOfSend++;
			}
		}

		// Delete too old package
		for (u_int id : idToDelete)
			m_safePackageMap.erase(id);
	}

	float Manager::DeltaTime()
	{
		std::chrono::time_point<std::chrono::steady_clock> currentTime = std::chrono::high_resolution_clock::now();
		std::chrono::duration<float> delta = currentTime - m_time;
		m_time = currentTime;
		return delta.count();
	}

	Manager::~Manager()
	{
		m_receivedPackageQueue = std::queue<std::pair<Address, Package>>(); // Clear
		m_safePackageMap.clear();
		m_receiveQueue.is_running.store(false);
		WaitForSingleObject(m_hwnd, INFINITE);

		while (m_receiveQueue.receiveQueue.empty() == false)
		{
			delete[] m_receiveQueue.receiveQueue.front().second;
			m_receiveQueue.receiveQueue.pop();
		}

		CloseHandle(m_hwnd);
		closesocket(m_s);
		DeleteCriticalSection(&m_cs);
		WSACleanup();
	}
}