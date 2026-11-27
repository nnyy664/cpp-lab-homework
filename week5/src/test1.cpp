#include<iostream>
using namespace std;

class Shape{
    public:
    virtual double getArea() { 
        return 0.0; 
    };
};

class Rectangle: public Shape{
    private:
    double wid;
    double hei;

    public:
    Rectangle(double a,double b):wid(a),hei(b){}

    double getArea(){
        return wid*hei;
    }
};

class Circle: public Shape{
    private:
    double r;

    public:
    Circle(double a):r(a){}

    double getArea(){
        return 3.14*r*r;
    }
};

class Square: public Rectangle{
    public :
    Square(double a):Rectangle(a,a){}
};

int main() {
    Rectangle rect(3, 4);
    Circle circle(2);

    cout << "The area of the rectangle is " << rect.getArea() << '\n';
    cout << "The area of the circle is " << circle.getArea() << '\n';

    Square square(5);
    cout << "The area of the square is " << square.getArea() << '\n';

    return 0;
}