# The demos of this chapter; add_demo() is in examples/CMakeLists.txt.
add_demo(chapt11 cubedx SOURCES cubedx.cpp)
add_demo(chapt11 sphereworld SOURCES sphereworld.cpp)
add_demo(chapt11 starrynight SOURCES starrynight.cpp)
add_demo(chapt11 thunderbird SOURCES thunderbird.cpp body.cpp glass.cpp)
add_demo(chapt11 thundergl SOURCES thundergl.cpp body.cpp glass.cpp SHARED TriangleMesh.cpp)
add_demo(chapt11 vbo SOURCES thundergl.cpp body.cpp glass.cpp SHARED VBOMesh.cpp)
