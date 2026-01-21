/*
    All the member function definitions for the tri class
*/

#include "tri.h"



/* Evaluates whether a point will be drawable for the triangle under a given mode */
int tri::eval(double p[3], color &inC, double &z, int mode)
{
    computeBArea(p);
    double a = myBArea.a;
    double b = myBArea.b;
    double g = myBArea.g;

    // discard points outside of triangle
    if (a + epsilon < 0 || a - epsilon > 1)
        return 1;
    if (b + epsilon < 0 || b - epsilon > 1)
        return 1;
    if (g + epsilon < 0 || g - epsilon > 1)
        return 1;

    // discard points not on the border (given mode 2)
    if (mode == 2 &&
        !(clamp(a, 0 - mode_2_epsilon, 0 + mode_2_epsilon) == a || clamp(b, 0 - mode_2_epsilon, 0 + mode_2_epsilon) == b || clamp(g, 0 - mode_2_epsilon, 0 + mode_2_epsilon) == g))
        return -1;

    // interpolate both color and Z value
    color blend = (a * c0) + (b * c1) + (g * c2);
    inC.setR(blend.r());
    inC.setG(blend.g());
    inC.setB(blend.b());
    z = (a * v0[2]) + (b * v1[2]) + (g * v2[2]);

    return -1;
}


/* Computes the bounding box for a triangle */
void tri::computeBBox()
{
    myBBox.minX = v0[0];
    myBBox.minY = v0[1];
    myBBox.maxX = v0[0];
    myBBox.maxY = v0[1];

    if (v1[0] < myBBox.minX)
        myBBox.minX = v1[0];
    if (v2[0] < myBBox.minX)
        myBBox.minX = v2[0];

    if (v1[1] < myBBox.minY)
        myBBox.minY = v1[1];
    if (v2[1] < myBBox.minY)
        myBBox.minY = v2[1];

    if (v1[0] > myBBox.maxX)
        myBBox.maxX = v1[0];
    if (v2[0] > myBBox.maxX)
        myBBox.maxX = v2[0];

    if (v1[1] > myBBox.maxY)
        myBBox.maxY = v1[1];
    if (v2[1] > myBBox.maxY)
        myBBox.maxY = v2[1];
}


// compute barycentric area's for a 2D triangle
void tri::computeBArea(double p[2])
{
    double A = computeArea(this->v1, this->v0, this->v2);
    double Ab = computeArea(this->v0, this->v2, p);
    double Ag = computeArea(this->v1, this->v0, p);

    myBArea.b = Ab / A;
    myBArea.g = Ag / A;
    myBArea.a = 1.0 - myBArea.b - myBArea.g;
}


// computes the area of a parallelogram given 3 points in 2D space
double tri::computeArea(double v0[2], double v1[2], double v2[2])
{
    return (v0[0] - v1[0]) * (v2[1] - v1[1]) - (v2[0] - v1[0]) * (v0[1] - v1[1]);
}
