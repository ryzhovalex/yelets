import os

TARGET_NAME = "yelets"
MODES = ["raw", "debug", "release"]
mode = ARGUMENTS.get("mode", "release")
print(f"scons mode: {mode}")
if mode not in MODES:
    print("unsupported mode")
    Exit(1)

c_flags = ["/std:c11", "/W4", "/diagnostics:color"]
link_flags = []
defines = ["WIN32", "_WINDOWS", "UNICODE", "_UNICODE"]

if mode == "raw":
    # Raw: no optimization, no debug info — fastest possible compile
    c_flags.extend(["/Od"])
    link_flags.extend(["/DEBUG:NONE"])
elif mode == "debug":
    # Debug: no optimization, with debug info
    c_flags.extend(["/Od", "/Zi"])
    defines.extend(["_DEBUG"])
    link_flags.extend(["/DEBUG"])
elif mode == "release":
    # Release: full optimization, no debug info
    c_flags.extend(["/O2"])
    defines.extend(["NDEBUG"])
    link_flags.extend(["/DEBUG:NONE"])
else:
    raise AssertionError

env = Environment(
    TARGET_ARCH="x86_64",
    tools=["msvc", "mslink"],
    CC="cl",
    CCFLAGS=c_flags,
    CPPDEFINES=defines,
    CPPPATH=["include"],
    LIBS=["user32"],
    LINKFLAGS=link_flags,
)

VariantDir("int", "src", duplicate=0)
sources = Glob("int/*.c")
env.Program(target=f"bin/{TARGET_NAME}", source=sources)
