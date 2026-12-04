#include<iostream>
using namespace std;
class Shape{
    public:
    virtual double getArea() const=0;
    virtual double getPerimeter() const=0;
    virtual ~Shape()=default;
};

class Rectangle: public Shape{
    double length;
    double width;
public:
    Rectangle(double l, double w): length(l), width(w) {}
    double getArea() const override{
        return length*width;
    };
    double getPerimeter() const override{
        return 2*(length+width);
    };
};

class Circle: public Shape{
    double radius;
public:
    Circle(double r): radius(r) {}
    double getArea() const override{
        return 3.14159*radius*radius;
    }
    double getPerimeter() const override{
        return 2*3.14159*radius;
    }
};

int main(){
    Shape* shape1 = new Rectangle(5, 10);
    cout << "Rectangle Area: " << shape1->getArea() << endl;
    cout << "Rectangle Perimeter: " << shape1->getPerimeter() <<endl;

    Shape* shape2 = new Circle(7);
    cout << "Circle Area: " << shape2->getArea() << endl;
    cout << "Circle Perimeter: " << shape2->getPerimeter() <<endl;

    delete shape1;
    delete shape2;

    return 0;
}