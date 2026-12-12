#include<bits/stdc++.h>
using namespace std;
int main() {
    fstream file;
    file.open("T.out",std::ios::in|std::ios::out);
    int tmp(10);
    char *bytes=reinterpret_cast<char*> (&tmp);
    file.write(bytes,sizeof(int));
    file.read(bytes,sizeof(int));

    file.seekp(100,std::ios::beg);
    cout<<file.tellp();
    file.close();

    return 0;
}