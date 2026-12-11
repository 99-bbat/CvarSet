# CvarSet

在**打包后**的构建里也能生效的控制台变量（cvar）集合。

- UE 5.8 · Win64 · 纯 Runtime 模块，不依赖 `ConsoleVariablesEditor`
- 数据驱动：一个 `UDataAsset` 存 `名字 + 值`，运行期走 `IConsoleManager` 直接写入，**Shipping 里同样有效**
- 附带 Actor / 组件 / 蓝图节点，以及三档画质预设 + 可跑的示例关卡

![Demo_CvarSet 演示关卡（含 flipbook 彩蛋）](Docs/Demo_CvarSet.jpg)

## 安装

1. 把整个 `CvarSet` 目录放进 `<你的工程>/Plugins/`（没有 `Plugins` 目录就新建一个）；
2. 在 `.uproject` 里加上下面这段（或在编辑器「编辑 → 插件」里勾上 **Cvar Set** 后重启）：

   ```json
   "Plugins": [
       { "Name": "CvarSet", "Enabled": true }
   ]
   ```

3. 想连示例内容一起看：内容浏览器 → Settings → 勾上 **Show Plugin Content**，就会多出 `/CvarSet/`。

仓库里的 `Binaries/Win64/UnrealEditor-CvarSet.dll` 是给 **UE 5.8（Win64）编辑器**编的，同版本开箱即用（纯蓝图工程不需要编译任何东西）。其他引擎版本必须自己编一次，见 [编译 / 打包](#编译--打包)；`.pdb` 没进仓库（60MB 的调试符号，需要时自己在本地编就有）。

## 为什么需要它

Console Variables Editor 的集合资产（`UConsoleVariablesAsset`）本身不能在打包版里用：

- 它的类属于插件 `ConsoleVariables` 的 **`ConsoleVariablesEditorRuntime`** 模块；
- 这个模块在引擎里只提供了 `UnrealEditor-*.dll`，**没有 `UnrealGame-*.dll`**（`Engine/Plugins/Editor/ConsoleVariablesEditor/Binaries/Win64/` 只有编辑器二进制）；
- 所以它在 cook 时不会为游戏目标编译，打包版里这个类/资产根本不存在，编辑器里配好的集合到游戏里等于没配。

CvarSet 把「cvar 名字 + 值」这堆数据做成**自己的** `UDataAsset`（纯字符串），模块类型是 `Runtime`，会正常被 cook 和 stage，然后在运行时通过 `IConsoleManager` 直接写入 —— 不走控制台输入，因此在 Shipping 里同样有效。

## 四样东西

| 类型 | 说明 |
|---|---|
| `UCvarCollectionAsset`（Cvar Collection） | 数据资产：一个 `FCvarEntry{ Name, Value, bEnabled }` 数组 |
| `UCvarApplierComponent`（Cvar Applier） | 组件：BeginPlay 自动应用；也可手动 `Apply Now` / `Reset Applied Cvars`；带 `OnCvarsApplied` 事件 |
| `ACvarApplier`（Cvar Applier） | 一个已经挂好上面组件的空 Actor，直接拖进关卡即可 |
| `UCvarSetLibrary` | 蓝图函数库：`Apply Cvar Collection` / `Apply Cvar Entries` / `Reset Applied Cvars` / `Set Cvar` / `Get Cvar` / **`Does Cvar Exist`** |

## 自带示例内容（`/CvarSet/`）

`CvarSet.uplugin` 里 `"CanContainContent": true`，示例内容挂在 `/CvarSet/` 下，打开内容浏览器就能看到（也可以直接在「设置 → 显示插件内容」里勾上）。

| 资产 | 说明 |
|---|---|
| `Collections/DA_CvarQuality_Low` | 5 条：`r.ScreenPercentage 70`、`r.Tonemapper.Sharpen 0.3`、`r.Streaming.PoolSize 750`、`r.Shadow.Virtual.Enable 0`、`r.VolumetricFog 0` |
| `Collections/DA_CvarQuality_Medium` | 85 / 0.55 / 1500 / 1 / 1 |
| `Collections/DA_CvarQuality_High` | 100 / 0.7 / 3000 / 1 / 1 |
| `Profiles/BP_CvarProfile` | 蓝图数据资产类（父类 `PrimaryDataAsset`，**没有 C++**）。三个变量：`PresetName`(String)、`Description`(String)、`Collection`(`Cvar Collection`) |
| `Profiles/PDA_CvarQuality_Low` / `Medium` / `High` | 上面那个类的实例：一个预设名 + 一段说明 + 一份集合引用 |
| `Maps/Demo_CvarSet` | 演示关卡 |

### Demo_CvarSet 里有什么

- `CvarApplier_Demo_Medium`（`Cvar Applier` actor）：`Collection = DA_CvarQuality_Medium`、`Apply Mode = Apply Only`、`Priority = Project Setting`、`bApplyOnBeginPlay = true`
- 4 块 `TextRender` 说明牌、1 个 `PlayerStart`、一块地面 + 一盏平行光。打开直接 Play 就能跑。
- 远处立着一块 `EasterEgg_Dancer` 平面：`/CvarSet/EasterEgg/` 里的 4 张 8×8 图集 + 一个 self-contained 的 flipbook 材质，256 帧、约 19.5fps 循环播放（`Speed` / `Intensity` 两个参数可以调）。彩蛋而已，跟 cvar 没关系；不想要就删掉 `/CvarSet/EasterEgg/` 和这个 actor。

Play 之后 `Saved/Logs/*.log` 里会出现：

```
LogCvarSet: Applied cvar collection 'DA_CvarQuality_Medium': 5 applied (0 overridden), 0 not found, 0 skipped, 0 reset first.
```

想换档：选中那个 actor，把 `Collection` 改成 `DA_CvarQuality_Low` / `High` 再 Play；运行时切换则在蓝图里调 `Apply Cvar Collection`，或 `Set Collection` + `Apply Now`。

### PDA 是干什么用的

`BP_CvarProfile` 只是「预设名 + 说明 + 集合引用」的包装，方便做画质菜单（列表里显示 `PresetName`，选中后拿 `Collection` 去 apply）：

```
你手里的 BP_CvarProfile 引用 → Get Collection → Apply Cvar Collection
```

它不是必需的：直接给 `Cvar Applier` 指定 `Cvar Collection` 就是最小用法。示例里的 PDA 是为了演示「多档预设怎么组织」。

> 这些示例资产**不会**被打进你的包，除非有东西引用它们（比如把 `Demo_CvarSet` 设成打包地图）。不想要示例内容，直接删掉 `Plugins/CvarSet/Content/` 即可，代码不受影响。

## 什么时候 apply

三条路，任选：

**1）BeginPlay 自动** —— 组件的 `bApplyOnBeginPlay = true`（默认）。关卡一开始就写入。

**2）组件的 `Apply Now` 节点** —— `BlueprintCallable`，任何蓝图都能调，随时生效，返回 `FCvarApplyReport`。
派生 `ACvarApplier` 的蓝图子类，或者给任意 Actor 加 `Cvar Applier` 组件后直接调这个节点即可。

**3）函数库 `Apply Cvar Collection` 节点** —— 不依赖 Actor，只要手里有集合资产对象就能调。

三者都走同一份 C++ 代码（`UCvarSetLibrary::ApplyCvarCollection`），行为完全一致。

**`OnCvarsApplied` 事件**（组件上的 `BlueprintAssignable`）：`Apply Now` / `Reset Applied Cvars` 执行完后广播，参数是这次的 `FCvarApplyReport`。用它代替轮询 `LastReport`，例如「应用完把 `FailedList` 打屏」。

## 应用模式（Apply Mode）

`ECvarApplyMode` 决定**这一轮写入之前，要不要先把之前写过的撤销掉**：

| 模式 | 行为 |
|---|---|
| **Apply Only**（默认） | 直接把集合里的值写进去，别的一概不动 |
| **Reset Previous Then Apply** | 先把**这个插件历史上写过的所有 cvar**恢复成「插件插手之前的值」，再写本次集合 |

为什么需要第二种：cvar 是进程全局的、写进去就一直留在那儿。所以「先应用预设 A，再应用预设 B」时，**只存在于 A 的 cvar 会一直停留在 A 的值上**，B 里不提它就永远回不去。用 `Reset Previous Then Apply` 切换预设，才能保证 B 是干净的起点。

实现方式：插件在**第一次**写某个 cvar 之前，记下它当时的字符串值（`GetBaselineMap()`）。撤销就是把这些值写回去。`Engine` 没有可直接调用的「恢复 cvar 默认值」API（`IConsoleVariable::Unset` 只在编译期开了 cvar history 时才有用，默认没开），所以只能靠自己记。

## 手动撤销：`Reset Applied Cvars`

不带集合，直接把插件写过的所有 cvar 还原成原始值，返回还原成功的条数。组件上和函数库里都有这个节点。

**优先级必须和后面的 apply 保持一致**（函数库版本的 `Priority` 参数默认 `Project Setting`，组件版本用组件自己的 `Priority`）。原因见下。

> ⚠️ 如果你的 apply 用的是 `Code` 档，那复位也必须用 `Code`；反过来，如果你用 `Code` 复位、之后又用 `Project Setting` apply，**后续写入会被静默忽略**（`Code` 已经把变量锁住了，`Project Setting` 优先级不够）。插件会在日志里打 `overridden` Warning，但这条很容易被忽略，所以宁可两边保持一致。

## 用法

### 1. 关卡一进来就应用（最常用）

1. 内容浏览器右键 → Miscellaneous → **Data Asset** → 选 **Cvar Collection**，命名如 `CA_Showcase`；
2. 双击打开，在 `Entries` 里逐条加 `Name` / `Value`（`Value` 就是你在控制台里会敲的那串，例如 `1`、`0.5`）；
3. 把 **Cvar Applier** 从「放置 Actor」面板拖进关卡（C++ 类，不需要建蓝图）；
4. 选中它 → Details 里 `Cvar Applier` 组件的 **Collection** 指到 `CA_Showcase`；
5. 运行 / 打包，BeginPlay 时自动应用。

需要按游戏状态切换时，再派生一个蓝图子类，用 `Apply Now` / `Set Collection And Apply` 节点控制时机。

### 2. 挂在任意 Actor 上

给任意 Actor 加 `Cvar Applier` 组件，指定 `Collection` 即可，效果同上。

### 3. 蓝图里随时调用

`Apply Cvar Collection(Collection, Priority, Mode)` —— 立刻生效，返回 `FCvarApplyReport`：

- `Applied` 成功条数
- `Overridden` 写进去了但没成为生效值（被更高优先级来源压住）的条数
- `NotFound` 这个构建里不存在的 cvar（拼错，或只在编辑器里注册的 cvar）
- `Skipped` 被 `bEnabled=false` 关掉的条数
- `Reset` 本轮开始前被还原成原始值的条数（只有 `Reset First` 模式会大于 0）
- `FailedList` / `AppliedList` 明细

打包版里排查「为什么某个 cvar 没生效」，把 `FailedList` 打到日志或屏幕上看就够了。

### 4. 从已有的 ConsoleVariables 集合导入

1. 选中新建的 Cvar Collection；
2. Details → **Import** 分组 → `Source Collection Asset` 指向你现有的那套 cvar 集合资产；
3. 点 **Import From Source Collection Asset**。

导入是**反射读取** `SavedCommands` 完成的（`CommandName` / `CommandValueAsString` / `CheckedState`），所以本插件**不依赖、不链接** ConsoleVariables 插件 —— 那条依赖正是打包出问题的根源。源集合里未勾选的条目会被导入为 `bEnabled=false`。

## 优先级（Priority）

cvar 有「谁最后写、用多高的优先级写」的历史，低优先级写入会被忽略：

| 选项 | 行为 |
|---|---|
| **Game Setting** | 常规游戏设置优先级；`Scalability.ini` / `DeviceProfiles.ini` / `[ConsoleVariables]` ini 都能盖掉它 |
| **Project Setting**（默认） | 项目级强制；盖掉 GameSetting，但被 DeviceProfile / `[ConsoleVariables]` 盖 |
| **Code** | 和游戏 C++ 代码同级；**盖掉所有 ini**，用来做「必须最终生效」的场合 |

默认给 `Project Setting` 而不是 `Game Setting`，是因为画质类 cvar 经常已经被 `Scalability.ini` 写过，用 GameSetting 会静默失效。要求「绝对不能被 ini 改」就选 `Code`。

写入后插件会回读一次实际值：如果和写入值不一样（说明有更高优先级来源已经占住这个变量），会计入 `Overridden` 并在 `LogCvarSet` 里打一条 Warning，把实际值和可能的原因写出来。这条 Warning 出现在打包版日志里，就是排查「设了没反应」的第一手线索。

## 注意

- cvar 是**进程全局**状态：改一次影响整个运行实例，不分 Actor / 关卡。
- 只在**本机**生效，不复制、不同步。
- `ECVF_ReadOnly` 的 cvar 从 C++ 仍然可写（引擎文档明确：ReadOnly 只挡控制台输入），所以不会被拦。
- 名字拼错不会有任何引擎报错 —— 只有 `NotFound` / 日志会说。所以打包后第一次务必看一眼 `LogCvarSet`。
- 「原始值」是**插件第一次写这个 cvar 之前**那一刻的值，不是引擎硬编码的默认值。如果第一次 apply 发生在游戏跑起来很久之后，记到的就是当时的值。想拿到最干净的结果，把 apply 放在 BeginPlay 早期。
- 一个 cvar 被 `Code` 档写过之后，同进程内只有 `Code` 档能再改它。这是引擎的 set-priority 语义，不是本插件的限制。

## 编译 / 打包

插件是纯 `Runtime` 模块，无编辑器依赖（导入按钮的代码在 `#if WITH_EDITOR` 里）。

**编辑器二进制在 `Binaries/Win64/UnrealEditor-CvarSet.dll`**，同版本引擎下开箱即用：工程里不需要 `Source/`，也不需要为编辑器编译任何东西，重启编辑器就能看到 `Cvar Collection` 资产类型、`Cvar Applier` Actor 和那几个蓝图节点。

打包时游戏目标还要单独编一次这个模块（生成 `UnrealGame-CvarSet.dll` 或链接进单体包），`BuildCookRun -build` 会自动做。如果打包报这个插件找不到模块，先把 UAT 的 `-build` 日志发出来看。

## 换引擎 / 升级引擎之后

`Binaries/` 里的 DLL 和**引擎 BuildId 绑定**，不是跨版本通用的：

- 换了引擎版本，或换了一份引擎安装 → 必须重新编译，否则启动时报 `built with a different engine version`；
- 重新编译方式：把 `Plugins/CvarSet` 拷进任意一个带 `Source/` 的空 C++ 工程，用 UBT 编 `XxxEditor Win64 Development`，再把产出的 `Binaries/Win64/*.dll` 和 `UnrealEditor.modules` 拷回来。

## 许可

MIT，见 [LICENSE](LICENSE)。
