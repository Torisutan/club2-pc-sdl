// How far bounds can be in each other before a collision has to be solved. All names are ours.
#ifndef PH_TOLERANCE_H
#define PH_TOLERANCE_H

extern float BoundTolerance;             // 0x00674374
extern float ContactTolerance;           // 0x00674378, 0.3 times the other one

void SetBoundTolerance(float tolerance); // 0x005BDE30

#endif
