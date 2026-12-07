#ifndef CYLINDER_HPP_755EFEC9_B787_41D6_BDB0_200B7B5545D4
#define CYLINDER_HPP_755EFEC9_B787_41D6_BDB0_200B7B5545D4

#include <vector>

#include <cstdlib>

#include <vmlib/stdtypes.hpp>

#include "simple_mesh.hpp"


SimpleMeshData make_cylinder(
	bool aCapped = true,
	std::size_t aSubdivs = 16,
	Vec3f aColor = { 1.f, 1.f, 1.f },
	Mat44f aPreTransform = make_identity<Mat44f>()
);

#endif // CYLINDER_HPP_755EFEC9_B787_41D6_BDB0_200B7B5545D4
