#include "match.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

std::string readFile(Text path) {
    std::ifstream in(path,std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open "+path);
    std::string s(1,' ');
    char buf[65536];
    while (in.read(buf,sizeof buf) || in.gcount()) s.append(buf,in.gcount());
    if (in.bad()) throw std::runtime_error("Read failed");
    return s;
}

int main(int argc,char** argv) try {
    if (argc<3 || argc>4) {
        std::cerr<<"Usage: match text.txt pattern [--all|--file|--bench]\n";
        return 1;
    }
    std::string mode=argc==4?argv[3]:"";
    if (!mode.empty() && mode!="--all" && mode!="--file" && mode!="--bench")
        throw std::runtime_error("Unknown option");
    auto T=readFile(argv[1]);
    auto P=mode=="--file"?readFile(argv[2]):std::string(" ")+argv[2];
    if (P.size()==1 || P.size()>1000000001 || T.size()>1000000001)
        throw std::runtime_error("Require nonempty pattern and lengths <= 10^9");
    Positions reference;
    const char* names[]={"BF","KMP","BM"};
    int index=0;
    for (auto search : {brute,kmp,bm}) {
        std::vector<double> times;
        for (int r=0; r<(mode=="--bench"?8:1); ++r) {
            using Clock=std::chrono::steady_clock;
            auto start=Clock::now();
            auto hits=search(T,P);
            double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            if (!index && !r) reference=hits;
            if (hits!=reference) throw std::runtime_error("Different shifts");
            if (r || mode!="--bench") times.push_back(ms);
        }
        std::sort(times.begin(),times.end());
        std::cout<<names[index++]<<" "<<reference.size()<<" hits "<<times[times.size()/2]<<" ms\n";
    }
    std::cout<<"Shifts:";
    for (size_t i=0; i<reference.size(); ++i) {
        if (i==20 && mode!="--all" && mode!="--file") {std::cout<<" ..."; break;}
        std::cout<<" "<<reference[i];
    }
    std::cout<<"\n";
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
