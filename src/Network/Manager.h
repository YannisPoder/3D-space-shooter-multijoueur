#pragma once
#include <queue>
#include <unordered_map>
#include <chrono>

#include "Utils.h"
#include "Package.h"

namespace Network
{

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

	class Manager
	{
	public:
		Manager();
		
		Manager(const Manager&) = delete;
		Manager& operator=(const Manager&) = delete;

		void Bind(sockaddr_in& addr);

		bool SendPackage(Package& package, sockaddr_in& addr);

		void Update();

		bool Pull(std::pair<sockaddr_in, Package>& out);

		~Manager();

	private:
		struct SafePackage
		{
			sockaddr_in addr;
			Package package;
			float time = 0;
			u_int nbrOfSend = 0;
		};

		void ActualizeSafePackages(float dt);

		float DeltaTime();

		//Package management
		std::unordered_map<u_int, SafePackage> m_safePackageMap;
		std::queue<std::pair<sockaddr_in, Package>> m_receivedPackageQueue;

		HANDLE m_hwnd = INVALID_HANDLE_VALUE;
		ReceiveQueue m_receiveQueue;
		CRITICAL_SECTION m_cs;
		SOCKET m_s = INVALID_SOCKET;

		//Client information
		u_int m_id = 0;

		// Delta time
		std::chrono::time_point<std::chrono::steady_clock> m_time;

		//Assuring there only one manager per .exe
		static inline bool s_created = false;
	};

}