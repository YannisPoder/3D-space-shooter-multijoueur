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
		std::atomic<bool> is_running = true;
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

		void Bind(Address& _addr);

		bool SendPackage(Package _package, Address& _addr);

		void Update();

		bool Pull(std::pair<Address, Package>& _out);

		[[nodiscard]] u_int GetId() { return m_id; }

		~Manager();

	private:
		struct SafePackage
		{
			Address addr;
			Package package;
			float time = 0;
			u_int nbrOfSend = 0;
		};

		void ActualizeSafePackages(float dt);

		float DeltaTime();

		//Package management
		std::unordered_map<u_int, SafePackage> m_safePackageMap;
		std::queue<std::pair<Address, Package>> m_receivedPackageQueue;

		WSADATA m_data;
		HANDLE m_hwnd = INVALID_HANDLE_VALUE;
		ReceiveQueue m_receiveQueue;
		CRITICAL_SECTION m_cs;
		SOCKET m_s = INVALID_SOCKET;

		//Client information
		u_int m_id;

		// Delta time
		std::chrono::time_point<std::chrono::steady_clock> m_time;

		//Assuring there only one manager per .exe
		static inline bool s_created = false;
	};

}