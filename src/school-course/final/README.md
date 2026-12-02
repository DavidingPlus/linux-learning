# 综合实验：分布式日志分析与异常检测

课程作业初版：一个中心、两个分析节点，在同一台 Linux 上通过 TCP 通信。实现两类日志分析、双任务并发、规则共享库在线更新、任务检查点迁移和多类型对象保存恢复。

只支持固定样本和手动调度，不实现断线重连、自动迁移或任务执行中切换规则。完整设计见 [docs/plan.md](docs/plan.md)。

## 构建与自动验证

需要 C++17 编译器、xmake、Make、Python 3。GoogleTest 沿用仓库的 xmake 包配置。

在仓库根目录运行：

```sh
make -C src/school-course/final all
make -C src/school-course/final test
```

`test` 先运行 GoogleTest，再在临时目录启动中心和两个节点，依次验证双任务并发、规则更新、执行中迁移及保存恢复。脚本会清理进程和临时文件，不改变手动演示的数据。

只运行三进程演示：

```sh
make -C src/school-course/final demo
```

也可以直接使用 xmake：

```sh
xmake build school-course-final-center
xmake build school-course-final-node
xmake build school-course-final-test
xmake run school-course-final-test
xmake run school-course-final-demo
```

中心构建时会将样本复制到运行目录，共享库位于该目录的 `plugins/`。以下操作由 `xmake run` 自动使用同一个运行目录；若直接执行二进制，应先进入对应构建目录。

## 三终端手动运行

先在第一个终端启动中心：

```sh
xmake run school-course-final-center
```

中心先 `fork` 子进程，把两类原始日志解析成统一格式，父进程 `waitpid` 后开始监听 `127.0.0.1:25300`。

然后在另两个终端分别运行：

```sh
xmake run school-course-final-node A
```

```sh
xmake run school-course-final-node B
```

中心接受两个节点后打印 `READY`，之后在中心终端输入命令。端口被占用时，可为中心和两个节点传入相同的新端口，例如 `xmake run school-course-final-center 25301`、`xmake run school-course-final-node A 25301`。

### 1. 双任务并发

```text
update v1
```

等待出现 `RULE_READY A v1` 和 `RULE_READY B v1`，再输入：

```text
run auth-v1 A auth 0 1000
run http-v1 B http 0 1000
```

两个节点分别启动工作线程，中心会显示两个任务交替回报的进度。独立心跳线程每秒发送心跳，可通过 `status` 查看最近心跳时间。

等待两项 `REPORT` 完成后，再执行下一场景。每项任务约需 5 秒：每条记录暂停 5 毫秒，方便观察并发与手动触发迁移。

### 2. 不重启进程更新规则

```text
update v2
```

等待两个节点都报告 v2 就绪，再输入：

```text
run http-v2 A http 0 1000
```

等待最终报告。同一份 HTTP 日志的异常数由 300 增加到 600，处理条数和级别统计保持不变。中心和节点的 PID 不变，插件文件实际经过 Socket 传输。

只在节点空闲时更新规则；这是主程序不重启的在线更新，不实现单个分析任务执行到一半更换规则。

### 3. 执行中迁移

等待前一任务完成，确保 B 空闲：

```text
run migrated A http 0 1000
```

看到 `PROGRESS task=migrated` 且进度尚未完成时，及时输入：

```text
migrate migrated B
```

中心依次打印 `MIGRATE`、`CHECKPOINT`、`RESUME`、B 的进度与最终 `REPORT`。迁移后的处理总数、三类级别计数和异常数应与 `http-v2` 完全一致。

源节点完成当前一条记录后停止；检查点先传给中心，再由中心发给目标节点。目标从 `next_record` 继续，并继承累计计数。中心直接采用最终累计报告，不再把两节点的累计值相加。

### 4. 保存、恢复和退出

在所有任务完成后输入：

```text
save runtime/state.txt
load runtime/state.txt
status
quit
```

文件包含多项任务、两个节点快照和最终报告。`load` 恢复任务及报告，打印所有恢复对象；节点快照只用于核对，不覆盖当前真实连接和已加载规则。不自动重新执行文件中的任务。

`quit` 会让两个节点退出，并回收工作线程、心跳线程和中心接收线程。运行中任务存在时会提示先等待完成。

## 样本与预期结果

两份原始日志各有 1000 条，按十条固定模式循环排列，便于核对预期计数：

- `data/auth.log`：`时间|级别|用户|事件`，含登录成功和失败。
- `data/access.log`：`时间 方法 路径 状态码 耗时毫秒`。

统一记录包括时间、来源、级别、正文、HTTP 状态码和耗时。HTTP 的 4xx 映射为 WARN，5xx 映射为 ERROR，其余为 INFO。

| 数据与规则 | 处理数 | INFO | WARN | ERROR | 异常数 |
| --- | ---: | ---: | ---: | ---: | ---: |
| auth，v1 或 v2 | 1000 | 600 | 300 | 100 | 400 |
| http，v1 | 1000 | 700 | 100 | 200 | 300 |
| http，v2 | 1000 | 700 | 100 | 200 | 600 |

两类共享库导出 `api_version()` 和 `inspect(const LogRecord *)`：

- 登录规则：auth 来源正文包含 `LOGIN_FAILED`。
- HTTP v1：状态码不小于 500，或耗时大于 1000 毫秒。
- HTTP v2：状态码条件不变，耗时阈值降为大于 500 毫秒。

接口版本固定为 1，与检测规则的 v1/v2 分开。两个 HTTP 版本从同一源文件通过编译宏生成。

每条记录无论满足多少异常条件，只增加一次异常数。范围使用从 0 开始的 `[begin, end)`，`next_record` 为下一条待处理位置。

## 代码组织

业务源码和插件放在 `src/`，按功能模块划分；测试代码和验收脚本放在同级的 `tests/`：

```text
final/
├─ src/
│  ├─ center_main.cpp           # 中心入口：参数、预处理子进程、监听
│  ├─ node_main.cpp             # 节点入口：参数、连接
│  ├─ core/                    # 中心、节点、连接状态和分析流程
│  ├─ models/                  # 日志记录、任务状态、节点状态和报告
│  ├─ serialization/           # 序列化接口、类型标识、对象编解码和文件存取
│  ├─ plugins/                 # 动态库加载、规则、规则集与插件接口
│  │  └─ rules/                # 登录规则与 HTTP 规则实现
│  └─ utils/                   # Socket、日志解析与预处理、名称校验
└─ tests/                       # GoogleTest 与三进程验收脚本
```

有行为的类各占一组同名 `.h/.cpp`，头文件声明接口，源文件实现方法；跨模块引用以 `src/` 为包含根目录，例如 `#include "models/task_state.h"`。纯接口 `IsSerializable`、纯数据结构 `LogRecord` 和 `Connection` 只保留头文件；枚举、插件 C 接口和工具函数按职责单独组织，不额外包装成类。

`core` 协调业务，`models` 保存业务状态，`serialization` 负责对象编码与恢复，`plugins` 管理规则生命周期，`utils` 提供底层工具。程序入口只负责启动，测试直接复用这些模块。

### 与平时实验的对应

| 文件 | 职责与复用来源 |
| --- | --- |
| `src/center_main.cpp`、`src/core/center.*` | 中心启动、命令、双节点状态、任务表、迁移协调；启动进程参考实验一 |
| `src/node_main.cpp`、`src/core/node.*` | 节点启动、接收主线程、工作线程和独立心跳线程 |
| `src/models/task_state.*`、`node_state.*`、`report.*` | 任务、节点和报告各自的状态与流编码 |
| `src/utils/socket.*` | 实验三的建连、完整发送逻辑，补充完整接收和消息分帧 |
| `src/serialization/` | 实验二的接口、类型注册和多对象恢复，改为文本流编码 |
| `src/plugins/plugin.*`、`rule.*`、`rule_set.*` | 实验四的动态库句柄管理、检测函数和规则集分别组织 |
| `src/utils/log.*`、`src/core/analysis.*` | 两类日志解析与标准化、可接续分析循环 |
| `src/plugins/rules/` | 登录规则、HTTP 规则 |
| `tests/test.cpp` | 解析、插件边界、对象恢复、检查点接续、消息分帧 |
| `tests/demo.py` | 三进程完整验收 |

消息头是两个网络字节序的 `uint32_t`：消息类型和载荷字节数；普通载荷用文本字段和 `std::quoted`，插件载荷用一行元数据加共享库原始字节。每个连接有发送互斥量，锁覆盖整个消息。

收到两个新插件且接口检查都成功后才切换规则集；失败时保留旧规则。节点空闲且工作线程已回收时才释放旧插件。共享库要求与主程序使用同一工具链和公共头文件。

运行目录下生成：

```text
runtime/logs/                       # 子进程生成的标准化日志
runtime/A/v1/、runtime/A/v2/        # A 实际收到的共享库
runtime/B/v1/、runtime/B/v2/        # B 实际收到的共享库
runtime/A/<task>.checkpoint        # 源节点检查点
runtime/checkpoints/<task>.checkpoint
runtime/state.txt                  # 手动保存的对象文件
```

## GDB 与 Valgrind

以下示例先进入实际构建目录，例如：

```sh
cd build/linux/x86_64/debug/school-course/final
```

调试预处理子进程：

```sh
gdb ./school-course-final-center
```

```text
set follow-fork-mode child
break prepareLogs
run
```

也可在节点的 `analyze` 函数打断点，检查迁移任务恢复时的 `task.next_record` 和累计统计。不要直接把暂停中的调试会话当作自动化验收。

内存检查需要在三个终端按正常顺序启动，完成手动场景后通过中心 `quit` 退出：

```sh
valgrind --leak-check=full --show-leak-kinds=definite --error-exitcode=99 --trace-children=yes ./school-course-final-center
valgrind --leak-check=full --show-leak-kinds=definite --error-exitcode=99 ./school-course-final-node A
valgrind --leak-check=full --show-leak-kinds=definite --error-exitcode=99 ./school-course-final-node B
```

本项目没有生成实验报告或截图。报告中应保存自己实际编辑、运行、调试和检测的记录。
