#CXX=clang++
CXX=g++

FLAGS = -O3 -std=c++14 

all:
	${CXX} ${FLAGS} *.cpp

test_triangle_1:
	make
	./a.out resources/tri.obj test_triangle_1.png 400 400 1

test_bunny_1:
	make
	./a.out resources/bunny.obj test_bunny_1.png 600 800 1

test_bunny_2:
	make
	./a.out resources/bunny.obj test_bunny_2.png 600 800 2