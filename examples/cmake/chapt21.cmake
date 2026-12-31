# The demos of this chapter; add_demo() is in examples/CMakeLists.txt.
if(UNIX AND NOT APPLE)
  add_demo(chapt21 GLXBasics SOURCES GLXBasics.c LIBS X11 Xi Xmu)
endif()
if(UNIX AND NOT APPLE)
  add_demo(chapt21 fonts SOURCES font.c LIBS X11 Xi Xmu)
endif()
