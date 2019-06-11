Computer Graphics Exercise 4
By Kelter Christopher and Neuhuber Oskar


Use the linux make command to build it with Makefile.

These environment variables should be set to force useage of opengl 3.3
MESA_GLSL_VERSION_OVERRIDE=330;
MESA_GL_VERSION_OVERRIDE=3.3

To control the camera use these keys andmouse actions:

Keyboard:
^       -> Reset Camera to center of sun
0-4     -> Fix Camera to a planet
' '     -> Disable fixed camera
w/a/s/d -> Move forward / left / back / right
y/x     -> Move up / down
q/e     -> Rotate

Mouse-Controls are:
LMB drag -> Move along X/Y (left righ forward backwards)
RMB drag -> Move along Z (up and down)
MMB drag -> Rotate


