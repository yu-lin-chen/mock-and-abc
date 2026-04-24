# mock_abc CLI

一个最小可用的 AIG 交互工具，支持：

- `read_by_abc`：用 ABC 读取网络（默认按 AIG/strash 处理）
- `read_by_mock`：读取后转成 mockturtle AIG 作为当前网络
- `convert abc_to_mock`：ABC -> mockturtle
- `convert mock_to_abc`：mockturtle -> ABC
- `mockopt`：对 mockturtle 网络做优化（当前接入你的 mock 优化流程）
- `ps`：打印当前网络规模（自动区分 ABC / mock）
- `quit`：退出

##  依赖
- CMake >= 3.16
- C++17 编译器
- ABC（本地源码/库）
- mockturtle（及其依赖，如 kitty 等）

##  构建
```bash
cd /home/yulin/mock_abc
rm -rf build
mkdir build && cd build
cmake ..
cmake --build . -j
```
##  运行
```bash
./main
```
进入交互后示例：
```text
mock_abc> read_by_abc test.aig
mock_abc> ps
[ABC] PI=... PO=... NODE=...
mock_abc> convert abc_to_mock
mock_abc> ps
[MOCK-AIG] PI=... PO=... GATE=...
mock_abc> mockopt
mock_abc> ps
mock_abc> convert mock_to_abc
mock_abc> ps
[ABC] PI=... PO=... NODE=...

mock_abc> quit
```
##  命令说明

### `read_by_abc <file>`
读取 `<file>` 到 ABC 网络，并设为当前网络类型 `ABC`。

### `read_by_mock <file>`
读取 `<file>` 后立即转换为 mockturtle AIG，并设为当前网络类型 `MOCK`。

### `convert abc_to_mock`
将当前 ABC 网络转换为 mockturtle AIG。  
前置条件：当前网络必须是 `ABC`。

### `convert mock_to_abc`
将当前 mockturtle AIG 转回 ABC 网络。  
前置条件：当前网络必须是 `MOCK`。

### `mockopt`
对当前 mockturtle 网络执行优化流程。  
前置条件：当前网络必须是 `MOCK`。

### `ps`
打印当前网络规模信息：

### `quit` / `exit`
退出程序。

