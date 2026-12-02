# 实验四：插件框架

六个目录对应实验材料的 4.1～4.6：动态加载、更新插件、加载多个插件、查看帮助、按 ID 选择插件、通过对象接口使用插件。`common/plugin.h` 和 `common/plugin.cpp` 负责动态库加载和插件目录遍历。每一步的主程序和插件均单独构建，供对照学习。

在项目根目录编译和运行（以下构建目录以 Linux x86_64、debug 模式为例；其他架构或模式请相应修改路径）：

```bash
xmake build school-course-exp4-01
xmake run school-course-exp4-01                 # f()

xmake build school-course-exp4-02
cp build/linux/x86_64/debug/school-course-exp4/02/libworld.so build/linux/x86_64/debug/school-course-exp4/02/libfunc.so
xmake run school-course-exp4-02                 # Hello World!
cp build/linux/x86_64/debug/school-course-exp4/02/libchina.so build/linux/x86_64/debug/school-course-exp4/02/libfunc.so
xmake run school-course-exp4-02                 # Hello China!

xmake run school-course-exp4-03                 # 两个插件的打印结果
xmake run school-course-exp4-04 help            # 显示功能 ID
xmake run school-course-exp4-05 help
xmake run school-course-exp4-05 1               # Hello World!
xmake run school-course-exp4-05 2               # Hello China!
xmake run school-course-exp4-06 help
xmake run school-course-exp4-06 1
xmake run school-course-exp4-06 2
```

第二步的主程序只加载 `libfunc.so`，两次运行之间仅替换这个库，不重新编译主程序。第三至第六步会从对应运行目录的 `plugin` 子目录加载 `.so`。`xmake run` 会自动使用各目标的运行目录；直接执行程序时，应先进入对应的构建目录。

第六步的 `CreateObj` 返回插件内的静态对象，主程序在动态库加载期间使用该对象；接口与实验参考代码的思想一致，但函数签名在本实现中直接返回对象指针。

验证六步的输出、插件替换及错误处理（Python 3）：

```bash
for n in 01 02 03 04 05 06; do xmake build school-course-exp4-$n; done
python3 src/school-course/exp4/test.py build/linux/x86_64/debug/school-course-exp4
```

测试在临时目录中复制并运行构建产物，不改变第二步当前选用的插件。
