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

consteval std::uint64_t hash(std::string_view s) 
{
	std::uint64_t h = 14695981039346656037ull;
	for (char c : s) 
	{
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
		[[nodiscard]] virtual Package Serialize(Message* _msg) = 0;
		[[nodiscard]] virtual Message* Deserialize(Package& _package) = 0;
		[[nodiscard]] virtual MessageId Id() const = 0;
	};

	template<typename Derived>
	struct MessageBase : Message
	{
		[[nodiscard]] static consteval MessageId StaticId() { return hash(type_name<Derived>()); }

		[[nodiscard]] MessageId Id() const override { return StaticId(); }
	};

	class Dispatcher
	{
	public :
		template<typename M>
		void RegisterMessageType(std::function<void(Address, Message*)> _fct = nullptr)
		{
			static_assert(std::is_base_of<Message, M>::value, "M should derived from Message");

			FactoryMessage factory;
			factory.message = new M();
			factory.callback = _fct;

			m_messageType.emplace(factory.message->Id(), factory);
		}

		template<typename M>
		[[nodiscard]] Package CreatePackage(M* _msg)
		{
			static_assert(std::is_base_of<Message, M>::value, "M should derived from Message");

			Network::Package package = m_messageType[_msg->Id()].message->Serialize((Message*)_msg);
			package.WriteFrontBody(_msg->Id());

			return package;
		}

		void Dispatch(std::pair<Address, Package>& _pair);
		void Dispatch(std::vector<std::pair<Address, Package>>& _packages);

		~Dispatcher();

	private:
		struct FactoryMessage
		{
			Message* message = nullptr;
			std::function<void(Address, Message*)> callback;
		};

		std::unordered_map<MessageId, FactoryMessage> m_messageType;
	};
}
