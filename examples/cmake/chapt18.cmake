# The demos of this chapter; add_demo() is in examples/CMakeLists.txt.
add_demo(chapt18 fbodrawbuffers SOURCES fbodrawbuffers.cpp)
add_demo(chapt18 fboenvmap SOURCES fboenvmap.cpp)
add_demo(chapt18 fboshadowmap SOURCES fboshadowmap.cpp)
add_demo(chapt18 hdrbloom SOURCES hdrbloom.cpp)
add_demo(chapt18 pixbufobj SOURCES pixbufobj.cpp)
if(TARGET OpenEXR::OpenEXR)
  add_demo(chapt18 texfloat SOURCES texfloat.cpp OPENEXR)
endif()
