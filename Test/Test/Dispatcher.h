#pragma once
#include "Network.h"
#include <functional>

namespace Network
{
	struct Message
	{
		virtual Package Serialize(Message* msg) = 0;
		virtual Message* Deserialize(Package& package) = 0;

		std::function<void(Message*)> callback;
	};

	class Dispatcher
	{
		void sendMessage(int id, Message* msg, sockaddr_in addr);

		template<typename M>
		void RegisterMessageType()
		{
			static_assert(std::is_base_of<Message, M>::value, "M should derived from Message");

			messageType.push_back(new M())
		}

		void Update();

		~Dispatcher();

	private:
		void Dispatch(sockaddr_in& addr, Package& package);

		std::vector<Message*> messageType;

		Manager manager;
	};
}
