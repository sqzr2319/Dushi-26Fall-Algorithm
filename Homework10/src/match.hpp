#pragma once
#include <algorithm>
#include <array>
#include <string>
#include <vector>

using Positions = std::vector<int>;
using Text = const std::string&;

inline Positions brute(Text T, Text P) {
    int n = T.size()-1, m = P.size()-1;
    Positions hits;
    for (int s=0; s<=n-m; ++s) {
        int i=1;
        while (i<=m && P[i]==T[s+i]) ++i;
        if (i>m) hits.push_back(s);
    }
    return hits;
}

inline Positions prefix(Text P, int m) {
    Positions pi(m+1);
    int k=0;
    for (int q=2; q<=m; ++q) {
        while (k>0 && P[k+1]!=P[q]) k=pi[k];
        if (P[k+1]==P[q]) ++k;
        pi[q]=k;
    }
    return pi;
}

inline Positions kmp(Text T, Text P) {
    int n=T.size()-1, m=P.size()-1;
    auto pi=prefix(P,m);
    Positions hits;
    int q=0;
    for (int i=1; i<=n; ++i) {
        while (q>0 && P[q+1]!=T[i]) q=pi[q];
        if (P[q+1]==T[i]) ++q;
        if (q==m) {
            hits.push_back(i-m);
            q=pi[q];
        }
    }
    return hits;
}

inline Positions computeOsuff(Text P, int m) {
    Positions os(m+1);
    os[m]=m;
    int f=m, g=m;
    for (int i=m-1; i>=1; --i) {
        if (i>g && os[i+m-f]<i-g) os[i]=os[i+m-f];
        else {
            g=std::min(g,i);
            f=i;
            while (g>0 && P[g]==P[g+m-f]) --g;
            os[i]=f-g;
        }
    }
    return os;
}

inline Positions computeBmGs(Text P, int m) {
    auto os=computeOsuff(P,m);
    Positions gs(m+1,m);
    int j=0;
    for (int i=m-1; i>=1; --i)
        if (os[i]==i)
            while (j<=m-i) {
                if (gs[j]==m) gs[j]=m-i;
                ++j;
            }
    for (int i=1; i<m; ++i) gs[m-os[i]]=m-i;
    return gs;
}

inline Positions bm(Text T, Text P) {
    int n=T.size()-1, m=P.size()-1;
    std::array<int,256> bc;
    bc.fill(m);
    for (int i=1; i<m; ++i) bc[(unsigned char)P[i]]=m-i;
    auto gs=computeBmGs(P,m);
    Positions hits;
    int s=0;
    while (s<=n-m) {
        int i=m;
        while (i>0 && P[i]==T[s+i]) --i;
        if (!i) {
            hits.push_back(s);
            s+=gs[0];
        } else s+=std::max(gs[i],bc[(unsigned char)T[s+i]]-m+i);
    }
    return hits;
}
