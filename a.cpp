#include <bits/stdc++.h>
using namespace std;
using Bit = bitset<250>;
Bit a[250];
int n, m;

bool insert(Bit& x) {
    for (int i = 1; i <= n; ++i)
        if (x[i]) {
            if (a[i][i])
                x ^= a[i];
            else {
                a[i] = x;
                return true;
            }
        }
    return false;
}

#define Bit(i) (1 << (i))
#define bit(s, i) (((s) >> (i)) & 1)

Bit e[250];
int main() {
        cin >> n >> m;
    for (int i = 1; i <= n; ++i) e[i].set(i);
    for (int i = 1; i <= m; ++i) {
        int u, v;
        cin >> u >> v;
        e[u].set(v);
        e[v].set(u);
    }
    for (int i = 1; i <= n; ++i) e[i].set(n + i);
    // ok !!

    vector<Bit> null_space;
    for (int i = 1; i <= n; ++i) {
        if (!insert(e[i]))
            null_space.push_back(e[i]);
    }

    Bit ans;
    ans.reset();
    for (int i = 1; i <= n; ++i) ans.set(i);
    if (insert(ans)) {
        cout << -1 << endl;
    } else {
        int mincost = n + 1;
        for (int s = 0; s < Bit(null_space.size()); ++s) {
            Bit cur = ans;
            for (int i = 0; i < null_space.size(); ++i)
                if (bit(s, i))
                    cur ^= null_space[i];
            mincost = min(mincost, (int)cur.count());
        }
        cout << mincost << endl;
    }
    return 0;
}