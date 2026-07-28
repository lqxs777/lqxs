# 水质检测器远程控制 Web 端接口文档

## 一、连接信息

| 配置项 | 值 |
|--------|-----|
| MQTT Broker | `x7210b68.ala.dedicated.aliyun.emqxcloud.cn` |
| 连接方式 | MQTT over WebSocket |
| WebSocket 端口 | `8083` |
| WebSocket 路径 | `/mqtt` |
| 子协议 | `mqtt` |
| 用户名 | USER001（可在页面配置） |
| 密码 | USER001（可在页面配置） |
| MQTT 版本 | 3.1.1 |

## 二、主题定义

### 页面需要订阅（收数据）

| 主题 | 方向 | 格式 |
|------|------|------|
| `detector/001/lcd` | 设备 → 页面 | JSON |

### 页面需要发布（发指令）

| 主题 | 方向 | 格式 |
|------|------|------|
| `detector/001/button` | 页面 → 设备 | JSON `{"key":1}` |

多设备时 `001` 换成对应设备编号。

## 三、数据格式

### LCD 上报（设备发来）

```json
{"ph":7.2, "cod":12.5, "temp":25.3}
```

字段可能扩展，建议做容错处理（字段不存在就显示 `--`）。

### 按键下发（发往设备）

数字 1~4 对应 4 个物理按键。
发送时带 `key`，松开不发送。

## 四、页面功能

1. **配置面板**：Broker 地址、用户名密码可改，存入 localStorage 下次自动填入
2. **LCD 同步显示**：UI 截图做背景，数据用绝对定位覆盖在对应位置
3. **4 个远程按键**：按下时发 `{"key":N}`，松开不发送
4. **连接状态**：页面顶部显示已连接/已断开
5. **自动重连**：断线 3 秒后自动重连

## 五、UI 实现方式

```
每个检测器型号一张 UI 截图 (PNG)
↓
图片放在容器里做背景
↓
数据文字用 position: absolute; top: xx; left: xx 精确定位在"挖空"处
↓
JS 收到 MQTT 数据后更新对应文字
```

示例：
```css
.screen { position: relative; width: 480px; height: 320px; }
.screen img { width: 100%; }
.val { position: absolute; color: #00ff00; font-family: monospace; }
```

```html
<div class="screen">
  <img src="model_a.png">
  <span class="val" style="top:80px; left:120px" id="ph">7.2</span>
</div>
```

## 六、技术栈建议

纯 HTML + CSS + JavaScript，无需任何框架。
MQTT 库可用 mqtt.js（CDN），或自行实现 WebSocket + MQTT 3.1.1 协议编码。
