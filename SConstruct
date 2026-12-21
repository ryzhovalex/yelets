import os

TARGET_NAME = "yelets"
MODES = ["raw", "debug", "release"]
mode = ARGUMENTS.get("mode", "release")
print(f"scons mode: {mode}")
if mode not in MODES:
    print("unsupported mode")
    Exit(1)

cxx_flags = ["/std:c++20", "/W4", "/diagnostics:color", "/MD"]
link_flags = []
defines = ["WIN32", "_WINDOWS", "UNICODE", "_UNICODE"]

if mode == "raw":
    # Raw: no optimization, no debug info — fastest possible compile
    cxx_flags.extend(["/Od"])
    link_flags.extend(["/DEBUG:NONE"])
elif mode == "debug":
    # Debug: no optimization, with debug info
    cxx_flags.extend(["/Od", "/Zi"])
    defines.extend(["_DEBUG"])
    link_flags.extend(["/DEBUG"])
elif mode == "release":
    # Release: full optimization, no debug info
    cxx_flags.extend(["/O2"])
    defines.extend(["NDEBUG"])
    link_flags.extend(["/DEBUG:NONE"])
else:
    raise AssertionError
    
    
    

env = Environment(
	CXXFLAGS=cxx_flags,
	CPPDEFINES=defines,
	CPPPATH=["include", "src", "vendor/raylib/include"],
	LIBS=["raylib", "user32", "shell32", "opengl32", "gdi32", "winmm"],
	LIBPATH=["vendor/raylib/lib"],
    LINKFLAGS=link_flags,
)
VariantDir("int", "src", duplicate=0)
sources = Glob("int/*.cpp")
env.Program(target=f"bin/{TARGET_NAME}", source=sources)



