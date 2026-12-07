#include "cone.hpp"

#include <numbers>
//changed to used my struct instead
SubMesh make_cone(Model& model, bool aCapped, std::size_t aSubdivs, Vec3f aColor, GLuint defaultTex, Mat44f aPreTransform )
{	

	//the same 
	std::vector<Vec3f> pos;

	float prevY = std::cos( 0.f );
	float prevZ = std::sin( 0.f );

	for( std::size_t i = 0; i < aSubdivs; ++i )
	{
		float const angle = (i+1) / float(aSubdivs) * 2.f * std::numbers::pi_v<float>;

		float y = std::cos( angle );
		float z = std::sin( angle );


		// Two triangles (= 3*2 positions) create one segment of the cylinder’s shell.
		pos.emplace_back( Vec3f{ 0.f, prevY, prevZ } );
		pos.emplace_back( Vec3f{ 0.f, y, z } );
		pos.emplace_back( Vec3f{ 1.f, 0.f, 0.f } );
		prevY = y;
		prevZ = z;
	}

	if (aCapped){
		for( std::size_t i = 0; i < aSubdivs; ++i )
	{	
		//triangle fan of N triangle
		float const angle = (i+1) / float(aSubdivs) * 2.f * std::numbers::pi_v<float>;

		float y = std::cos( angle );
		float z = std::sin( angle );


		// Two triangles (= 3*2 positions) create one segment of the cylinder’s shell.
		//one cap
		pos.emplace_back( Vec3f{ 0.f, 0.f, 0.f } );
		pos.emplace_back( Vec3f{ 0.f, y, z } );
		pos.emplace_back( Vec3f{ 0.f, prevY, prevZ } );
		prevY = y;
		prevZ = z;
	}
	}


	for( auto& p : pos )
	{
		Vec4f p4{ p.x, p.y, p.z, 1.f };
		Vec4f t = aPreTransform * p4;
		t /= t.w;

		p = Vec3f{ t.x, t.y, t.z };
	}

	//up until this point
	//normals

	std::vector<Vec3f> norm;

	for( std::size_t i = 0; i < pos.size(); i += 3 )//every triangle
	{
		Vec3f e1 = pos[i+1] - pos[i];
		Vec3f e2 = pos[i+2] - pos[i];
		Vec3f n = normalize(cross(e1,e2));

		norm.push_back(n);
		norm.push_back( n);
		norm.push_back( n);
	}
	

	std::vector<Vec2f> uvs(pos.size(), Vec2f{0.f, 0.f}); //texcoords

	rapidobj::Material mat{}; //every shape needs these to be used in the shaders
	mat.ambient = {aColor.x * 0.3f, aColor.y * 0.3f, aColor.z * 0.3f};
	mat.diffuse = {aColor.x, aColor.y, aColor.z};
	mat.specular = {0.2f, 0.2f, 0.2f};
	mat.shininess = 16.f;
	mat.illum = 2;

	int matIndex = static_cast<int>(model.materials.size());
	model.materials.push_back(mat);
	model.textureID.push_back(defaultTex);

	// Create VAO and VBOs for the cone
	SubMesh sub{};
	sub.vertexCount = static_cast<int>(pos.size());
	sub.materialNum = matIndex;

	glGenVertexArrays(1, &sub.vaoNum);
	glBindVertexArray(sub.vaoNum);
	glGenBuffers(3, sub.vbo.data());

	glBindBuffer(GL_ARRAY_BUFFER, sub.vbo[0]);
	glBufferData(GL_ARRAY_BUFFER, pos.size() * sizeof(Vec3f), pos.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
	glEnableVertexAttribArray(0);

	glBindBuffer(GL_ARRAY_BUFFER, sub.vbo[1]);
	glBufferData(GL_ARRAY_BUFFER, norm.size() * sizeof(Vec3f), norm.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);
	glEnableVertexAttribArray(2);

	glBindBuffer(GL_ARRAY_BUFFER, sub.vbo[2]);
	glBufferData(GL_ARRAY_BUFFER, uvs.size() * sizeof(Vec2f), uvs.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);
	glEnableVertexAttribArray(1);

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	return sub;
}

