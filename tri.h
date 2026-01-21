/*
	Contains the virtual representation of a triangle to be rastered
	(WARNING: since arrays decay to pointers, there is no compiler size
	check; therefore, it may be less safe this way. However, I chose readability
	over safety because I just checked my code multiple times for bugs, instead.)
*/

#ifndef TRI_H
#define TRI_H

#include <iostream>
#include "color.h"



/* Bounding Box */
typedef struct {
   float minX, minY;
   float maxX, maxY;
} BBox;

/* Barycentric Area */
typedef struct {
	double a, b, g;
} BArea;



/* triangle */
class tri {
  public:
	tri(double x1, double y1, double z1, 
		double x2, double y2, double z2, 
		double x3, double y3, double z3, 
		color inC1, color inC2, color inC3) :
		v0{x1, y1, z1}, v1{x2, y2, z2}, v2{x3, y3, z3}, c0(inC1), c1(inC2), c2(inC3) {}

	tri() : v0{0,0,0}, v1{0,0,0}, v2{0,0,0} {}

	int eval(double p[3], color &inC, double &z, int mode);

	void computeBBox();
	void computeBArea(double p[2]);
	double computeArea(double v0[2], double v1[2], double v2[2]);


public:
	double v0[3];
	double v1[3];
	double v2[3];
	color c0, c1, c2;
	BBox myBBox;
	BArea myBArea;
};

#endif