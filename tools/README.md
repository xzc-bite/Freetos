# tools/ · 辅助脚本

| 文件 | 作用 |
| --- | --- |
| `run_examples.py` | 批量运行 `pc_sim/bin/*.exe`，把每个示例的输出保存成日志 |

## 用法

先编译（生成 exe）：

```bat
cd pc_sim
build.bat
```

然后在**仓库根目录**执行：

```bat
python tools\run_examples.py --list       :: 列出所有可运行的示例
python tools\run_examples.py              :: 依次运行全部示例，日志写入 logs/
python tools\run_examples.py 07 09 15     :: 只跑第 07 / 09 / 15 章
python tools\run_examples.py --no-log     :: 只看屏幕输出，不写日志
python tools\run_examples.py --timeout 30 :: 单个示例超时 30 秒（默认 60 秒）
```

`logs/` 已被根目录 `.gitignore` 忽略，可以放心生成。

## 两个典型用途

1. **改完代码做回归**：一条命令跑完 15 个示例，确认没有崩溃、没有 `SIM ASSERT FAILED`；
2. **准备 GitHub 展示素材**：挑几段有代表性的日志（优先级反转、周期漂移、队列溢出）截图放进 README 或 PPT。

脚本只用 Python 标准库（`argparse` / `subprocess` / `pathlib`），不需要安装依赖；Python 3.8+ 即可。

> 想新建自己的实验？不用改任何脚本：在 `code/` 下建一个含 `app_start.c` 的目录，`build.bat` / CMake 会自动发现它，`run_examples.py` 也会自动把新 exe 列出来。

---

[返回仓库首页](../README.md) · [模拟器说明](../pc_sim/README.md)
