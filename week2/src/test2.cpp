#include <iostream>
using namespace std;
bool is_prime(int n){
    if(n<2) return 0;
    if(n==2) return 1;
    if(n%2==0) return 0;
    for (int i=3; i<=n/i; i+=2){
        if(n%i==0) {
            return 0;
        }
    }
    return 1;
}
int main(){
    int n;
    cin>>n;
    cout << is_prime(n);
}