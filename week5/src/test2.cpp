#include<iostream>
using namespace std;

class BaseClass {
    public:
    int fn1(){return 1;};
    int fn2(){return 2;};
};

class DerivedClass: public BaseClass{
    public:
    int fn1(){return 3;};
    int fn2(){return 4;};
};

int main(){
    DerivedClass dc;
    BaseClass* bc1=&dc;
    DerivedClass* dc1=&dc;

    cout<<dc.fn1()<<' '<<dc.fn2()<<"\n";

    cout<<bc1->fn1()<<' '<<bc1->fn2()<<"\n";

    cout<<dc1->fn1()<<' '<<dc1->fn2()<<"\n";
}