# 代码改动审查报告

- 结果：**有发现**
- 比较范围：`7fdb9e0e8a5dcf82fa4772f23872a4076bdacb7d` 至 `61d4c9beb1413c227613ef57e62b9e44c7acca7f`
- 改动文件：1 个，新增或改写文本行：2 行
- 内置规则与静态分析共报告 2 项发现。
- C/C++ 静态分析：已运行 Cppcheck 2.23.0，分析了 1 个改动文件。
- DeepSeek 审查：deepseek-flash 返回 1 项可定位的发现。

## 审查发现

- **错误** app/app.c:165 — 室内显示参数传反。temperature 刷新函数收到了 humidity，应传入 temperature。
- **错误** app/app.c:166 — 室内显示参数传反。humidity 刷新函数收到了 temperature，应传入 humidity。

## DeepSeek 审查意见

- **高** app/app.c:165 — 温度与湿度的重绘参数被互换：main\_page\_redraw\_inner\_temperature 收到 humidity，main\_page\_redraw\_inner\_humidity 收到 temperature。每次 inner\_update 读取传感器后，界面上的内温/内湿数值都会交叉显示（例如显示温度 60.0f、湿度 25.0f），且格式化日志与界面不一致，可能误导上层逻辑或用户。 修复建议：恢复为 main\_page\_redraw\_inner\_temperature(temperature); 与 main\_page\_redraw\_inner\_humidity(humidity);。

## 改动文件

- M · app/app.c · 2 行

## 覆盖范围

- 文件列表反映两端提交的净差异。问题定位到新增或改写行。
- 内置规则检查行尾空白、合并冲突标记及室内温湿度实参互换。
- Cppcheck 使用 Keil 工程中的宏和头文件路径，以及近似 STM32 的 32 位平台。删除行、跨文件影响、固件编译和上板行为需另行验证。
