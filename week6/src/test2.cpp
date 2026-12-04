#include<iostream>
using namespace std;

class Point {
    double x, y;
    public:
    Point(double x, double y): x(x), y(y) {}

    Point& operator++(){
        ++x;
        ++y;
        return *this;
    }

    Point& operator--(){
        --x;
        --y;
        return *this;
    }

    Point operator++(int){
        Point temp = *this;
        ++(*this);
        return temp;
    }

    Point operator--(int){
        Point temp = *this;
        --(*this);
        return temp;
    }

    void display() const {
        cout << "Point(" << x << ", " << y << ")" << endl;
    }
};

int main(){
    Point p(1.0, 2.0);
    p.display();
    ++p;
    p.display();
    p--;
    p.display();
    p++;
    p.display();
    --p;
    p.display();
}