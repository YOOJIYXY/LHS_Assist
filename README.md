# LHS_Assist 生活健康助手

基于 **Qt 6 + C++** 的 Windows 桌面生活健康助手。包含登录注册、主界面，以及天气服务、健康信息、疾病查询、紧急呼救、联系人、生活安排、休息提示、食品防护、药品防护、护眼模式、管理员数据管理等模块，支持全局快捷键。

## 功能

- **登录 / 注册**：账号密码登录（数据保存在本地 MySQL）
- **主界面**：账号信息展示、修改资料、修改密码、IP 定位、实时天气与生活提示
- **天气服务**：按城市查询天气，自动生成穿衣建议、雨具与出行提醒
- **健康信息**：按账号保存健康档案
- **疾病查询 / 药品防护 / 食品防护**：生活健康提醒与防护
- **紧急呼救**：支持设置全局热键，一键呼救
- **联系人管理**：常用联系人记录
- **生活安排**：按日期记录当天安排（TXT 本地存储）
- **休息提示**：定时休息提醒
- **护眼模式**：屏幕护眼
- **管理员数据管理**：独立的数据管理窗口

## 技术栈

- Qt 6.10.1（MSVC 2022 x64）+ Visual Studio 2022
- MySQL（本地数据库，库名 `LHSAssist`）
- QNetworkAccessManager + 高德开放平台 API（IP 定位 / 天气）

## 环境配置（重要）

出于安全考虑，本仓库**不包含任何密钥**，运行前请设置以下环境变量：

| 环境变量 | 说明 |
| --- | --- |
| `LHS_ASSIST_DB_PASSWORD` | 本地 MySQL root 密码 |
| `AMAP_WEATHER_KEY` | 高德开放平台 Web 服务 Key（IP 定位与天气接口） |

PowerShell 示例：

```powershell
setx LHS_ASSIST_DB_PASSWORD "你的数据库密码"
setx AMAP_WEATHER_KEY "你的高德Key"
```

设置完成后需要重新打开终端或 IDE 才会生效。

## 构建

1. 安装 Visual Studio 2022（C++ 桌面开发）与 Qt 6.10.1 msvc2022_64，并配置 Qt VS Tools。
2. 打开 `LHS_Assist.sln`，选择 x64 Debug / Release 配置构建。
3. 确保运行目录中包含 Qt 运行库（`bin`）与 MySQL 客户端库 `libmysql.dll`。

数据库表结构与建表逻辑见 `DbHelper.h` 及各模块代码。

## 项目结构

```text
LHS_Assist/
├── LHS_Assist.sln / .vcxproj      # Visual Studio + Qt 工程
├── main.cpp                       # 程序入口（注册全局热键过滤器）
├── LHS_Assist.*                   # 登录窗口
├── Zhuce.*                        # 注册窗口
├── LHSzhujiemian.*                # 主界面
├── gl_LHS_shujuguanli.*           # 管理员数据管理
├── DbHelper.h                     # MySQL 数据库连接
├── GlobalHotkeyFilter.*           # 全局热键
└── zi_LHS_*.{cpp,h,ui}            # 各功能子模块
```

## 许可证

MIT
