#pragma once
#include "Package.h"
#include <functional>

#include <string_view>

template<typename T>
consteval std::string_view type_name() {
#if defined(__clang__) || defined(__GNUC__)
	std::string_view p = __PRETTY_FUNCTION__;
	auto start = p.find("T = ") + 4;
	auto end = p.find(']', start);
	return p.substr(start, end - start);
#elif defined(_MSC_VER)
	std::string_view p = __FUNCSIG__;
	auto start = p.find("type_name<") + 10;
	auto end = p.find(">(void)", start);
	return p.substr(start, end - start);
#else
	static_assert(false, "Unsupported compiler");
#endif
}

consteval std::uint64_t hash(std::string_view s) {
	std::uint64_t h = 14695981039346656037ull;
	for (char c : s) {
		h ^= static_cast<std::uint64_t>(c);
		h *= 1099511628211ull;
	}
	return h;
}

namespace Network
{
	using MessageId = std::uint64_t;

	struct Message
	{
		virtual Package Serialize(Message* msg) = 0;
		virtual Message* Deserialize(Package& package) = 0;
		virtual MessageId id() const = 0;
	};

	template<typename Derived>
	struct MessageBase : Message
	{
		static consteval MessageId StaticId()
		{
			return hash(type_name<Derived>());
		}

		MessageId id() const override
		{
			return StaticId();
		}
	};

	class Dispatcher
	{
	public :
		template<typename M>
		void RegisterMessageType(std::function<void(Address, Message*)> fct = nullptr)
		{
			static_assert(std::is_base_of<Message, M>::value, "M should derived from Message");

			FactoryMessage factory;
			factory.message = new M();
			factory.callback = fct;

			messageType.emplace(factory.message->id(), factory);
		}

		template<typename M>
		Package CreatePackage(M* msg)
		{
			static_assert(std::is_base_of<Message, M>::value, "M should derived from Message");

			Network::Package package = messageType[msg->id()].message->Serialize((Message*)msg);
			package.writeFrontBody(msg->id());

			return package;
		}

		void Dispatch(std::vector<std::pair<Address, Package>>& packages);
		void Dispatch(std::pair<Address, Package>& pair);

		~Dispatcher();

	private:
		struct FactoryMessage
		{
			Message* message;
			std::function<void(Address, Message*)> callback;
		};

		std::unordered_map<MessageId, FactoryMessage> messageType;
	};
}
