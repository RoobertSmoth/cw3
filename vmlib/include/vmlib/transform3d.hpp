#ifndef TRANSFORM3D_HPP_5737C400_DBBB_49FA_B38A_80BC455B1D68
#define TRANSFORM3D_HPP_5737C400_DBBB_49FA_B38A_80BC455B1D68

// SOLUTION_TAGS: gl-(ex-[3456]|cw-3)

#include "stdtypes.hpp"

// Note: for simplicity, we define these only for 4x4 float matrices.

inline
Mat44f make_rotation_x( float aAngle ) noexcept
{	
	Mat44f result{};
	result[0,0] = 1;
	result[0,1] = 0;
	result[0,2] = 0;
	result[0,3] = 0;

	result[1,0] = 0;
	result[1,1] = std::cos(aAngle);
	result[1,2] = -std::sin(aAngle);
	result[1,3] = 0;

	result[2,0] = 0;
	result[2,1] = std::sin(aAngle);
	result[2,2] = std::cos(aAngle);
	result[2,3] = 0;
	result[3,0] = 0;
	result[3,1] = 0;
	result[3,2] = 0;
	result[3,3] = 1;


	return result; // TODO: implement me DONE
}


inline
Mat44f make_rotation_y( float aAngle ) noexcept
{	

	Mat44f result{};
	result[0,0] = std::cos(aAngle);
	result[0,1] = 0;
	result[0,2] = std::sin(aAngle);
	result[0,3] = 0;

	result[1,0] = 0;
	result[1,1] = 1;
	result[1,2] = 0;
	result[1,3] = 0;

	result[2,0] = -std::sin(aAngle);
	result[2,1] = 0;
	result[2,2] = std::cos(aAngle);
	result[2,3] = 0;

	result[3,0] = 0;
	result[3,1] = 0;
	result[3,2] = 0;
	result[3,3] = 1;
	return result; // TODO: implement me
}

inline
Mat44f make_rotation_z( float aAngle ) noexcept
{	
	Mat44f result{};
	result[0,0] = std::cos(aAngle);
	result[0,1] = -std::sin(aAngle);
	result[0,2] = 0;
	result[0,3] = 0;

	result[1,0] = std::sin(aAngle);
	result[1,1] = std::cos(aAngle);
	result[1,2] = 0;
	result[1,3] = 0;

	result[2,0] = 0;
	result[2,1] = 0;
	result[2,2] = 1;
	result[2,3] = 0;
	
	result[3,0] = 0;
	result[3,1] = 0;
	result[3,2] = 0;
	result[3,3] = 1;
	return result; // TODO: implement me
}

inline
Mat44f make_translation( Vec3f aTranslation ) noexcept
{	
	Mat44f result{};
	result[0,0] = 1;
	result[0,1] = 0;
	result[0,2] = 0;
	result[0,3] = aTranslation.x;

	result[1,0] = 0;
	result[1,1] = 1;
	result[1,2] = 0;
	result[1,3] = aTranslation.y;

	result[2,0] = 0;
	result[2,1] = 0;
	result[2,2] = 1;
	result[2,3] = aTranslation.z;
	
	result[3,0] = 0;
	result[3,1] = 0;
	result[3,2] = 0;
	result[3,3] = 1;
	return result; // TODO: implement me
}
inline
Mat44f make_scaling( float aSX, float aSY, float aSZ ) noexcept
{
	Mat44f result{};
	result[0,0] = aSX;
	result[0,1] = 0;
	result[0,2] = 0;
	result[0,3] = 0;

	result[1,0] = 0;
	result[1,1] = aSY;
	result[1,2] = 0;
	result[1,3] = 0;

	result[2,0] = 0;
	result[2,1] = 0;
	result[2,2] = aSZ;
	result[2,3] = 0;
	
	result[3,0] = 0;
	result[3,1] = 0;
	result[3,2] =  0;
	result[3,3] = 1;
	return result; // TODO: implement me
}

inline
Mat44f make_perspective_projection( float aFovInRadians, float aAspect, float aNear, float aFar ) noexcept
{	
	float s = 1/std::tan(aFovInRadians/2);
	float sx = s/aAspect;
	float sy = s;
	float a = -((aFar + aNear)/(aFar-aNear));
	float b =  -2*((aFar * aNear)/(aFar-aNear));

	Mat44f result{};
	result[0,0] = sx;
	result[0,1] = 0;
	result[0,2] = 0;
	result[0,3] = 0;

	result[1,0] = 0;
	result[1,1] = sy;
	result[1,2] = 0;
	result[1,3] = 0;

	result[2,0] = 0;
	result[2,1] = 0;
	result[2,2] = a;
	result[2,3] = b;
	
	result[3,0] = 0;
	result[3,1] = 0;
	result[3,2] = -1;
	result[3,3] = 0;
	return result; // TODO: implement me
}

inline
Mat33f mat44_to_mat33( Mat44f const& aM )
{
	Mat33f result{};
	result[0,0] = aM[0,0];
	result[0,1] = aM[0,1];
	result[0,2] = aM[0,2];


	result[1,0] = aM[1,0];
	result[1,1] = aM[1,1];
	result[1,2] = aM[1,2];


	result[2,0] = aM[2,0];
	result[2,1] = aM[2,1];
	result[2,2] = aM[2,2];

	return result; // TODO: implement me
}

#endif // TRANSFORM3D_HPP_5737C400_DBBB_49FA_B38A_80BC455B1D68
