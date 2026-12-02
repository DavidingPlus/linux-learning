includes("*/xmake.lua")

target("school-course-exp4-test")
    set_kind("phony")
    add_values("test.script", path.join(os.scriptdir(), "test.py"))
    for i = 1, 6 do
        add_deps(string.format("school-course-exp4-%02d", i))
    end
    on_run(function (target)
        local builddir = path.directory(path.directory(target:dep("school-course-exp4-01"):targetfile()))
        os.execv("python3", {target:values("test.script"), builddir})
    end)
target_end()
