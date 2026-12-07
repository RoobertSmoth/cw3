#ifndef CONE_HPP_5DBCB8D7_EE24_416C_84D9_C2CF27F53C1F
#define CONE_HPP_5DBCB8D7_EE24_416C_84D9_C2CF27F53C1F

#include <vector>

#include <cstdlib>

#include <vmlib/stdtypes.hpp>

#include <main.cpp> //for submesh

SubMesh make_cone(
	bool aCapped = true,
	std::size_t aSubdivs = 16,
	Vec3f aColor = { 1.f, 1.f, 1.f },
	Mat44f aPreTransform = make_identity<Mat44f>()
);

#endif // CONE_HPP_5DBCB8D7_EE24_416C_84D9_C2CF27F53C1F
