#include<bits/stdc++.h>
using namespace std;
int main() {
    fstream file;
    file.open("T.out",std::ios::in|std::ios::out);
    int tmp(1),tmp2=(1),tmp3(0);
    char *bytes=reinterpret_cast<char*> (&tmp);

    file.seekg(0);
    file.write(bytes,sizeof(int));

    bytes=reinterpret_cast<char*> (&tmp2);
    file.seekg(1);
    file.write(bytes,sizeof(int));

    file.seekp(0);
    bytes=reinterpret_cast<char*> (&tmp3);
    file.read(bytes,sizeof(int));

    for(int i=0;i<160;++i)
        file.seekp(i),
        file.read(bytes,sizeof(char)),
        file.seekg(i),
        cerr<<file.tellg()<<endl;
    return 0;
}