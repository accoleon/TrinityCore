#pragma once
#include <format>
#include <string>
namespace Trinity { template <typename... A> std::string StringFormat(std::format_string<A...> f, A&&... a) { return std::format(f, std::forward<A>(a)...); } }
