# 漫游手记 · Frontier

《荒野大镖客 2》故事模式的简体中文 ASI 插件。为亚瑟的自由探索提供野马、背包制作用的猎物和常规枪械。支持 Windows x64，目标游戏版本为 **1.0.1491.50**。

**仅限故事模式。安装模组后请勿进入 Red Dead Online。** 首次使用前请备份进度，并保留一个独立的手动存档。

[下载 Frontier.asi](https://github.com/sanmuyoulong/rdr2-frontier/raw/refs/heads/main/dist/Frontier.asi) · [SHA-256 校验值](dist/Frontier.asi.sha256) · [从源码构建](#从源码构建)

## 安装和使用

1. 完全退出游戏，等待云同步结束。下载并解压整个项目后，可运行根目录的 `备份存档.cmd`。它将文档目录里的故事存档和配套的 `.bak` 复制到项目的 `Backups`，逐个核对 SHA-256。备份不会自动回写。
2. 确认游戏目录已经安装与该版本兼容的 ScriptHookRDR2 和 ASI 加载器。仓库不包含这两个组件。先停用其他修改器，避免快捷键和功能冲突。
3. 只把 [dist/Frontier.asi](dist/Frontier.asi) 复制到 `RDR2.exe` 所在目录。启动故事模式，使用亚瑟完成第二章何西阿带你去马厩和猎熊的任务。
4. 离开城镇和营地，在野外下马，放下手中物品，站稳后按 **F8** 或 **Insert**。菜单不会暂停游戏。

| 按键 | 操作 |
| --- | --- |
| F8 或 Insert | 打开或关闭菜单 |
| ↑ / ↓ | 选择项目 |
| ← / → | 长列表翻页 |
| Enter | 进入选项。到确认页后松开，再长按一秒执行 |
| Backspace | 返回或取消正在进行的搜索 |

退出游戏后，移走 `Frontier.asi` 即可停用本插件。停用不会撤销游戏已保存的进度，也不会移除其他模组或加载器。

## 可以做什么

- **挑选野马**。从 18 种品种和毛色组合中选择。插件在角色周围 6 至 16 米内搜索最多 64 处位置，找到空地后提示野马的方向和距离。找不到时会列出主要原因。你可以自行驯服、上鞍和入厩。珍惜的临时马请先送进马厩。
- **制作东部传说背包**。按 7 个背包配方选择 14 种普通猎物，检查星级后自己取皮、捐赠并交给皮尔逊制作。制皮工具和营地条件仍需正常解锁。
- **领取常规枪械**。提供 12 款枪，检查解锁和持有情况后在附近放置拾取物。地面上同时保留一件待拾取的枪。未拾取的枪消失后可以再次申请。武器箱里的枪可能无法识别，请避免重复领取。

马匹和猎物可以重复选择，每次确认生成一个。搜索途中进入任务、存档或失去角色控制时，插件会尝试取消操作。

![中文菜单模拟预览，含野马、背包、武器和确认页](docs/menu.png)

*预览由菜单绘制测试在 Windows 上生成，游戏中的字体和排版可能不同。*

## 存档和测试范围

插件不直接编辑存档文件，不强制保存，也不直接写入马厩归属或背包解锁记录。游戏仍可能自动保存，驯马、剥皮、捐赠和拾取会影响正常进度、图鉴或挑战。插件无法辨别两个亚瑟存档，请确认当前槽位，并在首次试用后换槽保存、重新读档检查。

离线测试覆盖 186 个模拟场景、菜单交互、绘制指令和隔离加载。模拟测试不能保证所有实机环境、任务和模组组合都能正常工作。

## 从源码构建

需要 Windows x64、Windows PowerShell 5.1、支持 C++17 的 MinGW-w64 GCC 及其 binutils。确保 `g++`、`dlltool`、`objcopy` 和 `objdump` 在 PATH 中。将项目放在游戏目录以外的普通文件夹。以下命令在项目根目录依次执行测试、构建和加载检查。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\test-core.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\build.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\loader.ps1
```

构建输出为 `dist/Frontier.asi` 和校验文件。核心测试在本地模拟游戏接口，加载测试使用临时组件，不会启动游戏。菜单预览测试使用微软雅黑字体。

## 开发资料

仓库包含构建所需的 [接口声明](src/natives.hpp)。可选的 Node.js 校验脚本需要自行准备以下公开资料，统一保存在项目的 `research` 目录中。

| 校验命令 | 所需文件 |
| --- | --- |
| `node tools/natives.cjs --check` | [alloc8or 的 natives.json](https://github.com/alloc8or/rdr3-nativedb-data/blob/master/natives.json) |
| `node tests/catalog.cjs` | femga 的 [peds_list.lua](https://github.com/femga/rdr3_discoveries/blob/master/peds/peds_list.lua)、[metaped_outfits.lua](https://github.com/femga/rdr3_discoveries/blob/master/clothes/metaped_outfits.lua)、[weapons.lua](https://github.com/femga/rdr3_discoveries/blob/master/weapons/weapons.lua) 和 [pickup_list.lua](https://github.com/femga/rdr3_discoveries/blob/master/objects/pickup_list.lua) |

任务编号参考 [MissionData 对照表](https://github.com/cptn73m0/rdr2-coop/blob/main/src/mission_catalog.h)，背包材料参考[制作配方](https://www.gamersky.com/handbook/201901/1145486.shtml)。本项目为非官方模组，与 Rockstar Games 无隶属关系。
