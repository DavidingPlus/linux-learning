target("newcoder-linux-04-03-tcp-单进程-client")
    set_targetdir("$(builddir)/$(plat)/$(arch)/$(mode)/newcoder-linux/04/03-tcp/单进程")
    set_kind("binary")
    add_files("client.cpp")
target_end()

target("newcoder-linux-04-03-tcp-单进程-server")
    set_targetdir("$(builddir)/$(plat)/$(arch)/$(mode)/newcoder-linux/04/03-tcp/单进程")
    set_kind("binary")
    add_files("server.cpp")
target_end()

includes("*/xmake.lua")
