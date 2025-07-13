// src/customPerlinNoise.h
#ifndef CUSTOM_PERLIN_NOISE_H
#define CUSTOM_PERLIN_NOISE_H

// Function prototypes
#include <stdio.h>
#include <string.h>

// Most code take from: https://gist.github.com/nowl/828013
//// Code taken from and removed lua emplementation: https://github.com/max1220/lua-perlin/blob/master/perlin.c

//int noise2(int x, int y, int seed) ;
//double lin_inter(double x, double y, double s) ;
//double smooth_inter(double x, double y, double s) ;
double noise2d(double x, double y, double seed);
double perlin2d(double x, double y, double freq, int depth, int seed);

#endif