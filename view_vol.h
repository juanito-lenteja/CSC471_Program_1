#ifndef VIEW_VOL_H
#define VIEW_VOL_H

/*
    This struct captures the dimensions of a cubic view volume.
*/
typedef struct view_vol
{
    float left, right;
    float bot, top;
    float near, far;
} view_vol;

#endif // VIEW_VOL_H