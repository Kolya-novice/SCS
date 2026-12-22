set_project("Caesar")
set_allowedplats("mingw")
set_allowedarchs("i386")
set_defaultplat("mingw")
set_defaultarchs("i386")
set_defaultmode("release")
add_rules("mode.debug", "mode.release")

target("minhook")
    set_kind("static")
    add_files("third_party/minhook-1.3.4/src/*.c")
    add_files("third_party/minhook-1.3.4/src/hde/hde32.c")
    add_includedirs("third_party/minhook-1.3.4/include", {public = true})

target("Caesar")
    set_kind("shared")
    set_languages("c++14")
    set_prefixname("")
    set_warnings("more")
    set_exceptions("cxx")
    add_deps("minhook")
    add_files("Caesar/*.cpp", "Caesar/Hack/**.cpp")
    add_files("Caesar/ValveSDK/common/interface.cpp", "Caesar/ValveSDK/parsemsg.cpp")
    add_headerfiles("Caesar/**.h")
    add_includedirs("Caesar")
    add_includedirs("Caesar/ValveSDK/common", "Caesar/ValveSDK/engine",
                    "Caesar/ValveSDK/pm_shared")
    add_syslinks("kernel32", "user32", "gdi32", "winspool", "comdlg32",
                 "advapi32", "shell32", "ole32", "oleaut32", "uuid",
                 "odbc32", "odbccp32", "opengl32")
    add_defines("WIN32", "WIN_X86", "_WINDOWS", "_USRDLL", "NULL_EXPORTS",
                "_CRT_SECURE_NO_WARNINGS", "NOMINMAX")
    add_cxflags("-fms-extensions")
    add_shflags("-static", "-static-libgcc", "-static-libstdc++", {force = true})

    if is_mode("debug") then
        add_defines("_DEBUG")
    else
        set_optimize("fastest")
        add_defines("NDEBUG")
    end
