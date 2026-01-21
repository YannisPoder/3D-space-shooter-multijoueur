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
		std::unordered_map<u_int, SafePackage> safePackageMap;
		std::queue<std::pair<sockaddr_in, Package>> receivedPackageQueue;

		HANDLE hwnd = INVALID_HANDLE_VALUE;
		ReceiveQueue receiveQueue;
		CRITICAL_SECTION cs;
		SOCKET s = INVALID_SOCKET;

		//Client information
		u_int id = 0;

		//Deltatime
		std::chrono::time_point<std::chrono::steady_clock> time;

		//Assuring there only one manager per .exe
		static inline bool created = false;
	};

}