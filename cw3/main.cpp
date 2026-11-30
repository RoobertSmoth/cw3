#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <print>
#include <numbers>
#include <typeinfo>
#include <stdexcept>
#include <vector>
#include <stb_image.h>

#include <cstdlib>

#include <support/error.hpp>
#include <support/program.hpp>
#include <support/checkpoint.hpp>
#include <support/debug_output.hpp>

#include <vmlib/stdtypes.hpp>
#include <vmlib/transform3d.hpp>

#include "defaults.hpp"
#include "input.hpp"
#include "camera.hpp"
#include "runconfig.hpp"

#include <rapidobj/rapidobj.hpp>


namespace
{
	void glfw_callback_error_( int, char const* );

	void glfw_callback_key_( GLFWwindow*, int, int, int, int );
	void glfw_callback_motion_( GLFWwindow*, double, double );

	struct GLFWCleanupHelper
	{
		~GLFWCleanupHelper();
	};
	struct GLFWWindowDeleter
	{
		~GLFWWindowDeleter();
		GLFWwindow* window;
	};
}

//struct
struct SubMesh{
	GLuint vaoNum;
	std::array<GLuint, 3> vbo; //0 pos, 1 norm, 2 texcoords
	int vertexCount;
	int materialNum;
};

struct Model{
	std::vector<SubMesh> subMeshes;
	std::vector<rapidobj::Material> materials;
	std::vector<GLuint> textureID;
}; 

//reusable function

Model load_model(std::filesystem::path filePath, GLuint defaultTex){

	//make
	auto object = rapidobj::ParseFile(filePath);
	rapidobj::Triangulate(object); //returns bool not scene

	Model model;
	model.materials = object.materials; //could be 0?

	if (model.materials.empty()){
		//empty
		model.materials.push_back(rapidobj::Material{});
	}
	

	for (size_t i = 0; i < model.materials.size(); i++){
		if (model.materials[i].diffuse_texname == ""){
			model.textureID.push_back(defaultTex);
		}
		else{
			//not empty
			std::filesystem::path objPath(filePath);
			std::filesystem::path texPath = objPath.parent_path() / object.materials[i].diffuse_texname;
			stbi_set_flip_vertically_on_load(true);
			int w, h, channels;
			stbi_uc* ptr = stbi_load( texPath.string().c_str(), &w, &h, &channels, 4);

			if (!ptr){
				throw Error( "Unable to load image'{}'", texPath.string());
			}
			//gen texture object and initialize texture with image
			GLuint tex = 0;
			
			//begin texture

			glGenTextures( 1, &tex );
			glBindTexture( GL_TEXTURE_2D, tex );
			glTexImage2D( GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, ptr );
			stbi_image_free( ptr );
			// Generate mipmap hierarchy
			glGenerateMipmap( GL_TEXTURE_2D );

			// Configure texture
			glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
			glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR );
			glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
			glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
			glTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, 6.f );

			//end texture

			model.textureID.push_back(tex);
		}
	}
	
	//create pos, norm, texcoords
	std::vector<std::vector<Vec3f>> positions(model.materials.size());
	std::vector<std::vector<Vec3f>> normals(model.materials.size());
	std::vector<std::vector<Vec3f>> texcoords(model.materials.size());

	//apparently this is called a meshloader
	for (auto const& shape : object.shapes){
		for (size_t f = 0; f < shape.mesh.material_ids.size(); f++){
			int materialId = shape.mesh.material_ids[f];
			if (materialId < 0){
				materialId = 0;
			}
			for (int v = 0; v < 3; v++){
				//triangle vertices
				auto idx = shape.mesh.indices[f *3 + v];

				normals[materialId].emplace_back(
				Vec3f{
					object.attributes.normals[idx.normal_index*3+0],
					object.attributes.normals[idx.normal_index*3+1],
					object.attributes.normals[idx.normal_index*3+2],
				}
				);

				//position turn
				positions[materialId].emplace_back(
					Vec3f{
						object.attributes.positions[idx.position_index*3+0],
						object.attributes.positions[idx.position_index*3+1],
						object.attributes.positions[idx.position_index*3+2],
					}
				);

				//tex turn?
				if (idx.texcoord_index >= 0){
					texcoords[materialId].emplace_back(
					Vec3f{
						object.attributes.texcoords[idx.texcoord_index*2+0],
						object.attributes.texcoords[idx.texcoord_index*2+1],
						0.f,
					}
				);
				}
				else{
					texcoords[materialId].emplace_back(Vec3f{0.f, 0.f, 0.f});
				}
			}
		
		}
	}

	//end meshloader

	//start final set up
	for (size_t i = 0; i < model.materials.size(); i++){
		if (positions[i].empty()){
			continue;
		}
		
		//make vao
		GLuint positionVBO = 0;
		glGenBuffers( 1, &positionVBO );
		glBindBuffer( GL_ARRAY_BUFFER, positionVBO );
		glBufferData( GL_ARRAY_BUFFER, positions[i].size() * sizeof(Vec3f), positions[i].data(), GL_STATIC_DRAW );


		GLuint texVBO= 0;
		glGenBuffers( 1, &texVBO );
		glBindBuffer( GL_ARRAY_BUFFER, texVBO );
		glBufferData( GL_ARRAY_BUFFER, texcoords[i].size() * sizeof(Vec3f), texcoords[i].data(), GL_STATIC_DRAW );

		GLuint normalVBO = 0;
		glGenBuffers( 1, &normalVBO );
		glBindBuffer( GL_ARRAY_BUFFER, normalVBO );
		glBufferData( GL_ARRAY_BUFFER, normals[i].size() * sizeof(Vec3f), normals[i].data(), GL_STATIC_DRAW );

		GLuint vao = 0;
		glGenVertexArrays( 1, &vao );
		glBindVertexArray( vao );

		glBindBuffer( GL_ARRAY_BUFFER, positionVBO );
		glVertexAttribPointer(
			0, // location = 0 in vertex shader
			3, GL_FLOAT, GL_FALSE, // 2 floats, not normalized to [0..1] (GL FALSE)
			0, // stride = 0 indicates that there is no padding between inputs
			0 // data starts at offset 0 in the VBO.
		);
		glEnableVertexAttribArray( 0 );

		glBindBuffer( GL_ARRAY_BUFFER, texVBO );
		glVertexAttribPointer(
			1, // location = 1 in vertex shader
			3, GL_FLOAT, GL_FALSE, // 3 floats, not normalized to [0..1] (GL FALSE)
			sizeof(Vec3f), // see above
			0 // see above
		);
		glEnableVertexAttribArray( 1 );
		

		
		glBindBuffer( GL_ARRAY_BUFFER, normalVBO );
		glVertexAttribPointer(
			2, // location = 1 in vertex shader
			3, GL_FLOAT, GL_FALSE, // 3 floats, not normalized to [0..1] (GL FALSE)
			0, // see above
			0 // see above
		);
		glEnableVertexAttribArray( 2);


		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);

		SubMesh submesh;
		submesh.vaoNum = vao;
		submesh.vbo[0] = positionVBO;
		submesh.vbo[1] = normalVBO;
		submesh.vbo[2] = texVBO;
		submesh.materialNum = i;
		submesh.vertexCount = positions[i].size(); 
		model.subMeshes.push_back(submesh);
		}
		
	//end final setup
	return model;
}

void destroy(Model& model, GLuint defaultTex){
	for (auto sub: model.subMeshes){
		glDeleteVertexArrays(1, &sub.vaoNum );
		glDeleteBuffers(3, sub.vbo.data());
	}

	for (GLuint tex: model.textureID){
		if (tex != 0 && tex != defaultTex){
			glDeleteTextures(1, &tex);
		}
	}
}

int main( int aArgc, char* aArgv[] ) try
{
	// Load runtime configuration
	RuntimeConfig const config = load_configuration( aArgc, aArgv );

	// Initialize GLFW
	if( GLFW_TRUE != glfwInit() )
	{
		char const* msg = nullptr;
		int ecode = glfwGetError( &msg );
		throw Error( "glfwInit() failed with '{}' ({})", msg, ecode );
	}

	// Ensure that we call glfwTerminate() at the end of the program.
	GLFWCleanupHelper cleanupHelper;

	// Configure GLFW and create window
	glfwSetErrorCallback( &glfw_callback_error_ );

	glfwWindowHint( GLFW_SRGB_CAPABLE, GLFW_TRUE );
	glfwWindowHint( GLFW_DOUBLEBUFFER, GLFW_TRUE );

	glfwWindowHint( GLFW_SCALE_FRAMEBUFFER, GLFW_FALSE ); // Disable content scaling for now (e.g., retina displays)

#	if !defined(__APPLE__)
	// Most platforms will support OpenGL 4.3
	glfwWindowHint( GLFW_CONTEXT_VERSION_MAJOR, 4 );
	glfwWindowHint( GLFW_CONTEXT_VERSION_MINOR, 3 );
#	else // defined(__APPLE__)
	// Apple has at most OpenGL 4.1, so don't ask for something newer.
	glfwWindowHint( GLFW_CONTEXT_VERSION_MAJOR, 4 );
	glfwWindowHint( GLFW_CONTEXT_VERSION_MINOR, 1 );
#	endif // ~ __APPLE__

	glfwWindowHint( GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE );
	glfwWindowHint( GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE );

	glfwWindowHint( GLFW_DEPTH_BITS, 24 );

#	if !defined(NDEBUG)
	// When building in debug mode, request an OpenGL debug context. This
	// enables additional debugging features. However, this can carry extra
	// overheads. We therefore do not do this for release builds.
	glfwWindowHint( GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE );
#	endif // ~ !NDEBUG

	GLFWwindow* window = glfwCreateWindow(
		config.window.initialWidth,
		config.window.initialHeight,
		cfg::kWindowTitle,
		nullptr, nullptr
	);


	if( !window )
	{
		char const* msg = nullptr;
		int ecode = glfwGetError( &msg );
		throw Error( "glfwCreateWindow() failed with '{}' ({})", msg, ecode );
	}

	GLFWWindowDeleter windowDeleter{ window };

	// Get actual framebuffer size.
	int iwidth, iheight;
	glfwGetFramebufferSize( window, &iwidth, &iheight );

	// Local resources

	// Set up event handling
	InputState istate{};

	glfwSetWindowUserPointer( window, &istate );

	glfwSetKeyCallback( window, &glfw_callback_key_ );
	glfwSetCursorPosCallback( window, &glfw_callback_motion_ );

	// Set up drawing stuff
	glfwMakeContextCurrent( window );
	glfwSwapInterval( 1 ); // V-Sync is on.

	// Initialize GLAD
	// This will load the OpenGL API. We mustn't make any OpenGL calls before this!
	if( !gladLoadGLLoader( (GLADloadproc)&glfwGetProcAddress ) )
		throw Error( "gladLoadGLLoader() failed - cannot load GL API!" );

	std::print( "RENDERER {}\n", (char const*)glGetString( GL_RENDERER ) );
	std::print( "VENDOR {}\n", (char const*)glGetString( GL_VENDOR ) );
	std::print( "VERSION {}\n", (char const*)glGetString( GL_VERSION ) );
	std::print( "SHADING_LANGUAGE_VERSION {}\n", (char const*)glGetString( GL_SHADING_LANGUAGE_VERSION ) );

	// Debug output
#	if !defined(NDEBUG)
	setup_gl_debug_output();
#	endif // ~ !NDEBUG

	// Global GL state
	OGL_CHECKPOINT_ALWAYS();

	glEnable( GL_FRAMEBUFFER_SRGB );
	glEnable( GL_TEXTURE_CUBE_MAP_SEAMLESS );

	glClearColor( 0.2f, 0.2f, 0.2f, 0.0f );

	// TODO: global GL setup goes here


	glEnable( GL_FRAMEBUFFER_SRGB );
	glEnable( GL_CULL_FACE );
	glEnable( GL_DEPTH_TEST );


	OGL_CHECKPOINT_ALWAYS();

	glViewport( 0, 0, iwidth, iheight );

	// Other initialization & loading
	OGL_CHECKPOINT_ALWAYS();	

	Camera camera;
	camera.set_projection( make_perspective_projection( 
		config.camera.fov * std::numbers::pi_v<float> / 180.f,
		iwidth/float(iheight),
		config.camera.nearDist, config.camera.farDist 
	) );

	if( config.cameraFile )
	{
		camera.load_from_file( config.cameraFile.value().c_str() );
	}
	
	// // TODO: load your resources (scene data, shader programs, ...) here

	ShaderProgram prog( {
		{ GL_VERTEX_SHADER, config.scene.defaultVertShader },
		{ GL_FRAGMENT_SHADER, config.scene.defaultFragShader  }
	} );


	GLuint defaultTex = 0;
	glGenTextures(1, &defaultTex);

	glBindTexture( GL_TEXTURE_2D, defaultTex);
	unsigned char whitepix[4] = {255,255,255,255};
	glTexImage2D( GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitepix); //white pixel

	// Configure texture
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
	glBindTexture(GL_TEXTURE_2D, 0);

	OGL_CHECKPOINT_ALWAYS();

	//mke stuff
	Model base = load_model(config.scene.baseSceneOBJ, defaultTex);
	std::vector<Model> extraObj;
	for (auto const& path : config.scene.extraOBJ){
		extraObj.push_back(load_model(path, defaultTex));
	}

	std::vector<Mat44f> instanceMat;
	for (auto const& inst: config.scene.instances){
		instanceMat.push_back(
			(make_translation(inst.position) * (make_rotation_x(inst.rotationX) * make_rotation_y(inst.rotationY) * make_rotation_z(inst.rotationZ)))
		);
	}

	// Main loop
	auto last = Clock::now();

	while( !glfwWindowShouldClose( window ) )
	{
		// Check if window was resized.
		{
			int nwidth, nheight;
			glfwGetFramebufferSize( window, &nwidth, &nheight );

			if( 0 == nwidth || 0 == nheight )
			{
				// Window minimized? Pause until it is unminimized.
				// This is a bit of a hack.
				do
				{
					glfwWaitEvents();
					glfwGetFramebufferSize( window, &nwidth, &nheight );
				} while( 0 == nwidth || 0 == nheight );
			}

			if( iwidth != nwidth || iheight != nheight )
			{
				camera.set_projection( make_perspective_projection( 
					config.camera.fov * std::numbers::pi_v<float> / 180.f,
					nwidth/float(nheight),
					config.camera.nearDist, config.camera.farDist 
				) );

				glViewport( 0, 0, nwidth, nheight );

				iwidth = nwidth;
				iheight = nheight;
			}
		}

		// Update state
		auto const now = Clock::now();
		float dt = std::chrono::duration_cast<Secondsf>(now-last).count();
		last = now;
		
		update_from_input( istate, camera, dt );

		Mat44f projCameraWorld = camera.projection() * camera.world_to_camera();
		
		//world2cam, involves translation to get models relative to origin (which is campos)
		//to transform, need to inverse camera position translation
		//world2cam includes inverse translation (in_trans( campos)
		//campos = 
		//
		
		//TODO: update state

		// Draw scene
		OGL_CHECKPOINT_DEBUG();

		//TODO: draw frame

		glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
		glUseProgram( prog.programId() );

		//Vec3f camPos = {-camera.world_to_camera()[0,3], -camera.world_to_camera()[1,3],-camera.world_to_camera()[2,3]};
		//camera wiolll always be at 0,0,0 in cameraspace
		Mat44f cameraToWorld = invert(camera.world_to_camera()); //camera -> world
		Vec4f camPos = cameraToWorld * Vec4f{0.0,0.0,0.0,1.0};
		glUniformMatrix4fv( 0, 1, GL_TRUE, projCameraWorld.data() );
		
		//questions;
		//how to get camera pos COMPLETE
		//how to get map_kd and kd || mapkd is texture * tex value COMPLETE
		//seems like tehres multiple materials e.g [0] 
		//how to convert rapiodobj to constant  COMPLETE
		//khronos 
		glUniform3fv( 1, 1, &camPos.x );					//uCameraPos
		glUniform3fv( 2, 1, &config.scene.sunDirection.x ); //uSunDirection
		glUniform3fv( 3, 1, &config.scene.sunColor.x );		//uSunColor
		glUniform3fv( 4, 1, &config.scene.sceneAmbient.x ); //uSceneAmbient

	

		//fine as of 1.6 &=^6^
		//below needs to change doeee

		//1.7 stuff:
		int lightCount = std::min<int>(6,config.scene.lights.size()); //no more than 6 is allowed
		glUniform1i(10, lightCount); //lightCount location 10
		for (int i = 0; i < lightCount; i++){
			glUniform3fv(11 + i, 1, &config.scene.lights[i].position.x);
			glUniform3fv(17+i, 1, &config.scene.lights[i].color.x); //color
		}

		Mat44f identity{{1.f, 0.f, 0.f, 0.f,
						0.f, 1.f, 0.f, 0.f,
						0.f, 0.f, 1.f, 0.f,
						0.f, 0.f, 0.f, 1.f}};
		glUniformMatrix4fv(9,1,GL_TRUE, identity.data());
		for (auto sub: base.subMeshes){
			auto const& mat  = base.materials[sub.materialNum];
			glUniform3fv( 5, 1, &mat.ambient[0]);	//uMatka
			glUniform3fv( 6, 1, &mat.diffuse[0]); //uMatKd
			glUniform3fv( 7, 1, &mat.specular[0] );		//uMatKs //needs to be [0] to get address of first thing
			glUniform1f( 8, mat.shininess ); //uMatNs, single val dont need &

			glActiveTexture( GL_TEXTURE0 );
			glBindTexture(GL_TEXTURE_2D , base.textureID[sub.materialNum]);
			glBindVertexArray( sub.vaoNum );
			glDrawArrays(GL_TRIANGLES, 0, sub.vertexCount);
		}

		for (size_t i = 0; i < config.scene.instances.size(); i++){
			glUniformMatrix4fv(
			9,
			1, GL_TRUE, instanceMat[i].data()
			);

			auto const& model = extraObj[config.scene.instances[i].extraObjectIndex];
			for (auto sub: model.subMeshes){
				auto const& mat  = model.materials[sub.materialNum];
				glUniform3fv( 5, 1, &mat.ambient[0]);	//uMatka
				glUniform3fv( 6, 1, &mat.diffuse[0]); //uMatKd
				glUniform3fv( 7, 1, &mat.specular[0] );		//uMatKs //needs to be [0] to get address of first thing
				glUniform1f( 8, mat.shininess ); //uMatNs, single val dont need &

				glActiveTexture( GL_TEXTURE0 );
				glBindTexture(GL_TEXTURE_2D, model.textureID[sub.materialNum]);
				glBindVertexArray( sub.vaoNum );
				glDrawArrays(GL_TRIANGLES, 0, sub.vertexCount);
			}
		}
	
	
		// Reset state
		glBindVertexArray( 0 );
		
		glUseProgram( 0 );

		OGL_CHECKPOINT_DEBUG();

		// Display results
		glfwSwapBuffers( window );

		// Let GLFW process events
		glfwPollEvents();
	}

	// Cleanup.
	//TODO: additional cleanup
	destroy(base, defaultTex);
	for (auto &obj : extraObj){
		destroy(obj, defaultTex);
	}
	glDeleteTextures(1, &defaultTex);


	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	
	return 0;
}
catch( std::exception const& eErr )
{
	std::print( stderr, "Top-level Exception ({}):\n", typeid(eErr).name() );
	std::print( stderr, "{}\n", eErr.what() );
	std::print( stderr, "Bye.\n" );
	return 1;
}


namespace
{
	void glfw_callback_error_( int aErrNum, char const* aErrDesc )
	{
		std::print( stderr, "GLFW error: {} ({})\n", aErrDesc, aErrNum );
	}

	void glfw_callback_key_( GLFWwindow* aWindow, int aKey, int, int aAct, int )
	{
		if( GLFW_KEY_ESCAPE == aKey && GLFW_PRESS == aAct )
		{
			glfwSetWindowShouldClose( aWindow, GLFW_TRUE );
			return;
		}

		if( auto* state = static_cast<InputState*>(glfwGetWindowUserPointer( aWindow )) )
		{
			if( process_key( *state, aKey, aAct, aWindow ) )
				return;
		}
	}

	void glfw_callback_motion_( GLFWwindow* aWindow, double aX, double aY )
	{
		if( auto* state = static_cast<InputState*>(glfwGetWindowUserPointer( aWindow )) )
		{
			if( process_motion( *state, float(aX), float(aY), aWindow ) )
				return;
		}
	}
}


namespace
{
	GLFWCleanupHelper::~GLFWCleanupHelper()
	{
		glfwTerminate();
	}

	GLFWWindowDeleter::~GLFWWindowDeleter()
	{
		if( window )
			glfwDestroyWindow( window );
	}
}
