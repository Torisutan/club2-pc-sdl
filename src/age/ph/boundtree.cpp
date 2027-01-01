// The file name is ours.
#include "ph/boundoctree.h"


// 0x005CD1D0
phBoundTree::phBoundTree()
{
	Unknown58 = 1;
}

// 0x005CD1F0
phBoundTree::~phBoundTree()
{
}

// 0x005CD200
phBoundTree::phBoundTree(datResource &resource) : phBoundGeometry(resource)
{
}
