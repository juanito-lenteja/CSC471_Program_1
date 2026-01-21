/* 
	This program interprets .obj files, interprets every triangle contained in the 
*/

#include <iostream>
#include <fstream>
#include <vector>
#include <memory>
#include <string>
#include <assert.h>

#include "Image.h"
#include "color.h"
#include "tiny_obj_loader.h"
#include "tri.h"
#include "view_vol.h"



using namespace std;



/*

	USEFUL MACROS AND ENUMS

*/
#define V_SIZE 3
#define ARGC 6
enum Args
{
	PROG_NAME,
	MESHFILE,
	IMGFILE,
	HEIGHT,
	WIDTH,
	MODE
};
enum COORDS /* Ideally we want to use vec3, but lab02 base code uses 3 double arrays; So I am making the same implementation choice*/
{
	X,
	Y,
	Z
};


/*

	GLOBAL VARIABLES

*/
int g_width, g_height, mode;
view_vol view_v;


/*

	FUNCTION PROTOTYPES

*/
void resize_obj(vector<tinyobj::shape_t>& shapes);
void transformW2P(vector<tinyobj::shape_t> &shapes, vector<float> &posBuf);
int w2pX(float posX);
int w2pY(float posY);
void draw(shared_ptr<Image> outImage, tri theTri, vector<vector<float>> &zbuf);
void materializeTris(vector<unsigned int>& triBuf, vector<float>& posBuf, vector<tri>& tris);


/*

	MAIN FUNCTION

*/
int main(int argc, char *argv[]) {

	// verify arg count
	if (argc != ARGC)
	{
		cout << "Usage: raster meshfile imagefile height width mode" << endl;
		exit(1);
	}

	// get screen dimensions
	try
	{
		g_width = stoi(argv[WIDTH]);
		g_height = stoi(argv[HEIGHT]);
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
	}

	// get mode
	try
	{
		mode = stoi(argv[MODE]);
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
	}
	
	// get mesh and img filename (validate their str length)
	string meshfile(argv[MESHFILE]);
	string imgfile(argv[IMGFILE]);
	if (imgfile.length() <= 0)
	{
		cout << "Error cannot open imagefile" << endl;
		exit(0);
	}
	if(meshfile.length() <= 0)
	{
		cout << "Error cannot open meshfile" << endl;
		exit(0);
	}
	

	// Create the image. We're using a `shared_ptr`, a C++11 feature.
	auto image = make_shared<Image>(g_width, g_height);

	// set view_volume
	if (g_width > g_height)
	{
		view_v.left = -(float)g_width / (float)g_height;
		view_v.right = (float)g_width / (float)g_height;
		view_v.bot = -1;
		view_v.top = 1;
	}
	else
	{
		view_v.left = -1;
		view_v.right = 1;
		view_v.bot = -(float)g_height / (float)g_width;
		view_v.top = (float)g_height / (float)g_width;
	}

	// position and triangle buffer
	vector<unsigned int> triBuf; 	// vertex indices are independent of coordinate set (absolute)
	vector<float> posBuf;

	// store representation of triangles (computed with triBuf and posBuf)
	vector<tri> tris;

	// buffer to resolve "Z-fighting" on all pixels of the screen
	vector<vector<float>> zbuf(
		g_width, vector<float>(g_height, -infinity));

	// Some obj files contain material information.
	vector<tinyobj::shape_t> shapes;		  // geometry
	vector<tinyobj::material_t> objMaterials; // material
	string errStr;


	// parse and validate .obj file
	bool rc = tinyobj::LoadObj(shapes, objMaterials, errStr, meshfile.c_str());
	if (!rc)
	{
		cerr << errStr << endl;
		exit(1);
	}


	// resize object to be within -1 -> 1
	resize_obj(shapes);

	// get position coordinates and translate them to the screen
	posBuf = shapes[0].mesh.positions; 
	transformW2P(shapes, posBuf);

	// make a vector with tri's out of the triangle buffer (for internal compute)
	triBuf = shapes[0].mesh.indices;
	materializeTris(triBuf, posBuf, tris);


	// draw the scene
	cout << "writing an image of size: " << g_width << " " << g_height << " to: " << argv[IMGFILE] << endl;
	for(auto& t : tris)
	{
		draw(image, t, zbuf);
	}


	// Write image to file
	image->writeToFile(imgfile);
}


/*

	FUNCTION DEFINITIONS

*/
/*
   Helper function you will want all quarter
   Given a vector of shapes which has already been read from an obj file
   resize all vertices to the range [-1, 1]
 */
void resize_obj(vector<tinyobj::shape_t> &shapes)
{
	float minX, minY, minZ;
	float maxX, maxY, maxZ;
	float scaleX, scaleY, scaleZ;
	float shiftX, shiftY, shiftZ;
	float epsilon = 0.001;

	minX = minY = minZ = 1.1754E+38F;
	maxX = maxY = maxZ = -1.1754E+38F;

	// Go through all vertices to determine min and max of each dimension
	for (size_t i = 0; i < shapes.size(); i++)
	{
		for (size_t v = 0; v < shapes[i].mesh.positions.size() / V_SIZE; v++)
		{
			if (shapes[i].mesh.positions[V_SIZE * v + X] < minX)
				minX = shapes[i].mesh.positions[V_SIZE * v + X];
			if (shapes[i].mesh.positions[V_SIZE * v + X] > maxX)
				maxX = shapes[i].mesh.positions[V_SIZE * v + X];

			if (shapes[i].mesh.positions[V_SIZE * v + Y] < minY)
				minY = shapes[i].mesh.positions[V_SIZE * v + Y];
			if (shapes[i].mesh.positions[V_SIZE * v + Y] > maxY)
				maxY = shapes[i].mesh.positions[V_SIZE * v + Y];

			if (shapes[i].mesh.positions[V_SIZE * v + Z] < minZ)
				minZ = shapes[i].mesh.positions[V_SIZE * v + Z];
			if (shapes[i].mesh.positions[V_SIZE * v + Z] > maxZ)
				maxZ = shapes[i].mesh.positions[V_SIZE * v + Z];
		}
	}

	// From min and max compute necessary scale and shift for each dimension
	float maxExtent, xExtent, yExtent, zExtent;
	xExtent = maxX - minX;
	yExtent = maxY - minY;
	zExtent = maxZ - minZ;
	if (xExtent >= yExtent && xExtent >= zExtent)
	{
		maxExtent = xExtent;
	}
	if (yExtent >= xExtent && yExtent >= zExtent)
	{
		maxExtent = yExtent;
	}
	if (zExtent >= xExtent && zExtent >= yExtent)
	{
		maxExtent = zExtent;
	}
	scaleX = 2.0 / maxExtent;
	shiftX = minX + (xExtent / 2.0);
	scaleY = 2.0 / maxExtent;
	shiftY = minY + (yExtent / 2.0);
	scaleZ = 2.0 / maxExtent;
	shiftZ = minZ + (zExtent) / 2.0;

	// Go through all verticies shift and scale them
	for (size_t i = 0; i < shapes.size(); i++)
	{
		for (size_t v = 0; v < shapes[i].mesh.positions.size() / V_SIZE; v++)
		{
			shapes[i].mesh.positions[V_SIZE * v + X] = (shapes[i].mesh.positions[V_SIZE * v + X] - shiftX) * scaleX;
			assert(shapes[i].mesh.positions[V_SIZE * v + X] >= -1.0 - epsilon);
			assert(shapes[i].mesh.positions[V_SIZE * v + X] <= 1.0 + epsilon);

			shapes[i].mesh.positions[V_SIZE * v + Y] = (shapes[i].mesh.positions[V_SIZE * v + Y] - shiftY) * scaleY;
			assert(shapes[i].mesh.positions[V_SIZE * v + Y] >= -1.0 - epsilon);
			assert(shapes[i].mesh.positions[V_SIZE * v + Y] <= 1.0 + epsilon);

			shapes[i].mesh.positions[V_SIZE * v + Z] = (shapes[i].mesh.positions[V_SIZE * v + Z] - shiftZ) * scaleZ;
			assert(shapes[i].mesh.positions[V_SIZE * v + Z] >= -1.0 - epsilon);
			assert(shapes[i].mesh.positions[V_SIZE * v + Z] <= 1.0 + epsilon);
		}
	}
}


/* Transforms the virtual scene to the pixel grid (coordinate change from virtual to pixel) */
void transformW2P(vector<tinyobj::shape_t>& shapes, vector<float>& posBuf)
{
	// for all vertices, transform their X and Y and set z-comp of view vol
	for (size_t i = 0; i < shapes.size(); i++)
	{
		// mutate vector's coords to pixel mapping and set z-bounds of view vol.
		for (size_t v = 0; v < posBuf.size() / V_SIZE; v++)
		{
			// translate x and y to pixel coordinates (from world coords.)
			int xp = w2pX(posBuf[V_SIZE * v + X]);
			posBuf[V_SIZE * v + X] = static_cast<float>(xp);
			int yp = w2pY(posBuf[V_SIZE * v + Y]);
			posBuf[V_SIZE * v + Y] = static_cast<float>(yp);

			// tighten z-bounds
			float zw = posBuf[V_SIZE * v + Z];
			view_v.near = zw > view_v.near ? zw : view_v.near;
			view_v.far = zw < view_v.far ? zw : view_v.far;
		}
	}
}


/* Translate X-coordinates from the virtual world to the pixel grid */
int w2pX(float posX)
{
	double C = (g_width - 1) / (view_v.right - view_v.left);
	double D = -(C * view_v.left);

	return static_cast<int>(round(C * posX + D));
}


/* Translate Y-coordinates from the virtual world to the pixel grid */
int w2pY(float posY)
{
	double E = (g_height - 1) / (view_v.top - view_v.bot);
	double F = -(E * view_v.bot);

	return static_cast<int>(round(E * posY + F));
}


/*write out image (PNG) data, using the triangles bounding box */
void draw(shared_ptr<Image> outImage, tri theTri, vector<vector<float>> &zbuf)
{
	// for every point in the bounding Box of the triangle
	float zdt = view_v.near - view_v.far;
	for (int y = theTri.myBBox.minY; y <= theTri.myBBox.maxY; y++)
	{
		for (int x = theTri.myBBox.minX; x <= theTri.myBBox.maxX; x++)
		{
			// make sure it evaluates to be inside the triangle
			color pc;
			double z;
			double p[3] = {
				static_cast<double>(x),
				static_cast<double>(y),
				0.0};
			if (theTri.eval(p, pc, z, mode) == -1 && z >= zbuf[x][y])
			{
				zbuf[x][y] = z;

				// compute depth based color
				if (mode == 1)
					pc *= (z - view_v.far) / zdt;

				outImage->setPixel(x, y, pc.r(), pc.g(), pc.b());
			}
		}
	}
}


/* Uses both the vertex index triangle buffer and the position buffer to populate the tris buffer with tri instances */
void materializeTris(vector<unsigned int>& triBuf, vector<float>& posBuf, vector<tri>& tris)
{
	for (size_t i = 0; i < triBuf.size(); i += 3)
	{
		// get the real index of each vertex
		unsigned int v0, v1, v2;
		v0 = triBuf[i + 0] * V_SIZE;
		v1 = triBuf[i + 1] * V_SIZE;
		v2 = triBuf[i + 2] * V_SIZE;

		// assemble tri
		tri temp(
			static_cast<double>(posBuf[v0 + X]), static_cast<double>(posBuf[v0 + Y]), static_cast<double>(posBuf[v0 + Z]),
			static_cast<double>(posBuf[v1 + X]), static_cast<double>(posBuf[v1 + Y]), static_cast<double>(posBuf[v1 + Z]),
			static_cast<double>(posBuf[v2 + X]), static_cast<double>(posBuf[v2 + Y]), static_cast<double>(posBuf[v2 + Z]),
			color(0, 71, 171), color(0, 71, 171), color(0, 71, 171)
		);

		temp.computeBBox();

		tris.push_back(temp);
	}
}