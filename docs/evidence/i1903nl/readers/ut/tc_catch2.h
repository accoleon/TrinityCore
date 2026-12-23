#pragma once
#include <cmath>
#include <iostream>
#include <vector>
#include <functional>
#include <algorithm>
#include <optional>
#include <set>
#include <string>
namespace Catch { struct Approx { double v,e=1.2e-5,m=0; explicit Approx(double x):v(x){} Approx& epsilon(double x){e=x;return *this;} Approx& margin(double x){m=x;return *this;} bool ok(double o) const { return std::abs(o-v)<=std::max(m,e*std::abs(v)); } };
inline bool operator==(double a, Approx const& b){return b.ok(a);} inline bool operator==(Approx const& b,double a){return b.ok(a);} inline bool operator<=(double a,Approx const&b){return a<=b.v||b.ok(a);} inline bool operator>=(double a,Approx const&b){return a>=b.v||b.ok(a);} }
inline int bad=0,good=0; inline char const* now="";
struct Reg { static std::vector<std::pair<char const*,void(*)()>>& L(){static std::vector<std::pair<char const*,void(*)()>> l;return l;} Reg(char const*n,void(*f)()){L().push_back({n,f});} };
#define CA2(a,b) a##b
#define CA(a,b) CA2(a,b)
#define TEST_CASE(n,...) static void CA(t_,__LINE__)(); static Reg CA(r_,__LINE__)(n,CA(t_,__LINE__)); static void CA(t_,__LINE__)()
#define CHECK(...) do{ if(__VA_ARGS__) ++good; else { ++bad; std::cout<<now<<"\n  "<<__FILE__<<":"<<__LINE__<<" "<<#__VA_ARGS__<<"\n"; } }while(0)
#define REQUIRE CHECK
#define CHECK_FALSE(...) CHECK(!(__VA_ARGS__))
#define REQUIRE_FALSE CHECK_FALSE
#define INFO(...) do{}while(0)
#define CAPTURE(...) do{}while(0)
#define SECTION(...) if(true)
