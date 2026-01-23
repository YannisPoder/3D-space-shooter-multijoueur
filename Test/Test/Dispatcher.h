#pragma once
#include "Package.h"
#include <functional>

namespace Network
{
	struct Message
	{
		virtual Package Serialize(Message* msg) = 0;
		virtual Message* Deserialize(Package& package) = 0;

		std::function<void(Address, Message*)> callback;
	};

	class Dispatcher
	{
	public :
		template<typename M>
		void RegisterMessageType(std::function<void(Address, Message*)> fct = nullptr)
		{
			static_assert(std::is_base_of<Message, M>::value, "M should derived from Message");

			messageType.push_back(new M());
			messageType.back()->callback = fct;
		}

		Package CreatePackage(size_t id, Message* msg);

		void Dispatch(std::vector<std::pair<Address, Package>>& packages);
		void Dispatch(std::pair<Address, Package>& pair);

		~Dispatcher();

	private:

		std::vector<Message*> messageType;
	};
}
