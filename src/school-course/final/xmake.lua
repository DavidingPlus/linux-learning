local outputdir = "$(builddir)/$(plat)/$(arch)/$(mode)/school-course/final"
local projectdir = os.scriptdir()

target("school-course-final-common")
    set_kind("static")
    set_languages("cxx17")
    set_targetdir(outputdir)
    add_files("src/core/*.cpp", "src/models/*.cpp", "src/serialization/*.cpp", "src/plugins/*.cpp", "src/utils/*.cpp")
    add_includedirs("src", {public = true})
    add_links("dl", "pthread", {public = true})
    add_cxxflags("-Wall", "-Wextra")
target_end()

for _, rule in ipairs({{"auth", "auth_rule.cpp"}, {"http-v1", "http_rule.cpp", 1000}, {"http-v2", "http_rule.cpp", 500}}) do
    target("school-course-final-rule-" .. rule[1])
        set_kind("shared")
        set_languages("cxx17")
        set_basename(rule[1] == "auth" and "auth_rule" or "http_rule_" .. rule[1]:sub(6))
        set_targetdir(outputdir .. "/plugins")
        add_files("src/plugins/rules/" .. rule[2])
        add_includedirs("src")
        if rule[3] then add_defines("HTTP_THRESHOLD=" .. rule[3]) end
        add_cxxflags("-Wall", "-Wextra")
    target_end()
end

for _, name in ipairs({"center", "node"}) do
    target("school-course-final-" .. name)
        set_kind("binary")
        set_languages("cxx17")
        set_targetdir(outputdir)
        set_rundir(outputdir)
        add_files("src/" .. name .. "_main.cpp")
        add_deps("school-course-final-common")
        add_cxxflags("-Wall", "-Wextra")
        if name == "center" then
            add_deps("school-course-final-rule-auth", "school-course-final-rule-http-v1", "school-course-final-rule-http-v2", {inherit = false})
            before_build(function (target)
                local datadir = path.join(target:targetdir(), "data")
                os.mkdir(datadir)
                os.cp(path.join(projectdir, "data/*.log"), datadir)
            end)
        end
    target_end()
end

target("school-course-final-test")
    set_kind("binary")
    set_languages("cxx17")
    set_targetdir(outputdir)
    set_rundir(outputdir)
    add_files("tests/test.cpp")
    add_deps("school-course-final-common")
    add_deps("school-course-final-center", {inherit = false})
    add_packages("gtest")
    add_cxxflags("-Wall", "-Wextra")
target_end()

target("school-course-final-demo")
    set_kind("phony")
    add_deps("school-course-final-center", "school-course-final-node")
    on_run(function (target)
        local directory = path.directory(target:dep("school-course-final-center"):targetfile())
        os.execv("python3", {path.join(projectdir, "tests/demo.py"), directory})
    end)
target_end()
