#include "match.hpp"
#include <iostream>

std::string word(int x) {
    std::string s=" ";
    for (; x>1; x/=2) s+=char('a'+x%2);
    return s;
}
int main() {
    int cases=0;
    for (int a=1; a<1024; ++a)
        for (int b=2; b<128; ++b) {
            auto t=word(a), p=word(b);
            Positions expected;
            for (size_t s=0; s+p.size()<=t.size(); ++s)
                if (t.substr(s+1,p.size()-1)==p.substr(1)) expected.push_back(s);
            if (brute(t,p)!=expected || kmp(t,p)!=expected || bm(t,p)!=expected) {
                std::cerr<<t<<" / "<<p<<" failed\n";
                return 1;
            }
            ++cases;
        }
    std::cout<<cases<<" passed\n";
}
