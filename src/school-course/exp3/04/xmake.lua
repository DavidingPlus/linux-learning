target("school-course-exp3-04-server")
    set_targetdir("$(builddir)/$(plat)/$(arch)/$(mode)/school-course/exp3/04")
    set_kind("binary")
    add_files("server.cpp", "../common/socket.cpp")
target_end()

target("school-course-exp3-04-client")
    set_targetdir("$(builddir)/$(plat)/$(arch)/$(mode)/school-course/exp3/04")
    set_kind("binary")
    add_files("client.cpp", "../common/socket.cpp")
target_end()

